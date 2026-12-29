#include "pp/diagnostic_production.h"
#include "pp/diagnostic_sequence_reservation.h"

#include <vector>

using namespace pp::diagnostic;

class DurableTestStorage final : public DiagnosticStorage {
public:
  struct BoundaryStore {
    BoundaryCopy copies[2]{};
    BoundaryCopy read(unsigned i) const { return copies[i]; }
    bool publish(unsigned i, SequenceBoundary value) {
      copies[i] = {BoundaryState::Valid, value};
      return true;
    }
    bool virgin() const {
      return copies[0].state == BoundaryState::Missing &&
             copies[1].state == BoundaryState::Missing;
    }
  };

  StorageResult begin(ControllerEpoch) override {
    if (!available) return StorageResult::Unavailable;
    const bool cleanInitialization = boundaries.virgin() &&
        (!streamExists || legacyStream);
    if (!reservation.reserve(boundaries, last, cleanInitialization))
      return StorageResult::Corrupt;
    if (legacyStream) legacyUncertain = true;
    streamExists = true;
    legacyStream = false;
    floor = reservation.floor();
    open = true;
    health = (recoveredBackup || legacyUncertain) ? StorageHealth::Degraded
                                                  : StorageHealth::DurableSd;
    lastFailure = legacyUncertain ? FailureReason::LegacyMigration
                 : recoveredBackup ? FailureReason::CorruptRecord
                                   : FailureReason::None;
    return StorageResult::Accepted;
  }

  StorageResult tryAppend(const RecordView& record, uint64_t sequence) override {
    if (!open) return StorageResult::Unavailable;
    if (!reservation.permits(sequence)) {
      health = StorageHealth::Degraded;
      lastFailure = FailureReason::SequenceReservationUnavailable;
      return StorageResult::Busy;
    }
    if (failWrites) {
      health = StorageHealth::Fault;
      return StorageResult::WriteFailed;
    }
    Item item{};
    item.envelope = record.envelope;
    item.envelope.sequence = sequence;
    if (record.payloadBytes)
      item.payload.assign(record.payload, record.payload + record.payloadBytes);
    items.push_back(item);
    if (sequence > last) last = sequence;
    return StorageResult::Accepted;
  }

  size_t count() const override { return items.size(); }
  bool read(size_t index, RecordEnvelope& envelope, uint8_t* payload,
            size_t capacity, size_t& length) const override {
    if (index >= items.size() || items[index].payload.size() > capacity) return false;
    envelope = items[index].envelope;
    length = items[index].payload.size();
    if (length) memcpy(payload, items[index].payload.data(), length);
    return true;
  }
  StorageStatus status() const override {
    return {health, BackendKind::ProductionSd, lastFailure,
            health == StorageHealth::DurableSd};
  }
  StorageResult recover() override {
    if (!available) return StorageResult::Unavailable;
    if (corrupt) {
      health = StorageHealth::Degraded;
      return StorageResult::Corrupt;
    }
    const bool cleanInitialization = boundaries.virgin() &&
        (!streamExists || legacyStream);
    if (!reservation.reserve(boundaries, last, cleanInitialization)) {
      health = StorageHealth::Degraded;
      lastFailure = FailureReason::CorruptRecord;
      return StorageResult::Corrupt;
    }
    if (legacyStream) legacyUncertain = true;
    streamExists = true;
    legacyStream = false;
    floor = reservation.floor();
    open = true;
    health = (recoveredBackup || legacyUncertain) ? StorageHealth::Degraded
                                                  : StorageHealth::DurableSd;
    lastFailure = legacyUncertain ? FailureReason::LegacyMigration
                 : recoveredBackup ? FailureReason::CorruptRecord
                                   : FailureReason::None;
    return StorageResult::Accepted;
  }
  StorageResult close() override { open = false; return StorageResult::Accepted; }
  uint64_t lastSequence() const override { return floor; }

  struct Item { RecordEnvelope envelope{}; std::vector<uint8_t> payload; };
  BoundaryStore boundaries{};
  DurableSequenceReservation reservation{};
  bool available = true;
  bool recoveredBackup = false;
  bool legacyUncertain = false;
  bool streamExists = false;
  bool legacyStream = false;
  std::vector<Item> items;
  bool open = false;
  bool failWrites = false;
  bool corrupt = false;
  StorageHealth health = StorageHealth::Fault;
  FailureReason lastFailure = FailureReason::None;
  uint64_t last = 0;
  uint64_t floor = 0;
};

static RecordView record(const SessionStatus& session, uint32_t value) {
  static uint8_t payload[2];
  payload[0] = uint8_t(value);
  payload[1] = uint8_t(value >> 8);
  RecordView result{};
  result.envelope.controllerEpoch = session.controllerEpoch;
  result.envelope.session = session.session;
  result.envelope.client.value = 7;
  result.envelope.correlation.request = value;
  result.payload = payload;
  result.payloadBytes = sizeof(payload);
  return result;
}

int main() {
  DurableTestStorage storage;
  ControllerEpoch epoch{42};
  ClientId client{1};
  ProductionDiagnosticRecorder first(storage);
  if (!first.beginNormal(epoch, client)) return 1;
  SessionStatus normal{};
  if (!first.status(normal) || normal.storage != StorageHealth::DurableSd) return 2;
  uint64_t sequence = 0;
  if (first.tryAppend(record(normal, 1), sequence) != RecorderResult::Accepted ||
      sequence != 1) return 3;
  SessionStatus development{};
  SessionStartRequest request{epoch, client};
  if (first.startDevelopment(request, development) != RecorderResult::Accepted) return 4;
  if (first.tryAppend(record(development, 2), sequence) != RecorderResult::Accepted ||
      sequence != 2) return 5;
  first.tick(1);
  first.tick(ProductionDiagnosticRecorder::DevelopmentLimitUs + 1);
  if (!first.developmentStatus(development) ||
      development.lifecycle != SessionLifecycle::Completed) return 6;

  // Every reboot reserves a fresh range and skips all unused numbers.
  ProductionDiagnosticRecorder restarted(storage);
  if (!restarted.beginNormal(epoch, client) || restarted.count() != 2) return 7;
  if (!restarted.status(normal) ||
      normal.nextSequence != DurableSequenceReservation::Block ||
      normal.lifecycle != SessionLifecycle::Active) return 8;
  if (!restarted.developmentStatus(development) ||
      development.lifecycle != SessionLifecycle::Disabled) return 9;

  storage.failWrites = true;
  if (restarted.tryAppend(record(normal, 3), sequence) != RecorderResult::Fault) return 10;
  if (!restarted.status(normal) || normal.storage != StorageHealth::Fault ||
      !normal.evidenceIncomplete) return 11;
  storage.failWrites = false;
  storage.corrupt = true;
  if (storage.recover() != StorageResult::Corrupt) return 12;

  // A late-mounted legacy stream starts above its greatest observed record,
  // explicitly marks the migration limitation, then persists a range.
  DurableTestStorage lateStorage;
  lateStorage.available = false;
  ProductionDiagnosticRecorder late(lateStorage);
  if (late.beginNormal(epoch, client) || !late.status(normal)) return 13;
  if (late.tryAppend(record(normal, 4), sequence) != RecorderResult::Fault) return 14;
  lateStorage.available = true;
  lateStorage.last = 41;
  lateStorage.streamExists = true;
  lateStorage.legacyStream = true;
  if (!late.recoverStorage() || !late.status(normal) || normal.nextSequence != 41 ||
      normal.droppedRecords != 1 || !normal.evidenceIncomplete ||
      normal.lastFailure != FailureReason::LegacyMigration) return 15;
  if (late.tryAppend(record(normal, 5), sequence) != RecorderResult::Accepted ||
      sequence != 42) return 16;

  // Restoring an older record backup cannot move the durable sequence
  // watermark backwards: the next boot skips the previously reserved range.
  lateStorage.last = 40;
  lateStorage.items.clear();
  DurableTestStorage::Item olderBackup{};
  olderBackup.envelope.controllerEpoch = epoch;
  olderBackup.envelope.sequence = 40;
  lateStorage.items.push_back(olderBackup);
  lateStorage.recoveredBackup = true;
  if (!late.recoverStorage()) return 17;
  if (late.tryAppend(record(normal, 6), sequence) != RecorderResult::Accepted ||
      sequence != DurableSequenceReservation::Block + 42) return 18;
  if (!late.status(normal) || !normal.evidenceIncomplete ||
      normal.storage != StorageHealth::Degraded) return 19;

  lateStorage.last = 41; // older backup restored again
  lateStorage.items.clear();
  olderBackup.envelope.sequence = 41;
  lateStorage.items.push_back(olderBackup);
  ProductionDiagnosticRecorder cold(lateStorage);
  if (!cold.beginNormal(ControllerEpoch{43}, client) || !cold.status(normal) ||
      !normal.evidenceIncomplete) return 20;
  if (cold.tryAppend(record(normal, 7), sequence) != RecorderResult::Accepted ||
      sequence != 2 * DurableSequenceReservation::Block + 42 ||
      lateStorage.items.back().envelope.controllerEpoch.value != 43 ||
      lateStorage.items.front().envelope.controllerEpoch.value != 42) return 21;

  // Exhausting a previously valid reservation is a degraded observation
  // drop. No metadata I/O is attempted from the append path.
  DurableTestStorage exhaustedStorage;
  ProductionDiagnosticRecorder exhausted(exhaustedStorage);
  if (!exhausted.beginNormal(ControllerEpoch{44}, client)) return 22;
  SessionStatus exhaustedStatus{};
  if (!exhausted.status(exhaustedStatus)) return 23;
  for (uint64_t i = 0; i < DurableSequenceReservation::Block; ++i) {
    if (exhausted.tryAppend(record(exhaustedStatus, static_cast<uint32_t>(i)),
                            sequence) != RecorderResult::Accepted)
      return 24;
  }
  if (exhausted.tryAppend(record(exhaustedStatus, 5000), sequence) !=
      RecorderResult::Dropped) return 25;
  if (!exhausted.status(exhaustedStatus) || !exhaustedStatus.evidenceIncomplete ||
      exhaustedStatus.lastFailure != FailureReason::SequenceReservationUnavailable)
    return 26;

  // Invalid reservation metadata is a different condition: recovery must fail
  // closed, and subsequent observations are explicitly dropped.
  lateStorage.boundaries.copies[0].state = BoundaryState::Invalid;
  if (cold.recoverStorage(false)) return 27;
  if (cold.tryAppend(record(normal, 8), sequence) != RecorderResult::Dropped) return 28;
  if (!cold.status(normal) || !normal.evidenceIncomplete ||
      normal.lastFailure != FailureReason::SequenceReservationUnavailable) return 29;

  // A v2 stream whose reservation metadata has vanished is not virgin media
  // and must never be silently reinitialised above a partial records file.
  DurableTestStorage missingMetadata;
  missingMetadata.streamExists = true;
  ProductionDiagnosticRecorder noSilentReset(missingMetadata);
  if (noSilentReset.beginNormal(ControllerEpoch{45}, client)) return 30;
  return 0;
}

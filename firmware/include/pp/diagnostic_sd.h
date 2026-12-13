#pragma once

// WP4A production diagnostic backend for the ESP32-S3 SD/FATFS path. This
// stores observation records only and never participates in race authority.

#include <Arduino.h>
#include <atomic>
#include <FS.h>
#include <string.h>


#include "diagnostic_contract.h"
#include "diagnostic_file_publication.h"
#include "diagnostic_roll_copy.h"
#include <stdlib.h>
#include "diagnostic_sequence_reservation.h"
#include "physical_sd_owner.h"

namespace pp {
namespace diagnostic {

class Esp32SpiSdDiagnosticStorage final : public DiagnosticStorage {
public:
  static constexpr int CsPin = PhysicalSdOwner::CsPin;
  static constexpr int MosiPin = PhysicalSdOwner::MosiPin;
  static constexpr int SckPin = PhysicalSdOwner::SckPin;
  static constexpr int MisoPin = PhysicalSdOwner::MisoPin;
  static constexpr uint32_t SpiFrequency = PhysicalSdOwner::SpiFrequency;

  // Provisional WP4 candidate bounds, pending real-card measurements.
  static constexpr size_t Capacity = 256;
  static constexpr size_t MaxPayloadBytes = 256;
  static constexpr size_t HeaderBytes = 16;
  static constexpr size_t EnvelopeBytes = 72;
  static constexpr size_t RecordOverheadBytes = 4 + EnvelopeBytes + 4;
  static constexpr size_t MaxFileBytes =
      HeaderBytes + Capacity * (RecordOverheadBytes + MaxPayloadBytes);

  enum class Layout { Integrated, FatShort };
  explicit Esp32SpiSdDiagnosticStorage(PhysicalSdOwner& owner,
                                       Layout layout = Layout::Integrated)
      : rootPath_(layout == Layout::FatShort ? "/pp-diag" : "/pp-diagnostics"),
        filePath_(layout == Layout::FatShort ? "/pp-diag/records.bin" : "/pp-diagnostics/records.bin"),
        temporaryPath_(layout == Layout::FatShort ? "/pp-diag/records.tmp" : "/pp-diagnostics/records.roll.tmp"),
        backupPath_(layout == Layout::FatShort ? "/pp-diag/records.bak" : "/pp-diagnostics/records.bak"),
        damagedPath_(layout == Layout::FatShort ? "/pp-diag/records.bad" : "/pp-diagnostics/records.bad"),
        migrationMarkerPath_(layout == Layout::FatShort ? "/pp-diag/managed.bin" : "/pp-diagnostics/managed.bin"),
        sequenceAPath_(layout == Layout::FatShort ? "/pp-diag/seq-a.bin" : "/pp-diagnostics/seq-a.bin"),
        sequenceBPath_(layout == Layout::FatShort ? "/pp-diag/seq-b.bin" : "/pp-diagnostics/seq-b.bin"),
        sequenceATemporaryPath_(layout == Layout::FatShort ? "/pp-diag/seq-a.tmp" : "/pp-diagnostics/seq-a.tmp"),
        sequenceBTemporaryPath_(layout == Layout::FatShort ? "/pp-diag/seq-b.tmp" : "/pp-diagnostics/seq-b.tmp"),
        owner_(owner) {}

  StorageResult begin(ControllerEpoch epoch) override {
    if (!epoch.valid())
      return fail(StorageResult::Invalid, FailureReason::InvalidRequest);
    epoch_ = epoch;
    auto lease = owner_.lock();
    if (!lease || !owner_.available())
      return fail(StorageResult::Unavailable, FailureReason::BackendUnavailable);
    const bool hadDiagnosticFiles = !owner_.missing(filePath_) || !owner_.missing(backupPath_) ||
        !owner_.missing(temporaryPath_) || !owner_.missing(damagedPath_) ||
        migrationMarkerPresent();
    bool createdFreshFile = false;
    closeReadCursor();
    mounted_ = true;
    owner_.mkdir(rootPath_);
    open_ = false;
    if (!restorePrimary()) {
      if (!owner_.missing(filePath_) || !owner_.missing(backupPath_) ||
          !owner_.missing(temporaryPath_) || !owner_.missing(damagedPath_) ||
          migrationMarkerPresent())
        return fail(StorageResult::Corrupt, FailureReason::CorruptRecord);
      // An existing reservation namespace without its diagnostic stream is
      // evidence loss, not a virgin card. Never silently create a new stream.
      if (!owner_.missing(sequenceAPath_) || !owner_.missing(sequenceBPath_) ||
          !owner_.missing(sequenceATemporaryPath_) ||
          !owner_.missing(sequenceBTemporaryPath_))
        return fail(StorageResult::Corrupt, FailureReason::CorruptRecord);
      if (!createFile() || !scanExisting(filePath_, true))
        return fail(StorageResult::WriteFailed, FailureReason::WriteFailure);
      createdFreshFile = true;
    }
    open_ = true;
    SequenceBoundaryStore boundaryStore(*this);
    const auto a = boundaryStore.read(0);
    const auto b = boundaryStore.read(1);
    const bool metadataVirgin = a.state == BoundaryState::Missing &&
        b.state == BoundaryState::Missing &&
        owner_.missing(sequenceATemporaryPath_) &&
        owner_.missing(sequenceBTemporaryPath_);
    const bool legacyStream = fileFormatVersion_ == 1;
    const bool initializationAllowed = metadataVirgin && !migrationMarkerPresent() &&
        (!hadDiagnosticFiles || createdFreshFile || legacyStream);
    if (!sequenceReservation_.reserve(boundaryStore, lastSequence_, initializationAllowed)) {
      sequenceReservationFaulted_ = true;
      return fail(StorageResult::Corrupt, FailureReason::CorruptRecord);
    }
    sequenceReservationFaulted_ = false;
    sequenceFloor_ = sequenceReservation_.floor();
    if (legacyStream && (!ensureMigrationMarker() || !migrateLegacyFile())) {
      sequenceReservationFaulted_ = true;
      return fail(StorageResult::WriteFailed, FailureReason::WriteFailure);
    }
    if (legacySequenceHistoryUncertain_) {
      health_ = StorageHealth::Degraded;
      lastFailure_ = FailureReason::LegacyMigration; // historical reservations cannot be reconstructed
    } else if (health_ != StorageHealth::Degraded) {
      health_ = StorageHealth::DurableSd;
      lastFailure_ = FailureReason::None;
    }
    return StorageResult::Accepted;
  }

  StorageResult tryAppend(const RecordView& record, uint64_t sequence) override {
    auto lease = owner_.lock();
    if (!lease || !open_)
      return fail(StorageResult::Unavailable, FailureReason::BackendUnavailable);
    if (record.payloadBytes > MaxPayloadBytes ||
        (record.payloadBytes != 0 && !record.payload))
      return fail(StorageResult::Invalid, FailureReason::PayloadFailure);
    if (sequenceReservationFaulted_)
      return fail(StorageResult::Busy, FailureReason::SequenceReservationUnavailable);
    // The recorder allocates monotonically, but enforce the durable-stream
    // invariant at the storage boundary too. Legacy duplicates remain in place;
    // no new record may duplicate or regress behind the retained maximum.
    if (sequence <= lastSequence_)
      return fail(StorageResult::Invalid, FailureReason::InvalidRequest);
    if (!sequenceReservation_.permits(sequence)) {
      sequenceReservationPending_ = true;
      return fail(StorageResult::Busy, FailureReason::SequenceReservationUnavailable);
    }
    const size_t body = EnvelopeBytes + record.payloadBytes;
    const size_t frame = 4 + body + 4;
    if (recordCount_ >= Capacity || fileBytes_ + frame > MaxFileBytes)
      return fail(StorageResult::Full, FailureReason::StorageFull);

    uint8_t bytes[RecordOverheadBytes + MaxPayloadBytes]{};
    size_t pos = 0;
    put32(bytes, pos, static_cast<uint32_t>(body));
    encodeEnvelope(record.envelope, sequence, bytes, pos);
    if (record.payloadBytes) {
      memcpy(bytes + pos, record.payload, record.payloadBytes);
      pos += record.payloadBytes;
    }
    put32(bytes, pos, checksum(bytes, pos));
    // Do not retain an append handle while the export path opens a read
    // handle.  Arduino SD/FATFS on the S3 does not reliably support those two
    // handles concurrently: the count can advance while the first read
    // fails.  A short-lived append handle keeps writes and reads independent.
    File output = owner_.open(filePath_, FILE_APPEND);
    if (!output) {
      open_ = false;
      writeRecoveryPending_ = true;
      return fail(StorageResult::WriteFailed, FailureReason::WriteFailure);
    }
    const size_t written = output.write(bytes, pos);
    output.flush();
    output.close();
    if (written != pos) {
      open_ = false;
      writeRecoveryPending_ = true;
      return fail(StorageResult::WriteFailed, FailureReason::WriteFailure);
    }
    ++recordCount_;
    fileBytes_ += pos;
    if (sequence > lastSequence_)
      lastSequence_ = sequence;
    ++revision_;
    return StorageResult::Accepted;
  }

  size_t count() const override { return recordCount_; }

  bool read(size_t wanted, RecordEnvelope& envelope, uint8_t* payload,
            size_t capacity, size_t& length) const override {
    auto lease = owner_.lock();
    if (!lease) { length = 0; return false; }
    length = 0;
    if (!mounted_ || wanted >= recordCount_)
      return false;
    // Keep no filesystem handle across calls. The owner lease therefore
    // covers the complete bounded read and append/export operations cannot
    // overlap on Arduino SD/FATFS.
    File input = owner_.open(filePath_, FILE_READ);
    if (!input || !input.seek(HeaderBytes)) {
      if (input) input.close();
      return false;
    }
    uint8_t frame[RecordOverheadBytes + MaxPayloadBytes]{};
    for (size_t index = 0; index <= wanted; ++index) {
      uint32_t body = 0;
      if (!readFrame(input, frame, body)) {
        input.close();
        return false;
      }
      if (index != wanted)
        continue;
      const size_t actual = body - EnvelopeBytes;
      if (actual > capacity || (actual && !payload)) {
        input.close();
        return false;
      }
      size_t pos = 4;
      decodeEnvelope(frame, pos, envelope);
      if (actual)
        memcpy(payload, frame + pos, actual);
      length = actual;
      input.close();
      return true;
    }
    input.close();
    return false;
  }

  bool readSequential(size_t index, size_t& cursor, RecordEnvelope& envelope,
                      uint8_t* payload, size_t capacity, size_t& length) const override {
    auto lease = owner_.lock();
    length = 0;
    if (!lease || !mounted_ || index >= recordCount_ || (index != 0 && cursor < HeaderBytes))
      return false;
    File input = owner_.open(filePath_, FILE_READ);
    if (!input || !input.seek(index == 0 ? HeaderBytes : cursor))
      return false;
    uint8_t frame[RecordOverheadBytes + MaxPayloadBytes]{};
    uint32_t body = 0;
    if (!readFrame(input, frame, body))
      return false;
    const size_t actual = body - EnvelopeBytes;
    if (actual > capacity || (actual && !payload))
      return false;
    size_t position = 4;
    decodeEnvelope(frame, position, envelope);
    if (actual) memcpy(payload, frame + position, actual);
    cursor = input.position();
    length = actual;
    return true;
  }

  StorageStatus status() const override {
    StorageStatus value{};
    value.health = health_;
    value.backend = BackendKind::ProductionSd;
    value.lastFailure = lastFailure_;
    value.durable = mounted_ && health_ == StorageHealth::DurableSd;
    return value;
  }

  StorageResult recover() override {
    auto lease = owner_.lock();
    if (!lease || !owner_.available())
      return fail(StorageResult::Unavailable, FailureReason::BackendUnavailable);
    mounted_ = true;
    closeReadCursor();
    open_ = false;
    if (!restorePrimary()) {
      health_ = StorageHealth::Degraded;
      lastFailure_ = FailureReason::CorruptRecord;
      return StorageResult::Corrupt;
    }
    SequenceBoundaryStore boundaryStore(*this);
    const auto a = boundaryStore.read(0);
    const auto b = boundaryStore.read(1);
    const bool metadataVirgin = a.state == BoundaryState::Missing &&
                                b.state == BoundaryState::Missing &&
                                owner_.missing(sequenceATemporaryPath_) &&
                                owner_.missing(sequenceBTemporaryPath_);
    const bool legacyStream = fileFormatVersion_ == 1;
    const bool legacyAllowed = metadataVirgin && legacyStream && !migrationMarkerPresent();
    if (!sequenceReservation_.reserve(boundaryStore, lastSequence_, legacyAllowed)) {
      sequenceReservationFaulted_ = true;
      health_ = StorageHealth::Degraded;
      lastFailure_ = FailureReason::CorruptRecord;
      return StorageResult::Corrupt;
    }
    sequenceReservationFaulted_ = false;
    sequenceFloor_ = sequenceReservation_.floor();
    if (legacyStream && (!ensureMigrationMarker() || !migrateLegacyFile())) {
      sequenceReservationFaulted_ = true;
      health_ = StorageHealth::Degraded;
      lastFailure_ = FailureReason::WriteFailure;
      return StorageResult::WriteFailed;
    }
    open_ = true;
    if (!backupRestored_ && !legacySequenceHistoryUncertain_) {
      health_ = StorageHealth::DurableSd;
      lastFailure_ = FailureReason::None;
    } else if (legacySequenceHistoryUncertain_) {
      health_ = StorageHealth::Degraded;
      lastFailure_ = FailureReason::LegacyMigration;
    }
    return StorageResult::Accepted;
  }

  template<class Recover>
  void serviceWriteRecovery(Recover recover) {
    auto lease = owner_.lock();
    if (!lease || !owner_.available() || !owner_.recoveryAllowed() ||
        (!writeRecoveryPending_ && !sequenceReservationPending_))
      return;
    writeRecoveryPending_ = false;
    sequenceReservationPending_ = false;
    recover();
  }

  StorageResult close() override {
    closeReadCursor();
    if (file_)
      file_.close();
    open_ = false;
    return StorageResult::Accepted;
  }

  // Rolling is performed only at the bounded-capacity boundary, never on an
  // ordinary append. A failed compaction is reported as a diagnostic fault;
  // it cannot affect product state or cause a retry loop.
  bool evictOldest() override {
    auto lease = owner_.lock();
    if (!lease) return failCompaction();
    if (!open_ || recordCount_ == 0 || !owner_.recoveryAllowed()) return false;
    // Never retry a failed bulk copy on every incoming Browser observation.
    if (rollFailed_ && uint32_t(millis()-rollFailedAt_) < 30000U) return false;
    closeReadCursor();
    file_.close();
    if (!discard(temporaryPath_)) return failCompaction();
    File input = owner_.open(filePath_, FILE_READ);
    File output = owner_.open(temporaryPath_, FILE_WRITE);
    uint8_t frame[RecordOverheadBytes + MaxPayloadBytes]{};
    uint32_t body = 0;
    // One transient block off the HTTP stack. No per-frame available()/write().
    auto* block = static_cast<uint8_t*>(malloc(RollBlockBytes));
    bool ok = block && input && output && fileBytes_ <= MaxFileBytes &&
              input.size() == fileBytes_ &&
              input.read(block, HeaderBytes) == HeaderBytes &&
              readFrame(input, frame, body) &&
              fileBytes_ >= HeaderBytes + body + 8 &&
              copyRetainedFrames(input, output, block, HeaderBytes,
                                 fileBytes_ - HeaderBytes - body - 8,
                                 [] { return millis(); });
    free(block);
    if (input) input.close();
    if (output) {
      output.flush();
      ok = ok && output.size() == fileBytes_ - body - 8;
      output.close();
    }
    if (!ok) {
      // Primary has not been touched. Do not rescan it on a copy timeout.
      rollFailed_ = true;
      rollFailedAt_ = millis();
      return failCompaction();
    }
    rollFailed_ = false;
    open_ = false;
    if (!publishCompaction(owner_, filePath_, backupPath_, temporaryPath_,
                                 [this](const char* path, bool publish) {
                                   return scanExisting(path, publish);
                                 })) {
      open_ = restorePrimary();
      return failCompaction();
    }
    open_ = true;
    ++revision_;
    return true;
  }
  uint64_t lastSequence() const override { return sequenceFloor_; }
  uint64_t revision() const override { return revision_.load(); }

private:
  const char* const rootPath_;
  const char* const filePath_;
  const char* const temporaryPath_;
  const char* const backupPath_;
  const char* const damagedPath_;
  const char* const migrationMarkerPath_;
  const char* const sequenceAPath_;
  const char* const sequenceBPath_;
  const char* const sequenceATemporaryPath_;
  const char* const sequenceBTemporaryPath_;
  static constexpr uint32_t HeaderMagic = 0x44494147U; // DIAG
  static constexpr uint16_t FormatVersion = 2;

  class SequenceBoundaryStore {
  public:
    explicit SequenceBoundaryStore(Esp32SpiSdDiagnosticStorage& storage) : storage_(storage) {}
    BoundaryCopy read(unsigned index) const {
      if (index > 1) return {BoundaryState::Invalid, {}};
      const char* path = storage_.sequencePath(index);
      if (storage_.owner_.missing(path)) return {BoundaryState::Missing, {}};
      if (!storage_.owner_.exists(path)) return {BoundaryState::Invalid, {}};
      return readPath(path);
    }
    bool publish(unsigned index, SequenceBoundary value) {
      if (index > 1 || !value.generation) return false;
      const char* target = storage_.sequencePath(index);
      const char* temporary = storage_.sequenceTemporaryPath(index);
      if (!storage_.discard(temporary)) return false;
      uint8_t bytes[SequenceBoundaryCodec::Size]{};
      SequenceBoundaryCodec::encode(value, bytes);
      File output = storage_.owner_.open(temporary, FILE_WRITE);
      if (!output) return false;
      const bool written = output.write(bytes, sizeof(bytes)) == sizeof(bytes);
      output.flush(); output.close();
      if (!written) return false;
      const auto staged = readPath(temporary);
      if (staged.state != BoundaryState::Valid ||
          staged.value.generation != value.generation ||
          staged.value.through != value.through) return false;
      if (storage_.owner_.exists(target)) {
        if (!storage_.owner_.remove(target)) return false;
      } else if (!storage_.owner_.missing(target)) return false;
      if (!storage_.owner_.rename(temporary, target)) return false;
      const auto committed = read(index);
      return committed.state == BoundaryState::Valid &&
             committed.value.generation == value.generation &&
             committed.value.through == value.through;
    }
  private:
    BoundaryCopy readPath(const char* path) const {
      File input = storage_.owner_.open(path, FILE_READ);
      uint8_t bytes[SequenceBoundaryCodec::Size]{};
      const bool ok = input && input.size() == sizeof(bytes) &&
                      input.read(bytes, sizeof(bytes)) == sizeof(bytes);
      if (input) input.close();
      SequenceBoundary value{};
      return ok && SequenceBoundaryCodec::decode(bytes, sizeof(bytes), value)
                 ? BoundaryCopy{BoundaryState::Valid, value}
                 : BoundaryCopy{BoundaryState::Invalid, {}};
    }
    Esp32SpiSdDiagnosticStorage& storage_;
  };
  const char* sequencePath(unsigned i) const { return i==0 ? sequenceAPath_ : sequenceBPath_; }
  const char* sequenceTemporaryPath(unsigned i) const { return i==0 ? sequenceATemporaryPath_ : sequenceBTemporaryPath_; }

  StorageResult fail(StorageResult result, FailureReason reason) {
    if (result == StorageResult::Full || result == StorageResult::Busy)
      health_ = StorageHealth::Degraded;
    else
      health_ = StorageHealth::Fault;
    lastFailure_ = reason;
    return result;
  }

  bool failCompaction() {
    health_ = StorageHealth::Degraded;
    if (!backupRestored_) lastFailure_ = FailureReason::StorageFull;
    return false;
  }

  bool createFile() {
    closeReadCursor();
    File output = owner_.open(filePath_, FILE_WRITE);
    if (!output)
      return false;
    uint8_t header[HeaderBytes]{};
    size_t pos = 0;
    put32(header, pos, HeaderMagic);
    put16(header, pos, FormatVersion);
    put16(header, pos, 0);
    put64(header, pos, epoch_.value);
    const bool ok = output.write(header, sizeof(header)) == sizeof(header);
    output.flush();
    output.close();
    recordCount_ = 0;
    fileBytes_ = HeaderBytes;
    lastSequence_ = 0;
    fileFormatVersion_ = FormatVersion;
    legacySequenceHistoryUncertain_ = false;
    return ok;
  }

  bool discard(const char* path) const {
    return owner_.missing(path) || owner_.remove(path);
  }

  // Upgrade a validated v1 legacy stream only after the durable reservation
  // pair is committed. The v2 header permanently distinguishes an allocator-
  // managed stream from legacy data if both reservation files later vanish.
  bool migrateLegacyFile() {
    if (fileFormatVersion_ != 1) return true;
    if (!discard(temporaryPath_)) return false;
    File input = owner_.open(filePath_, FILE_READ);
    File output = owner_.open(temporaryPath_, FILE_WRITE);
    if (!input || !output) {
      if (input) input.close();
      if (output) output.close();
      return false;
    }
    uint8_t header[HeaderBytes]{};
    bool ok = input.read(header, sizeof(header)) == sizeof(header) &&
              read32(header) == HeaderMagic && read16(header + 4) == 1;
    if (ok) {
      header[4] = uint8_t(FormatVersion);
      header[5] = uint8_t(FormatVersion >> 8);
      header[6] = 1; // legacy sequence history cannot be reconstructed
      header[7] = 0;
      ok = output.write(header, sizeof(header)) == sizeof(header);
    }
    uint8_t chunk[256]{};
    while (ok && input.available()) {
      const int available = input.available();
      const size_t wanted = available > static_cast<int>(sizeof(chunk))
                                ? sizeof(chunk) : static_cast<size_t>(available);
      const size_t got = input.read(chunk, wanted);
      ok = got == wanted && output.write(chunk, got) == got;
    }
    input.close();
    output.flush();
    output.close();
    if (!ok || !publishCompaction(owner_, filePath_, backupPath_, temporaryPath_,
                                  [this](const char* path, bool publish) {
                                    return scanExisting(path, publish);
                                  })) {
      (void)restorePrimary();
      return false;
    }
    ++revision_;
    return fileFormatVersion_ == FormatVersion;
  }

  bool migrationMarkerPresent() const {
    return !owner_.missing(migrationMarkerPath_);
  }

  bool ensureMigrationMarker() {
    if (migrationMarkerPresent()) return true;
    static constexpr uint8_t marker[8] = {'P', 'P', 'M', 'G', 1, 0, 0, 0};
    File output = owner_.open(migrationMarkerPath_, FILE_WRITE);
    if (!output) return false;
    const bool written = output.write(marker, sizeof(marker)) == sizeof(marker);
    output.flush();
    output.close();
    if (!written) return false;
    File input = owner_.open(migrationMarkerPath_, FILE_READ);
    uint8_t observed[sizeof(marker)]{};
    const bool verified = input && input.size() == sizeof(observed) &&
                          input.read(observed, sizeof(observed)) == sizeof(observed) &&
                          memcmp(observed, marker, sizeof(marker)) == 0;
    if (input) input.close();
    return verified;
  }

  bool isLegacyFile(const char* path) const {
    if (owner_.missing(path)) return false;
    File input = owner_.open(path, FILE_READ);
    uint8_t header[HeaderBytes]{};
    const bool legacy = input && input.read(header, sizeof(header)) == sizeof(header) &&
                        read32(header) == HeaderMagic && read16(header + 4) == 1 &&
                        read16(header + 6) == 0;
    if (input) input.close();
    return legacy;
  }

  bool restorePrimary() {
    bool restored = false;
    const bool valid = recoverPublication(owner_, filePath_, backupPath_, damagedPath_,
                              [this](const char* path, bool publish) {
                                return scanExisting(path, publish);
                              }, migrationMarkerPresent(),
                              [this](const char* path) { return isLegacyFile(path); },
                              restored);
    if (restored) {
      backupRestored_ = true;
      health_ = StorageHealth::Degraded;
      lastFailure_ = FailureReason::CorruptRecord;
    }
    return valid;
  }

  bool scanExisting(const char* path, bool publish) const {
    closeReadCursor();
    File input = owner_.open(path, FILE_READ);
    if (!input)
      return false;
    uint8_t header[HeaderBytes]{};
    if (input.read(header, sizeof(header)) != sizeof(header)) {
      input.close();
      return false;
    }
    const uint16_t version = read16(header + 4);
    const uint16_t flags = read16(header + 6);
    if (read32(header) != HeaderMagic ||
        (version != 1 && version != FormatVersion) ||
        (version == 1 && flags != 0) ||
        (version == FormatVersion && (flags & ~uint16_t(1)) != 0)) {
      input.close();
      return false;
    }
    if (!input.seek(HeaderBytes)) {
      input.close();
      return false;
    }
    size_t records = 0, bytes = HeaderBytes;
    uint64_t sequence = 0;
    uint8_t frame[RecordOverheadBytes + MaxPayloadBytes]{};
    const size_t expected = input.size();
    while (bytes < expected) {
      uint32_t body = 0;
      if (!readFrame(input, frame, body)) {
        input.close();
        return false;
      }
      ++records;
      bytes += 4 + body + 4;
      size_t pos = 4;
      RecordEnvelope envelope{};
      decodeEnvelope(frame, pos, envelope);
      if (envelope.sequence > sequence)
        sequence = envelope.sequence;
      if (records > Capacity || bytes > MaxFileBytes) {
        input.close();
        return false;
      }
    }
    const bool complete = bytes == expected && bytes == input.size();
    input.close();
    if (!complete)
      return false;
    if (publish) {
      recordCount_ = records;
      fileBytes_ = bytes;
      lastSequence_ = sequence;
      fileFormatVersion_ = version;
      legacySequenceHistoryUncertain_ = (flags & 1U) != 0;
      ++revision_;
    }
    return true;
  }

  static bool readFrame(File& input, uint8_t* frame, uint32_t& body) {
    uint8_t lengthBytes[4]{};
    if (input.read(lengthBytes, sizeof(lengthBytes)) != sizeof(lengthBytes))
      return false;
    body = read32(lengthBytes);
    if (body < EnvelopeBytes || body > EnvelopeBytes + MaxPayloadBytes)
      return false;
    memcpy(frame, lengthBytes, sizeof(lengthBytes));
    if (input.read(frame + 4, body) != body ||
        input.read(frame + 4 + body, 4) != 4)
      return false;
    return checksum(frame, 4 + body) == read32(frame + 4 + body);
  }

  static void put16(uint8_t* out, size_t& pos, uint16_t value) {
    out[pos++] = uint8_t(value);
    out[pos++] = uint8_t(value >> 8);
  }
  static void put32(uint8_t* out, size_t& pos, uint32_t value) {
    for (unsigned i = 0; i < 4; ++i)
      out[pos++] = uint8_t(value >> (i * 8));
  }
  static void put64(uint8_t* out, size_t& pos, uint64_t value) {
    for (unsigned i = 0; i < 8; ++i)
      out[pos++] = uint8_t(value >> (i * 8));
  }
  static uint16_t read16(const uint8_t* in) {
    return uint16_t(in[0]) | (uint16_t(in[1]) << 8);
  }
  static uint32_t read32(const uint8_t* in) {
    return uint32_t(in[0]) | (uint32_t(in[1]) << 8) |
           (uint32_t(in[2]) << 16) | (uint32_t(in[3]) << 24);
  }
  static uint64_t read64(const uint8_t* in) {
    uint64_t value = 0;
    for (unsigned i = 0; i < 8; ++i)
      value |= uint64_t(in[i]) << (i * 8);
    return value;
  }
  static uint32_t checksum(const uint8_t* data, size_t length) {
    uint32_t value = 2166136261U;
    while (length--)
      value = (value ^ *data++) * 16777619U;
    return value;
  }

  static void encodeEnvelope(const RecordEnvelope& value, uint64_t sequence,
                             uint8_t* out, size_t& pos) {
    put16(out, pos, value.formatVersion);
    out[pos++] = uint8_t(value.kind);
    out[pos++] = uint8_t(value.severity);
    put64(out, pos, value.controllerEpoch.value);
    put64(out, pos, value.session.value);
    put64(out, pos, value.client.value);
    put64(out, pos, sequence);
    put64(out, pos, value.timestamp);
    put32(out, pos, value.correlation.request);
    put32(out, pos, value.correlation.event);
    put32(out, pos, value.correlation.parent);
    put64(out, pos, value.traceId);
    put32(out, pos, value.payloadType);
    out[pos++] = uint8_t(value.operation);
    out[pos++] = 0; out[pos++] = 0; out[pos++] = 0;
  }

  static void decodeEnvelope(const uint8_t* in, size_t& pos,
                             RecordEnvelope& value) {
    value.formatVersion = read16(in + pos); pos += 2;
    value.kind = EventKind(in[pos++]);
    value.severity = Severity(in[pos++]);
    value.controllerEpoch.value = read64(in + pos); pos += 8;
    value.session.value = read64(in + pos); pos += 8;
    value.client.value = read64(in + pos); pos += 8;
    value.sequence = read64(in + pos); pos += 8;
    value.timestamp = read64(in + pos); pos += 8;
    value.correlation.request = read32(in + pos); pos += 4;
    value.correlation.event = read32(in + pos); pos += 4;
    value.correlation.parent = read32(in + pos); pos += 4;
    value.traceId = read64(in + pos); pos += 8;
    value.payloadType = read32(in + pos); pos += 4;
    value.operation = OperationName(in[pos++]); pos += 3;
  }

  mutable File file_;
  mutable File readFile_;
  mutable size_t readIndex_ = 0;
  mutable bool readOpen_ = false;
  mutable uint64_t readRevision_ = 0;
  PhysicalSdOwner& owner_;
  ControllerEpoch epoch_{};
  StorageHealth health_ = StorageHealth::Fault;
  FailureReason lastFailure_ = FailureReason::None;
  mutable size_t recordCount_ = 0;
  mutable size_t fileBytes_ = 0;
  mutable uint64_t lastSequence_ = 0;
  mutable uint16_t fileFormatVersion_ = FormatVersion;
  mutable bool legacySequenceHistoryUncertain_ = false;
  DurableSequenceReservation sequenceReservation_{};
  uint64_t sequenceFloor_ = 0;
  mutable std::atomic<uint32_t> revision_{0};
  bool rollFailed_ = false;
  uint32_t rollFailedAt_ = 0;
  bool writeRecoveryPending_ = false;
  bool sequenceReservationPending_ = false;
  bool sequenceReservationFaulted_ = false;
  bool backupRestored_ = false;
  bool mounted_ = false;
  bool open_ = false;

  void closeReadCursor() const {
    if (readFile_)
      readFile_.close();
    readIndex_ = 0;
    readOpen_ = false;
    readRevision_ = 0;
  }
};

} // namespace diagnostic
} // namespace pp

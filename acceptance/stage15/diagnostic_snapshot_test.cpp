#include <cassert>
#include <string>

#include "pp/diagnostic_memory.h"
#include "pp/diagnostic_production.h"
#include "pp/diagnostic_snapshot.h"

using namespace pp::diagnostic;

struct Writer final : DiagnosticExportSink {
  ProductionDiagnosticRecorder& recorder;
  DiagnosticSnapshot& snapshot;
  bool abort = false;
  unsigned chunks = 0;
  std::string bytes;

  Writer(ProductionDiagnosticRecorder& recorder, DiagnosticSnapshot& snapshot)
      : recorder(recorder), snapshot(snapshot) {}

  bool write(const char* data, size_t length) override {
    if (++chunks == 2) {
      const uint8_t payload[] = {0xab, 0xcd};
      RecordView record{};
      record.payload = payload;
      record.payloadBytes = sizeof(payload);
      uint64_t sequence = 0;
      assert(recorder.tryAppend(record, sequence) == RecorderResult::Accepted);
      snapshot.requestRefresh();
      snapshot.tick(recorder, true);
      assert(!snapshot.acquire());  // A second reader cannot steal the buffer.
      if (abort) return false;
    }
    bytes.append(data, length);
    return true;
  }
};

int main() {
  MemoryDiagnosticStorage storage;
  ProductionDiagnosticRecorder recorder(storage);
  assert(recorder.beginNormal({17}, {1}));
  uint64_t sequence = 0;
  assert(recorder.tryAppend({}, sequence) == RecorderResult::Accepted);
  assert(recorder.tryAppend({}, sequence) == RecorderResult::Accepted);

  static DiagnosticSnapshot::Entry entries[DiagnosticSnapshot::Capacity]{};
  DiagnosticSnapshot snapshot;
  snapshot.bind(entries);
  assert(!snapshot.acquire());
  snapshot.tick(recorder, false);
  assert(!snapshot.acquire()); // Live race cannot begin a snapshot.
  snapshot.tick(recorder, true);
  assert(!snapshot.acquire()); // Only one frame per preparation pass.
  snapshot.tick(recorder, true);
  assert(snapshot.acquire() && snapshot.count() == 2);
  DiagnosticExportMetadata metadata{};
  metadata.snapshotSource = "settled-cache";
  metadata.storageFailureReason = static_cast<uint8_t>(FailureReason::LegacyMigration);
  DiagnosticExportResult result{};
  Writer written(recorder, snapshot);
  assert(DiagnosticExport::write(snapshot, metadata, 0, written, result));
  assert(result.complete && result.exportedRecords == 2);
  assert(written.bytes.find("\\"storageFailureReason\\":13") != std::string::npos);
  assert(recorder.count() == 3 && written.bytes.find("ABCD") == std::string::npos);
  snapshot.release();

  snapshot.tick(recorder, true);
  snapshot.tick(recorder, false); // Racing closes only the prepared prefix.
  assert(snapshot.acquire() && snapshot.count() == 1 && snapshot.incomplete());
  metadata.snapshotIncomplete = true;
  Writer aborted(recorder, snapshot);
  aborted.abort = true;
  assert(!DiagnosticExport::write(snapshot, metadata, 0, aborted, result));
  assert(result.writeFailed && recorder.count() == 4);
  snapshot.release();

  for (unsigned i = 0; i < 4; ++i) snapshot.tick(recorder, true);
  assert(snapshot.acquire() && snapshot.count() == 4 && !snapshot.incomplete());
  snapshot.release();
}

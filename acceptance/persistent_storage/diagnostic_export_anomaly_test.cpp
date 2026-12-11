#include <cassert>
#include <cstdint>
#include <string>

#include "pp/diagnostic_export.h"

using namespace pp::diagnostic;

struct Reader {
  uint64_t sequences[4] = {10, 11, 11, 9};
  size_t count() const { return 4; }
  uint64_t revision() const { return 7; }
  bool read(size_t index, RecordEnvelope& envelope, uint8_t*,
            size_t, size_t& length) const {
    if (index >= 4) return false;
    envelope = {};
    envelope.sequence = sequences[index];
    length = 0;
    return true;
  }
};

struct Sink final : DiagnosticExportSink {
  std::string output;
  bool write(const char* data, size_t length) override {
    output.append(data, length);
    return true;
  }
};

static size_t occurrences(const std::string& text, const std::string& needle) {
  size_t count = 0, at = 0;
  while ((at = text.find(needle, at)) != std::string::npos) {
    ++count;
    at += needle.size();
  }
  return count;
}

int main() {
  // Historical duplicates/regressions remain verbatim in storage/export.
  // Export flags the anomaly; it must not renumber or silently discard rows.
  Reader reader;
  Sink sink;
  DiagnosticExportMetadata metadata{};
  metadata.capability = "LIMITED";
  DiagnosticExportResult result{};
  assert(DiagnosticExport::write(reader, metadata, 0, sink, result));

  assert(result.snapshotRecords == 4);
  assert(result.exportedRecords == 4);
  assert(result.duplicateSequence);
  assert(!result.complete);
  assert(occurrences(sink.output, "\"type\":\"record\"") == 4);
  assert(occurrences(sink.output, "\"sequence\":11") == 2);
  assert(sink.output.find("\"sequence\":9") != std::string::npos);
  assert(sink.output.find("\"duplicateSequence\":true") != std::string::npos);
  assert(sink.output.find("\"evidenceIncomplete\":true") != std::string::npos);
}

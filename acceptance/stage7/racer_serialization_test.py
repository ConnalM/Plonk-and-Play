import json
from pathlib import Path
import subprocess
import tempfile


root = Path(__file__).resolve().parents[2]
source = (root / "firmware/include/pp/browser_interface.h").read_text(encoding="utf-8")
helpers = source[source.index("  static bool appendJson("):source.index("  static bool serializeState(")]
start = source.index("  static bool serializeRacers(")
serializer = source[start:source.index("\n  }", start) + len("\n  }")]

# Compile the production serializer and formatter with the real catalog and
# proposal types, without requiring Arduino or linking the HTTP server.
fixture = r'''
#include "pp/mug_catalog.h"
#include "pp/session_definition.h"
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <map>
#include <vector>
using namespace pp;
static bool appendJson(char*, size_t, size_t&, const char*, ...)
    __attribute__((format(printf, 4, 5)));
'''
fixture += helpers + serializer + r'''
class EmptyStore : public Store {
 public:
  bool available() const override { return true; }
  bool read(unsigned slot, uint8_t* data, size_t size) override {
    const auto entry = slots.find(slot);
    if (entry == slots.end() || entry->second.size() != size) return false;
    std::memcpy(data, entry->second.data(), size);
    return true;
  }
  bool write(unsigned slot, const uint8_t* data, size_t size) override {
    slots[slot].assign(data, data + size);
    return true;
  }
 private:
  std::map<unsigned, std::vector<uint8_t>> slots;
};

int main() {
  EmptyStore store;
  MugCatalog catalog(store);
  assert(catalog.load() == MugCatalog::LoadResult::Empty);
  uint32_t active = 0, archived = 0;
  assert(catalog.create("A \"quoted\" \\ name", active) == MugCatalog::Result::Accepted);
  assert(catalog.create("Retired", archived) == MugCatalog::Result::Accepted);
  assert(catalog.archive(archived) == MugCatalog::Result::Accepted);
  auto emit = [](uint32_t first, uint32_t second, const MugCatalog* entries) {
    ProposedRaceSetup setup{};
    setup.activeLanes = 2;
    setup.entries[0].mugId = first;
    setup.entries[1].mugId = second;
    char json[4096];
    size_t length = 0;
    assert(serializeRacers(&setup, entries, 42, json, sizeof(json), length));
    assert(length == std::strlen(json));
    std::puts(json);
  };
  emit(1, 2, nullptr); // Standalone Core without a catalog.
  emit(active, archived, &catalog);
  emit(999, 1, &catalog);
}
'''

with tempfile.TemporaryDirectory() as directory:
    cpp = Path(directory) / "racer_serialization.cpp"
    exe = Path(directory) / "racer_serialization.exe"
    cpp.write_text(fixture, encoding="utf-8")
    subprocess.run([
        "g++", "-std=c++17", "-Wformat=2", "-Werror=format",
        "-I", str(root / "firmware/include"), str(cpp), "-o", str(exe),
    ], check=True)
    builtin, catalog, unknown = map(json.loads, subprocess.check_output([str(exe)], text=True).splitlines())

for response in (builtin, catalog, unknown):
    assert response["formatVersion"] == 1 and response["proposalRevision"] == 42
    assert [r["lane"] for r in response["assignments"]] == [1, 2]

assert builtin["racers"] == [
    {"id": i, "builtin": True, "name": f"MUG {i}"} for i in (1, 2)
]
assert catalog["racers"] == builtin["racers"] + [
    {"id": 3, "builtin": False, "name": 'A "quoted" \\ name'}
]

for response, expected in (
    (builtin, [(1, "MUG 1", "ACTIVE"), (2, "MUG 2", "ACTIVE")]),
    (catalog, [(3, 'A "quoted" \\ name', "ACTIVE"), (4, "Retired", "ARCHIVED")]),
    (unknown, [(999, "MUG 999", "UNKNOWN"), (1, "MUG 1", "ACTIVE")]),
):
    for row, (mug_id, name, status) in zip(response["assignments"], expected):
        assert row == {
            "lane": row["lane"], "mugId": mug_id, "name": name, "status": status,
            "selectable": status == "ACTIVE", "reconciliationRequired": status != "ACTIVE",
        }
print("Production Racers serializer and JSON parsing: PASS")

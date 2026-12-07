#include <array>
#include <cassert>
#include <cstring>
#include <vector>

#include "pp/persistent_storage.h"
#include "pp/sd_slot_filename.h"

using namespace pp;

class BenchStore final : public Store {
public:
  std::array<std::vector<uint8_t>, 213> slots;
  int unreadable = -1;
  bool rejectWrites = false;
  unsigned reads = 0;
  unsigned writes = 0;
  bool available() const override { return true; }

  ReadResult readResult(unsigned slot, uint8_t* out, size_t size) override {
    ++reads;
    if (static_cast<int>(slot) == unreadable) return ReadResult::Failed;
    const auto& value = slots.at(slot);
    if (value.empty()) return ReadResult::Missing;
    std::memset(out, 0, size);
    if (value.size() == size) std::memcpy(out, value.data(), size);
    return ReadResult::Readable;
  }

  bool read(unsigned slot, uint8_t* out, size_t size) override {
    return readResult(slot, out, size) == ReadResult::Readable;
  }

  bool write(unsigned slot, const uint8_t* bytes, size_t size) override {
    ++writes;
    if (rejectWrites) return false;
    slots.at(slot).assign(bytes, bytes + size);
    return true;
  }
};

static void historyReconstruction() {
  BenchStore sd;
  const uint8_t payload[] = {1, 2, 3};
  uint32_t sequence = 0;
  SlotHistoryStore fresh(sd);
  assert(fresh.reconstruct() && fresh.count() == 0);
  assert(fresh.append(payload, sizeof(payload), sequence) && sequence == 1);
  assert(fresh.append(payload, sizeof(payload), sequence) && sequence == 2);
  const auto saved = sd.slots;
  const unsigned writes = sd.writes;

  sd.unreadable = 6;
  SlotHistoryStore degraded(sd);
  assert(degraded.reconstruct() && degraded.count() == 1);
  assert(degraded.health() == StoreHealth::Unavailable);
  uint8_t readback[sizeof(payload)]{};
  size_t size = 0;
  assert(degraded.loadNewest(0, readback, sizeof(readback), size, sequence) && sequence == 1);
  assert(!degraded.append(payload, sizeof(payload), sequence) && !degraded.clear());
  assert(sd.writes == writes && sd.slots == saved);

  BenchStore corrupt;
  corrupt.slots[6] = {0xff};
  SlotHistoryStore damaged(corrupt);
  assert(!damaged.reconstruct() && damaged.health() == StoreHealth::Corrupt);
  assert(!damaged.append(payload, sizeof(payload), sequence) && corrupt.writes == 0);
  corrupt.unreadable = 6;
  SlotHistoryStore unavailable(corrupt);
  assert(!unavailable.reconstruct() && unavailable.health() == StoreHealth::Unavailable);
  assert(!unavailable.clear() && corrupt.writes == 0);
}

static void deferredRecords() {
  using Records = VersionedTrackRecordStore;
  BenchStore sd;
  Records records(sd, Records::Publication::Deferred);
  TrackRecordStore::Snapshot snapshot{};
  assert(!records.snapshot(snapshot) && !records.observe(1, 1000));
  assert(records.reconstruct());
  const unsigned reads = sd.reads;
  assert(records.observe(1, 1700) && records.observe(2, 1500) && records.observe(1, 1600));
  assert(records.hasPending() && sd.reads == reads && sd.writes == 0);
  assert(records.snapshot(snapshot) && snapshot.trackRecord == 0);
  assert(records.flushPending() && !records.hasPending() && sd.writes == 1);
  Records restarted(sd, Records::Publication::Deferred);
  assert(restarted.reconstruct() && restarted.snapshot(snapshot));
  assert(snapshot.trackRecord == 1500 && snapshot.lanePb[0] == 1600 && snapshot.lanePb[1] == 1500);

  assert(restarted.observe(1, 1300));
  const auto committed = sd.slots;
  sd.rejectWrites = true;
  assert(!restarted.flushPending() && !restarted.hasPending());
  assert(!restarted.observe(1, 1200) && restarted.flushPending());
  assert(restarted.snapshot(snapshot) && snapshot.trackRecord == 1500 && sd.slots == committed);

  const int present = sd.slots[7].empty() ? 209 : 7;
  sd.unreadable = present == 7 ? 209 : 7;
  Records degraded(sd, Records::Publication::Deferred);
  assert(degraded.reconstruct() && degraded.snapshot(snapshot) && snapshot.trackRecord == 1500);
  assert(!degraded.observe(1, 1100) && sd.slots == committed);
  sd.unreadable = present;
  Records unavailable(sd, Records::Publication::Deferred);
  assert(!unavailable.reconstruct() && !unavailable.snapshot(snapshot));
}

int main() {
  historyReconstruction();
  deferredRecords();
  char filename[sd_detail_filename::Capacity]{};
  sd_detail_filename::format(filename, UINT32_MAX, UINT8_MAX, false);
  assert(std::strcmp(filename, "FFFFFFFF.TFF") == 0);
  sd_detail_filename::format(filename, 0, 0, true);
  assert(std::strcmp(filename, "00000000.S00") == 0);
  assert(sd_detail_filename::isTemporary("/pp-p1/ppactive/ffffffff.tff"));
  assert(!sd_detail_filename::isTemporary("slot-212.tmp"));
  assert(!sd_detail_filename::isTemporary("00000000.TGG"));
}

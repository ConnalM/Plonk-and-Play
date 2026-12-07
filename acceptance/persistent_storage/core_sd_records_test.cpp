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
  int busy = -1;
  bool rejectWrites = false;
  unsigned reads = 0;
  unsigned writes = 0;
  bool available() const override { return true; }

  ReadResult readResult(unsigned slot, uint8_t* out, size_t size) override {
    ++reads;
    if (static_cast<int>(slot) == busy) return ReadResult::Busy;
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
  HistoryStore::IndexSnapshot index{};
  assert(fresh.snapshotIndex(index) && index.count == 2 && index.sequences[0] == 2);
  assert(fresh.append(payload, sizeof(payload), sequence) && sequence == 3);
  uint8_t stable[sizeof(payload)]{};
  size_t stableSize = 0;
  assert(fresh.loadSequence(index.sequences[0], stable, sizeof(stable), stableSize, sequence));
  assert(sequence == 2 && stableSize == sizeof(payload));
  sd.busy = 6;
  SlotHistoryStore contested(sd);
  assert(!contested.snapshotIndex(index));
  sd.busy = -1;
  assert(contested.snapshotIndex(index) && index.count == 3 && index.sequences[0] == 3);
  const auto saved = sd.slots;
  const unsigned writes = sd.writes;

  sd.unreadable = 208;
  SlotHistoryStore degraded(sd);
  assert(degraded.reconstruct() && degraded.count() == 2);
  assert(degraded.health() == StoreHealth::Unavailable);
  uint8_t readback[sizeof(payload)]{};
  size_t size = 0;
  assert(degraded.loadNewest(0, readback, sizeof(readback), size, sequence) && sequence == 2);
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
  sd.busy = 7;
  assert(!records.reconstruct() && !records.observe(1, 1000));
  sd.busy = -1;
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

  // Discard the old runtime only after a controlled reboot. The same
  // committed bytes are reconstructed by both publication policies.
  sd.unreadable = -1;
  sd.rejectWrites = false;
  Records integrated(sd);
  assert(integrated.reconstruct() && integrated.snapshot(snapshot));
  assert(snapshot.trackRecord == 1500 && integrated.observe(2, 1400));
  assert(integrated.snapshot(snapshot) && snapshot.trackRecord == 1400);
  sd.slots[present == 7 ? 209 : 7].resize(5);
  Records damagedPeer(sd);
  assert(damagedPeer.reconstruct() && damagedPeer.snapshot(snapshot));
  assert(snapshot.trackRecord == 1500 && damagedPeer.observe(2, 1350));
  Records freshBoot(sd, Records::Publication::Deferred);
  assert(freshBoot.reconstruct() && freshBoot.snapshot(snapshot) && snapshot.trackRecord == 1350);
}

int main() {
  historyReconstruction();
  deferredRecords();
  char filename[sd_detail_filename::Capacity]{};
  sd_detail_filename::format(filename, UINT8_MAX, false);
  assert(std::strcmp(filename, "ACTIVE.TFF") == 0);
  sd_detail_filename::format(filename, 0, true);
  assert(std::strcmp(filename, "ACTIVE.S00") == 0);
}

#pragma once
#include <stdint.h>

namespace pp::diagnostic {

// Pure reservation policy. Store adapters must verify publication before
// returning true, and distinguish missing metadata from unreadable metadata.
// A suspect peer can hide a later consumed reservation: never fall back.
struct SequenceBoundary {
  uint64_t generation = 0;
  uint64_t through = 0; // inclusive upper bound, never a record count
};
enum class BoundaryState { Missing, Valid, Invalid };
struct BoundaryCopy {
  BoundaryState state = BoundaryState::Missing;
  SequenceBoundary value{};
};

class DurableSequenceReservation {
public:
  static constexpr uint64_t Block = 4096;
  template<class Store>
  bool reserve(Store& store, uint64_t observed, bool cleanVirginOrLegacy) {
    ready_ = false;
    const auto a = store.read(0);
    const auto b = store.read(1);
    if (a.state == BoundaryState::Invalid || b.state == BoundaryState::Invalid)
      return false;
    const bool av = a.state == BoundaryState::Valid;
    const bool bv = b.state == BoundaryState::Valid;
    uint64_t base = observed, generation = 0;
    unsigned target = 0;
    if (!av && !bv) {
      if (!cleanVirginOrLegacy) return false;
      // Establish both copies before consuming any allocation.
      if (!store.publish(0, {1, observed}) ||
          !store.publish(1, {1, observed})) return false;
      generation = 1;
      target = 0;
    } else {
      if (!av || !bv || !a.value.generation || !b.value.generation)
        return false;
      const auto& newer = a.value.generation >= b.value.generation ? a.value : b.value;
      const auto& older = a.value.generation >= b.value.generation ? b.value : a.value;
      if (newer.generation - older.generation > 1 ||
          (newer.generation == older.generation && newer.through != older.through) ||
          (newer.generation == older.generation + 1 &&
           (older.through > UINT64_MAX - Block ||
            newer.through != older.through + Block)) ||
          observed > newer.through)
        return false;
      base = newer.through;
      generation = newer.generation;
      target = a.value.generation <= b.value.generation ? 0 : 1;
    }
    if (generation == UINT64_MAX || base > UINT64_MAX - Block) return false;
    const SequenceBoundary next{generation + 1, base + Block};
    if (!store.publish(target, next)) return false;
    floor_ = base;
    limit_ = next.through;
    ready_ = true;
    return true;
  }

  bool permits(uint64_t sequence) const {
    return ready_ && sequence > floor_ && sequence <= limit_;
  }
  uint64_t floor() const { return floor_; }
  uint64_t limit() const { return limit_; }
  bool ready() const { return ready_; }
  // The next sequence is strictly greater than floor and never exceeds limit.
  // A failed/ambiguous publication leaves the allocator unusable until a
  // fresh boot/recovery can inspect both durable copies.
  bool exhausted(uint64_t next) const { return !ready_ || next <= floor_ || next > limit_; }
private:
  uint64_t floor_ = 0, limit_ = 0;
  bool ready_ = false;
};

} // namespace pp::diagnostic

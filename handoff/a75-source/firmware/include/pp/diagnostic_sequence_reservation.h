#pragma once
#include <stddef.h>
#include <stdint.h>

namespace pp::diagnostic {

// Pure reservation policy. Store adapters must verify publication before
// returning true, and distinguish missing metadata from unreadable metadata.
// A suspect peer can hide a later consumed reservation: never fall back.
struct SequenceBoundary {
  uint64_t generation = 0;
  uint64_t through = 0; // inclusive upper bound, never a record count
};

struct SequenceBoundaryCodec {
  static constexpr size_t Size = 28;
  static constexpr uint32_t Magic = 0x51534551U; // QSEQ
  static constexpr uint16_t Version = 1;

  static uint32_t checksum(const uint8_t* bytes, size_t length) {
    uint32_t value = 2166136261U;
    while (length--) value = (value ^ *bytes++) * 16777619U;
    return value;
  }
  static void encode(SequenceBoundary value, uint8_t* out) {
    for (size_t i = 0; i < Size; ++i) out[i] = 0;
    put32(out, 0, Magic); put16(out, 4, Version);
    put64(out, 8, value.generation); put64(out, 16, value.through);
    put32(out, 24, checksum(out, 24));
  }
  static bool decode(const uint8_t* in, size_t length, SequenceBoundary& value) {
    if (!in || length != Size || get32(in) != Magic ||
        get16(in + 4) != Version || get16(in + 6) != 0 ||
        get32(in + 24) != checksum(in, 24))
      return false;
    value = {get64(in + 8), get64(in + 16)};
    return value.generation != 0;
  }
private:
  static uint16_t get16(const uint8_t* p) { return uint16_t(p[0]) | (uint16_t(p[1]) << 8); }
  static uint32_t get32(const uint8_t* p) {
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) |
           (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
  }
  static uint64_t get64(const uint8_t* p) {
    uint64_t value = 0;
    for (unsigned i = 0; i < 8; ++i) value |= uint64_t(p[i]) << (i * 8);
    return value;
  }
  static void put16(uint8_t* p, size_t at, uint16_t value) {
    p[at] = uint8_t(value); p[at + 1] = uint8_t(value >> 8);
  }
  static void put32(uint8_t* p, size_t at, uint32_t value) {
    for (unsigned i = 0; i < 4; ++i) p[at + i] = uint8_t(value >> (i * 8));
  }
  static void put64(uint8_t* p, size_t at, uint64_t value) {
    for (unsigned i = 0; i < 8; ++i) p[at + i] = uint8_t(value >> (i * 8));
  }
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

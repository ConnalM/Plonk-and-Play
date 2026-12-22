#pragma once
#include "core.h"

namespace pp::tof {

// Hardware-neutral first increment for a two-port VL53L4CD installation.
// No register driver, calibration, board GPIO assignment or sporting approval
// is implied. The transport must return each new measurement only once,
// after validating its ranging status and I2C transfer/interrupt clear.
enum class PollResult : uint8_t { NotReady, Valid, Invalid, Missing, Fault };
struct Reading {
  PollResult result = PollResult::NotReady;
  uint16_t mm = 0;
  // Core monotonic timestamp of the observed data-ready event, NOT a
  // reconstructed optical crossing or an assumed exact 10 ms period.
  Time observedAt = 0;
};
class RangePort {
 public:
  virtual ~RangePort() = default;
  // Must not block waiting for ranging; each port must have a bounded
  // transaction timeout. sampleTime is the InputModule observation time;
  // any returned observation must be at or before it.
  virtual Reading poll(uint8_t port, Time sampleTime) = 0;
};
struct LaneConfig {
  // Explicit installation-specific thresholds; no guessed gantry height.
  uint16_t occupiedAtOrBelowMm = 0;
  uint16_t clearAtOrAboveMm = 0;
  Time maxSampleGapUs = 0;
  uint8_t clearSamples = 2;
  bool valid() const {
    return occupiedAtOrBelowMm > 0 &&
           clearAtOrAboveMm > occupiedAtOrBelowMm &&
           clearAtOrAboveMm <= 1300 && maxSampleGapUs > 0 &&
           clearSamples > 0;
  }
};

// Physical port identity, not a claimed unique sensor serial number.
// Replacement cannot be authenticated merely by reading a chip model ID.
constexpr InputIdentity portIdentity(uint8_t lane) {
  return InputIdentity(0x43505245u, lane);
}

class TwoLaneProvider final : public DetectorProvider {
 public:
  explicit TwoLaneProvider(RangePort& port) : port_(port) {
    for (uint8_t i = 0; i < 2; ++i) lanes_[i].state.identity = portIdentity(i+1);
  }
  uint8_t detectorCount() const override { return 2; }
  DetectorStatus status(uint8_t index) const override {
    return index < 2 ? lanes_[index].state : DetectorStatus{};
  }
  // Explicit setup only while racing is disabled. A fault never auto-arms.
  // Core must independently qualify installation/timing/storage before START.
  bool configure(uint8_t index, const LaneConfig& config) {
    if (index >= 2 || !config.valid()) return false;
    Lane fresh{};
    fresh.config = config;
    fresh.configured = true;
    fresh.state.identity = portIdentity(index+1);
    lanes_[index] = fresh;
    return true;
  }
  bool sample(uint8_t index, Time now, Time& triggerTime) override {
    if (index >= 2) return false;
    Lane& lane = lanes_[index];
    if (!lane.configured || lane.latched) return false;
    if (lane.havePoll && (now < lane.lastPoll ||
        now-lane.lastPoll > lane.config.maxSampleGapUs))
      return fail(lane, PollResult::Fault);
    if (!lane.havePoll) lane.firstPoll = now;
    lane.havePoll = true;
    lane.lastPoll = now;
    const Reading r = port_.poll(index, now);
    if (r.result == PollResult::NotReady) {
      const Time reference = lane.haveReading ? lane.lastReading : lane.firstPoll;
      if (now-reference > lane.config.maxSampleGapUs)
        return fail(lane, PollResult::Fault);
      return false;
    }
    // An invalid range may hide a passing car; do not interpret it as clear
    // or silently recover to healthy mid-session.
    if (r.result != PollResult::Valid) return fail(lane, r.result);
    if (r.observedAt > now || (lane.haveReading && r.observedAt <= lane.lastReading) ||
        now-r.observedAt > lane.config.maxSampleGapUs ||
        (lane.haveReading && r.observedAt-lane.lastReading > lane.config.maxSampleGapUs) ||
        (!lane.haveReading && r.observedAt < lane.firstPoll))
      return fail(lane, PollResult::Fault);
    lane.haveReading = true;
    lane.lastReading = r.observedAt;
    lane.state.availability = DetectorAvailability::Available;
    lane.state.observedIdentity = lane.state.identity;
    if (r.mm >= lane.config.clearAtOrAboveMm) {
      if (lane.clearCount < lane.config.clearSamples) ++lane.clearCount;
      if (lane.clearCount == lane.config.clearSamples) {
        lane.armed = true;
        lane.state.health = DetectorHealth::Healthy;
      }
      return false;
    }
    lane.clearCount = 0;
    if (r.mm <= lane.config.occupiedAtOrBelowMm && lane.armed) {
      lane.armed = false;
      triggerTime = r.observedAt;
      return true;
    }
    // Between thresholds retain the occupied/armed state. No retrigger
    // until the required consecutive valid clear observations.
    return false;
  }

 private:
  struct Lane {
    LaneConfig config{};
    DetectorStatus state{};
    Time firstPoll = 0, lastPoll = 0, lastReading = 0;
    uint8_t clearCount = 0;
    bool configured = false, latched = false, havePoll = false,
         haveReading = false, armed = false;
  };
  static bool fail(Lane& lane, PollResult reason) {
    lane.latched = true;
    lane.armed = false;
    lane.clearCount = 0;
    lane.state.health = DetectorHealth::Fault;
    if (reason == PollResult::Missing)
      lane.state.availability = DetectorAvailability::Missing;
    return false;
  }
  RangePort& port_;
  Lane lanes_[2]{};
};
} // namespace pp::tof

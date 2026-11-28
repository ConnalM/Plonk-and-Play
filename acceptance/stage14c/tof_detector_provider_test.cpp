#include "pp/tof_detector_provider.h"
#include <cassert>
#include <iostream>

using namespace pp;
using namespace pp::tof;

class Port final : public RangePort {
 public:
  Reading next[2]{};
  Reading poll(uint8_t index, Time) override {
    Reading result = next[index];
    next[index] = {};
    return result;
  }
};

int main() {
  Port port;
  TwoLaneProvider provider(port);
  Time trigger = 0;
  const LaneConfig config{40, 60, 25000, 2};
  assert(provider.detectorCount() == 2);
  assert(!provider.status(0).healthy());
  assert(!provider.sample(0, 0, trigger));
  assert(!provider.configure(0, LaneConfig{}));
  assert(!provider.configure(2, config));
  assert(provider.configure(0, config) && provider.configure(1, config));
  auto reading = [&](uint8_t lane, uint16_t mm, Time at, Time now) {
    port.next[lane] = {PollResult::Valid, mm, at};
    return provider.sample(lane, now, trigger);
  };
  // Occupied at boot cannot invent a lap.
  assert(!reading(0, 25, 10000, 10000));
  assert(!provider.status(0).healthy());
  assert(!reading(0, 70, 20000, 20000));
  assert(!reading(0, 70, 30000, 30000));
  assert(provider.status(0).healthy());
  assert(provider.status(0).identity == portIdentity(1));
  assert(!reading(1, 70, 30000, 30000));
  assert(!reading(1, 70, 40000, 40000));
  // A single short valid occupied sample counts once, with observed time.
  assert(reading(0, 30, 40000, 41000) && trigger == 40000);
  assert(reading(1, 30, 50000, 51000) && trigger == 50000);
  assert(!reading(0, 30, 50000, 51000));
  assert(!reading(0, 70, 60000, 60000));
  assert(!reading(0, 50, 70000, 70000));
  assert(!reading(0, 30, 80000, 80000));
  assert(!reading(0, 70, 90000, 90000));
  assert(!reading(0, 70, 100000, 100000));
  assert(reading(0, 30, 110000, 110000));
  // No new result must never replay old data; timeout latches.
  assert(!provider.sample(0, 120000, trigger));
  assert(!provider.sample(0, 130000, trigger));
  assert(!provider.sample(0, 140000, trigger));
  assert(!provider.status(0).healthy());
  assert(!reading(0, 70, 150000, 150000));
  // Independent lane does not silently resume after missing device.
  assert(provider.configure(1, config));
  port.next[1] = {PollResult::Missing, 0, 0};
  assert(!provider.sample(1, 150000, trigger));
  assert(provider.status(1).availability == DetectorAvailability::Missing);
  assert(!reading(1, 70, 160000, 160000));
  // Explicit reconfiguration needs two new clear observations.
  assert(provider.configure(0, config));
  assert(!reading(0, 70, 200000, 200000));
  assert(!reading(0, 70, 210000, 210000));
  assert(provider.status(0).healthy());
  assert(!reading(0, 30, 210000, 220000)); // duplicate result
  assert(!provider.status(0).healthy());
  assert(provider.configure(0, config));
  assert(!reading(0, 70, 240000, 230000)); // future timestamp
  assert(!provider.status(0).healthy());
  assert(provider.configure(0, config));
  assert(!reading(0, 70, 250000, 250000));
  assert(!reading(0, 70, 260000, 260000));
  port.next[0] = {PollResult::Invalid, 70, 270000};
  assert(!provider.sample(0, 270000, trigger));
  assert(!provider.status(0).healthy());
  assert(!reading(0, 30, 280000, 280000));
  std::cout << "Two-lane ToF observation, rearm and fault contract PASS\n";
}

#define PP_TIMED_STAGE_ENGINEERING 1
#define PP_DRAG_ENGINEERING 1
#include "pp/s5_remote_card.h"
#include <cassert>
#include <cstring>

// No SDK or provisioning data required to check the disabled composition.
struct nvs_sec_cfg_t {};
#include "pp/s5_link_check.h"
struct StartupProbe {
  bool called = false;
  bool begin(nvs_sec_cfg_t&, bool approved) {
    assert(!approved);
    called = true;
    return false;
  }
};
int main() {
  StartupProbe probe;
  pp::s5::startUnavailable(probe);
  assert(probe.called && !pp::s5::port && !pp::s5::entropyReady());
  using namespace pp::taster_link;
  health::View v{};
  assert(!strcmp(remoteCard(v).status, "Pairing unavailable"));
  v.hasSnapshot = true;
  v.state = health::State::Fresh;
  auto& s = v.snapshot;
  s.session = {1,1};
  s.activeMode = s.proposalMode = wire::DisplayMode::Laps;
  s.lifecycle = wire::DisplayLifecycle::Racing;
  s.elapsedUs = 12345678;
  s.flags = wire::Simulated;
  auto card = remoteCard(v);
  assert(!strcmp(card.title, "Laps") && !strcmp(card.time, "Elapsed 12.345 s"));
  assert(!strcmp(card.detail, "Simulated"));
  s.activeMode = wire::DisplayMode::Timed;
  assert(!strcmp(remoteCard(v).title, "Endurance"));
  s.entryCount = 3;
  assert(!remoteCard(v).time[0]);
  s.entryCount = 0;
  for (auto mode : {wire::DisplayMode::Drag, wire::DisplayMode::TimedStage}) {
    s.activeMode = s.proposalMode = mode;
    s.launched = true;
    v.state = health::State::Fresh;
    assert(remoteCard(v).time[0]);
    v.state = health::State::Offline;
    card = remoteCard(v);
    assert(!card.time[0] && !card.detail[0] && !strcmp(card.status, "Link stale"));
  }
}

#define PP_TIMED_STAGE_ENGINEERING 1
#define PP_DRAG_ENGINEERING 1
#include "pp/s5_remote_card.h"
#include <cassert>
#include <cstring>

#include "pp/s5_link_check.h"
struct ProviderProbe {
  struct Config { bool populated = false; };
  bool available = true, wiped = false, readAttempted = false;
  bool read(unsigned, Config& cfg) {
    readAttempted = cfg.populated = true;
    return available;
  }
  void wipe(Config& cfg) { cfg = {}; wiped = true; }
};
struct StartupProbe {
  bool called = false, mounted = true;
  bool begin(ProviderProbe::Config& cfg, bool approved) {
    assert(approved && cfg.populated);
    called = true;
    return mounted;
  }
};
int main() {
  using namespace pp::s5;
  StartupProbe probe;
  ProviderProbe provider;
  assert(!startProtected(probe, provider, {}) && !entropyReady());
  BootFacts approved{1, 0, true, true, true, true, true};
  for (auto gate : {&BootFacts::protectedRoot, &BootFacts::exclusive,
                    &BootFacts::commissioned, &BootFacts::qualified, &BootFacts::idle}) {
    auto denied = approved;
    denied.*gate = false;
    assert(!startProtected(probe, provider, denied));
  }
  assert(!provider.readAttempted && !probe.called);
  provider.available = false;
  assert(!startProtected(probe, provider, approved));
  assert(provider.wiped && !probe.called);
  for (bool mounted : {false, true}) {
    probe = {};
    provider = {};
    probe.mounted = mounted;
    assert(startProtected(probe, provider, approved) == mounted);
    assert(provider.wiped && probe.called);
  }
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

#include "pp/taster_graphical_presentation.h"
#include <cassert>
#include <cstring>

namespace p = pp::taster_link::presentation;
namespace w = pp::taster_link::wire;
using pp::taster_link::health::View;

static View fresh(w::DisplayMode mode, w::DisplayLifecycle lifecycle) {
  View v{};
  v.hasSnapshot = true;
  v.state = pp::taster_link::health::State::Fresh;
  auto& s = v.snapshot;
  s.session = {1, 2};
  s.activeMode = mode;
  s.proposalMode = mode;
  s.lifecycle = lifecycle;
  s.proposalLaps = 10;
  s.activeLaps = 10;
  s.proposalMinutes = 5;
  s.activeMinutes = 5;
  s.proposedLanes = 2;
  s.entryCount = lifecycle == w::DisplayLifecycle::Ready ? 0 : 2;
  s.elapsedUs = 125000000;
  s.remainingUs = 180000000;
  s.coreTimeUs = 1000000;
  for (uint8_t i=0; i<s.entryCount; ++i) {
    auto& lane=s.lanes[i];
    lane.lane=static_cast<uint8_t>(i+1);
    lane.flags=w::HasLap;
    lane.laps=i+3;
    lane.position=i+1;
    lane.lastLapUs=61230000+i*1000000;
    lane.bestLapUs=59870000+i*1000000;
    lane.finishUs=125000000+i*1000000;
  }
  return v;
}

int main() {
  View empty{};
  auto frame=p::makeFrame(empty);
  assert(frame.scene==p::Scene::Unavailable && !std::strcmp(frame.status,"CORE UNAVAILABLE"));
  empty.state=pp::taster_link::health::State::Synchronising;
  frame=p::makeFrame(empty);
  assert(frame.scene==p::Scene::Synchronising && !std::strcmp(frame.status,"SYNCHRONISING"));

  auto v=fresh(w::DisplayMode::Laps,w::DisplayLifecycle::Ready);
  frame=p::makeFrame(v);
  assert(frame.scene==p::Scene::Ready && frame.laneCount==2);
  assert(!std::strcmp(frame.lanes[0].progress,"0 / 10"));
  assert(!std::strcmp(frame.heading,"LAP RACE"));

  v=fresh(w::DisplayMode::Laps,w::DisplayLifecycle::Starting);
  v.snapshot.phase=w::Phase::Countdown;
  v.snapshot.redCount=5; v.snapshot.redLit=3;
  frame=p::makeFrame(v);
  assert(frame.scene==p::Scene::Starting && frame.showLights && frame.redLit==3);
  assert(!std::strcmp(frame.status,"STARTING"));

  v=fresh(w::DisplayMode::Laps,w::DisplayLifecycle::Racing);
  v.snapshot.phase=w::Phase::Go;
  v.snapshot.goUs=2000000; v.snapshot.phaseUntilUs=3000000;
  v.coreNow={1900000,2100000};
  frame=p::makeFrame(v);
  assert(!frame.green && !std::strcmp(frame.status,"SYNCING GO"));
  v.coreNow={2100000,2200000};
  frame=p::makeFrame(v);
  assert(frame.green && !std::strcmp(frame.status,"GO!"));
  v.coreNow={3100000,3200000};
  frame=p::makeFrame(v);
  assert(!frame.green);

  v=fresh(w::DisplayMode::Laps,w::DisplayLifecycle::Paused);
  frame=p::makeFrame(v,499);
  assert(frame.paused && frame.pausePhase==0);
  frame=p::makeFrame(v,500);
  assert(frame.paused && frame.pausePhase==1);

  v=fresh(w::DisplayMode::Timed,w::DisplayLifecycle::Ready);
  frame=p::makeFrame(v);
  assert(!std::strcmp(frame.heading,"ENDURANCE"));
  assert(!std::strcmp(frame.clockLabel,"TARGET TIME") && !std::strcmp(frame.clock,"05:00"));
  v=fresh(w::DisplayMode::Timed,w::DisplayLifecycle::Racing);
  v.snapshot.flags |= w::DurationExpired;
  v.snapshot.overtimeUs=61000000;
  frame=p::makeFrame(v);
  assert(!std::strcmp(frame.clockLabel,"OVERTIME") && !std::strcmp(frame.clock,"01:01"));

  v=fresh(w::DisplayMode::Practice,w::DisplayLifecycle::Racing);
  frame=p::makeFrame(v);
  assert(!std::strcmp(frame.heading,"OPEN PRACTICE"));
  assert(!frame.lanes[0].position[0] && !frame.lanes[1].position[0]);

  v=fresh(w::DisplayMode::Laps,w::DisplayLifecycle::Finished);
  v.snapshot.flags |= w::Simulated | w::ResultSealed | w::ResultValid;
  frame=p::makeFrame(v);
  assert(frame.scene==p::Scene::Finished && frame.simulated);
  assert(!std::strcmp(frame.lanes[0].position,"P1"));
  assert(frame.lanes[0].finish[0]); // Render encoded finish time; do not infer a winner.

  v.state=pp::taster_link::health::State::Stale;
  frame=p::makeFrame(v);
  assert(frame.scene==p::Scene::Stale && !frame.showLights && !frame.clock[0]);
  assert(!std::strcmp(frame.status,"LINK STALE"));
}

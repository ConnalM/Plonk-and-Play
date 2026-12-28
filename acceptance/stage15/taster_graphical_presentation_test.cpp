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
    lane.classified=lane.laps;
    lane.position=i+1;
    lane.lastLapUs=61230000+i*1000000;
    lane.bestLapUs=59870000+i*1000000;
    lane.finishUs=125000000+i*1000000;
  }
  return v;
}

int main() {
  auto config=p::factoryV21Config();
  assert(p::validAuxiliaryConfig(config));
  assert(!std::strcmp(config.name,"Factory default"));
  assert(config.screens[0].fields==(p::ClockField|p::LaneField|p::RacerField|p::LapsField));
  assert(p::presetFields(p::Preset::ClockOnly)==p::ClockField);
  assert(p::presetFields(p::Preset::LapCounts)==(p::LaneField|p::LapsField));
  assert(p::presetFields(p::Preset::Standings)==
         (p::LaneField|p::RacerField|p::LapsField|p::PositionField));
  assert(p::presetFields(p::Preset::All)==(p::ClockField|p::LaneField|p::RacerField|
         p::LapsField|p::GapAheadField|p::PositionField|p::LastLapField|p::BestLapField));
  config.screens[0].dwellSeconds=61;
  assert(!p::validAuxiliaryConfig(config));
  config=p::factoryV21Config();
  config.cycle=true;
  config.screenCount=2;
  config.screens[1]=p::ScreenSpec{p::PositionField|p::LapsField,8,60};
  assert(p::validAuxiliaryConfig(config));

  auto sequenceView=fresh(w::DisplayMode::Timed,w::DisplayLifecycle::Racing);
  sequenceView.snapshot.auxiliaryCycle=true;
  sequenceView.snapshot.auxiliaryScreenCount=2;
  sequenceView.snapshot.auxiliaryFields[0]=p::ClockField;
  sequenceView.snapshot.auxiliaryFields[1]=p::LaneField|p::LapsField;
  sequenceView.snapshot.auxiliaryLanesPerPage[0]=2;
  sequenceView.snapshot.auxiliaryLanesPerPage[1]=1;
  sequenceView.snapshot.auxiliaryDwellSeconds[0]=5;
  sequenceView.snapshot.auxiliaryDwellSeconds[1]=4;
  p::SequenceCursor cursor;
  auto selected=cursor.update(sequenceView,0);
  assert(selected.screenIndex==0 && selected.screen.fields==p::ClockField);
  selected=cursor.update(sequenceView,4999);
  assert(selected.screenIndex==0);
  selected=cursor.update(sequenceView,5000);
  assert(selected.screenIndex==1 && selected.screen.fields==(p::LaneField|p::LapsField));
  selected=cursor.update(sequenceView,9000);
  assert(selected.screenIndex==1 && selected.pageIndex==1);
  selected=cursor.update(sequenceView,13000);
  assert(selected.screenIndex==0 && selected.pageIndex==0);
  sequenceView.snapshot.lifecycle=w::DisplayLifecycle::Paused;
  selected=cursor.update(sequenceView,20000);
  assert(selected.screenIndex==0);
  sequenceView.snapshot.lifecycle=w::DisplayLifecycle::Racing;
  selected=cursor.update(sequenceView,20001);
  assert(selected.screenIndex==0);
  selected=cursor.update(sequenceView,25001);
  assert(selected.screenIndex==1); // Pause/restart event time does not consume dwell.
  const auto configRevision=sequenceView.snapshot.auxiliaryConfigRevision;
  sequenceView.snapshot.activeMode=w::DisplayMode::Practice;
  selected=cursor.update(sequenceView,26000);
  assert(selected.screenIndex==0 && sequenceView.snapshot.auxiliaryConfigRevision==configRevision);
  selected=cursor.update(sequenceView,30999);
  assert(selected.screenIndex==0); // Mode-associated config change restarts its dwell clock.
  const auto clockFrame=p::makeConfiguredFrame(sequenceView,0,{p::ScreenSpec{p::ClockField,2,5},0,0});
  assert(clockFrame.fields==p::ClockField && clockFrame.laneCount==0);

  auto readyLaps=fresh(w::DisplayMode::Laps,w::DisplayLifecycle::Ready);
  readyLaps.snapshot.lanes[0].lane=1;
  std::strcpy(readyLaps.snapshot.lanes[0].racerName.data(),"MUG A");
  readyLaps.snapshot.lanes[1].lane=2;
  std::strcpy(readyLaps.snapshot.lanes[1].racerName.data(),"MUG B");
  auto readyLapClock=p::makeConfiguredFrame(readyLaps,0,{p::ScreenSpec{p::ClockField,2,5},0,0});
  assert(readyLapClock.laneCount==0 && !std::strcmp(readyLapClock.clockLabel,"ELAPSED"));
  assert(!std::strcmp(readyLapClock.clock,"00:00"));
  auto readyRoster=p::makeFrame(readyLaps);
  assert(!std::strcmp(readyRoster.lanes[0].racer,"MUG A") &&
         !std::strcmp(readyRoster.lanes[1].racer,"MUG B"));
  auto oneReady=fresh(w::DisplayMode::Laps,w::DisplayLifecycle::Ready);
  oneReady.snapshot.proposedLanes=1;
  oneReady.snapshot.lanes[1].lane=2;
  std::strcpy(oneReady.snapshot.lanes[1].racerName.data(),"MUG C");
  const auto oneReadyFrame=p::makeFrame(oneReady);
  assert(oneReadyFrame.laneCount==1 && !std::strcmp(oneReadyFrame.lanes[0].label,"LANE 2") &&
         !std::strcmp(oneReadyFrame.lanes[0].racer,"MUG C"));
  auto partlyNamed=fresh(w::DisplayMode::Laps,w::DisplayLifecycle::Ready);
  partlyNamed.snapshot.lanes[1].lane=2;
  std::strcpy(partlyNamed.snapshot.lanes[1].racerName.data(),"Alice");
  const auto partlyNamedFrame=p::makeFrame(partlyNamed);
  assert(partlyNamedFrame.laneCount==2);
  assert(!std::strcmp(partlyNamedFrame.lanes[0].label,"LANE 1") &&
         !std::strcmp(partlyNamedFrame.lanes[0].racer,"--"));
  assert(!std::strcmp(partlyNamedFrame.lanes[1].label,"LANE 2") &&
         !std::strcmp(partlyNamedFrame.lanes[1].racer,"Alice"));
  auto readyPractice=fresh(w::DisplayMode::Practice,w::DisplayLifecycle::Ready);
  auto readyPracticeClock=p::makeConfiguredFrame(readyPractice,0,{p::ScreenSpec{p::ClockField,2,5},0,0});
  assert(!std::strcmp(readyPracticeClock.clock,"00:00"));
  auto readyEndurance=fresh(w::DisplayMode::Timed,w::DisplayLifecycle::Ready);
  auto readyEnduranceClock=p::makeConfiguredFrame(readyEndurance,0,{p::ScreenSpec{p::ClockField,2,5},0,0});
  assert(!std::strcmp(readyEnduranceClock.clockLabel,"TARGET TIME"));
  assert(!std::strcmp(readyEnduranceClock.clock,"05:00"));
  auto activePractice=fresh(w::DisplayMode::Practice,w::DisplayLifecycle::Racing);
  auto activePracticeClock=p::makeConfiguredFrame(activePractice,0,{p::ScreenSpec{p::ClockField,2,5},0,0});
  assert(!std::strcmp(activePracticeClock.clock,"02:05"));

  View empty{};
  auto frame=p::makeFrame(empty);
  assert(frame.scene==p::Scene::Unavailable && !std::strcmp(frame.status,"CORE UNAVAILABLE"));
  empty.state=pp::taster_link::health::State::Synchronising;
  frame=p::makeFrame(empty);
  assert(frame.scene==p::Scene::Synchronising && !std::strcmp(frame.status,"SYNCHRONISING"));

  auto v=fresh(w::DisplayMode::Laps,w::DisplayLifecycle::Ready);
  frame=p::makeFrame(v);
  assert(frame.scene==p::Scene::Ready && frame.laneCount==2);
  assert(frame.fields==(p::ClockField|p::LaneField|p::RacerField|p::LapsField));
  assert(!std::strcmp(frame.lanes[0].progress,"0 / 10"));
  assert(!std::strcmp(frame.heading,"LAP RACE"));
  assert(!std::strcmp(frame.lanes[0].racer,"--"));

  auto namedRace=fresh(w::DisplayMode::Laps,w::DisplayLifecycle::Racing);
  std::strcpy(namedRace.snapshot.lanes[0].racerName.data(),"Archie");
  namedRace.snapshot.lanes[1].gap=w::Gap::Time;
  namedRace.snapshot.lanes[1].gapUs=1250000;
  frame=p::makeFrame(namedRace);
  assert(!std::strcmp(frame.lanes[0].racer,"Archie"));
  assert(!std::strcmp(frame.lanes[1].gapAhead,"00:01.25"));
  namedRace.snapshot.lanes[1].gap=w::Gap::Laps;
  namedRace.snapshot.lanes[1].lapsBehind=1;
  frame=p::makeFrame(namedRace);
  assert(!std::strcmp(frame.lanes[1].gapAhead,"1 LAP"));

  p::ScreenSpec clockOnly{};
  clockOnly.fields=p::ClockField;
  frame=p::makeFrame(v,0,clockOnly);
  assert(frame.laneCount==0 && frame.pageCount==1 && frame.fields==p::ClockField);
  p::ScreenSpec oneLane{};
  oneLane.lanesPerPage=1;
  v=fresh(w::DisplayMode::Laps,w::DisplayLifecycle::Racing);
  frame=p::makeFrame(v,0,oneLane,1);
  assert(frame.pageCount==2 && frame.pageIndex==1 && frame.firstLane==1);
  assert(frame.laneCount==1 && !std::strcmp(frame.lanes[0].label,"LANE 2"));

  v=fresh(w::DisplayMode::Laps,w::DisplayLifecycle::Starting);
  v.snapshot.phase=w::Phase::Countdown;
  v.snapshot.redCount=5; v.snapshot.redLit=3;
  frame=p::makeFrame(v);
  assert(frame.scene==p::Scene::Starting && frame.fullScreenStart && frame.laneCount==0);
  assert(frame.showLights && frame.redLit==3);
  assert(!std::strcmp(frame.status,"STARTING"));

  v=fresh(w::DisplayMode::Laps,w::DisplayLifecycle::Racing);
  frame=p::makeFrame(v);
  assert(!frame.showLights && !frame.fullScreenStart); // No dormant lamp band in racing.
  v.snapshot.phase=w::Phase::Go;
  v.snapshot.goUs=2000000; v.snapshot.phaseUntilUs=3000000;
  v.coreNow={1900000,2100000};
  frame=p::makeFrame(v);
  assert(!frame.green && !std::strcmp(frame.status,"SYNCING GO"));
  v.coreNow={2100000,2200000};
  frame=p::makeFrame(v);
  assert(!frame.green && !std::strcmp(frame.status,"GO!")); // Lights Out.
  v.snapshot.startSignal=1;
  v.snapshot.flags|=w::Green;
  frame=p::makeFrame(v);
  assert(frame.green && !std::strcmp(frame.status,"GO!"));
  v.coreNow={3100000,3200000};
  frame=p::makeFrame(v);
  assert(!frame.green);

  v=fresh(w::DisplayMode::Laps,w::DisplayLifecycle::Restarting);
  v.snapshot.phase=w::Phase::ResumeCountdown;
  v.snapshot.restart=w::Restart::Honour;
  frame=p::makeFrame(v);
  assert(frame.overlay==2 && !frame.fullScreenStart && frame.laneCount==2);
  v.snapshot.lifecycle=w::DisplayLifecycle::Racing;
  v.snapshot.phase=w::Phase::Go;
  v.snapshot.goUs=2000000; v.snapshot.phaseUntilUs=3000000;
  v.snapshot.startSignal=1; v.snapshot.flags|=w::Green;
  v.coreNow={2100000,2200000};
  frame=p::makeFrame(v);
  assert(frame.overlay==3 && frame.green);

  v=fresh(w::DisplayMode::Laps,w::DisplayLifecycle::Paused);
  auto paused0=p::makeFrame(v,499);
  frame=paused0;
  assert(frame.paused && frame.overlay==1 && frame.pausePhase==0);
  frame=p::makeFrame(v,500);
  assert(frame.paused && frame.overlay==1 && frame.pausePhase==1);
  assert(!p::requiresFullRedraw(paused0,frame)); // Blink updates only the overlay.
  auto resumed=fresh(w::DisplayMode::Laps,w::DisplayLifecycle::Racing);
  assert(p::requiresFullRedraw(paused0,p::makeFrame(resumed)));

  v=fresh(w::DisplayMode::Timed,w::DisplayLifecycle::Ready);
  frame=p::makeFrame(v);
  assert(!std::strcmp(frame.heading,"ENDURANCE"));
  assert(!std::strcmp(frame.clockLabel,"TARGET TIME") && !std::strcmp(frame.clock,"05:00"));
  v=fresh(w::DisplayMode::Timed,w::DisplayLifecycle::Racing);
  v.snapshot.flags |= w::DurationExpired;
  v.snapshot.overtimeUs=61000000;
  frame=p::makeFrame(v);
  assert(!std::strcmp(frame.clockLabel,"OVERTIME") && !std::strcmp(frame.clock,"+1"));

  v=fresh(w::DisplayMode::Practice,w::DisplayLifecycle::Racing);
  frame=p::makeFrame(v);
  assert(!std::strcmp(frame.heading,"OPEN PRACTICE"));
  assert(!frame.lanes[0].position[0] && !frame.lanes[1].position[0]);
  v.snapshot.lifecycle=w::DisplayLifecycle::Finished;
  frame=p::makeFrame(v);
  assert(!std::strcmp(frame.heading,"PRACTICE SUMMARY"));
  assert((frame.fields&p::PositionField)==0 && (frame.fields&p::FinishTimeField)==0);

  v=fresh(w::DisplayMode::Laps,w::DisplayLifecycle::Finished);
  v.snapshot.flags |= w::Simulated | w::ResultSealed | w::ResultValid;
  frame=p::makeFrame(v);
  assert(frame.scene==p::Scene::Finished && frame.simulated);
  assert(!std::strcmp(frame.heading,"WINNER: LANE 1"));
  assert(!std::strcmp(frame.lanes[0].position,"P1"));
  assert((frame.fields&p::LastLapField)==0 && (frame.fields&p::BestLapField)!=0);
  assert((frame.fields&p::PositionField)!=0 && (frame.fields&p::FinishTimeField)!=0);
  assert(frame.lanes[0].winner && !frame.lanes[1].winner);
  assert(!std::strcmp(frame.lanes[0].progress,"3 LAPS"));
  assert(frame.lanes[0].finish[0]);
  assert(!frame.clock[0] && !(frame.fields&p::ClockField));
  auto clockFinished=p::makeFrame(v,0,{p::ClockField,2,5});
  assert((clockFinished.fields&p::RacerField) && (clockFinished.fields&p::PositionField));
  assert(clockFinished.lanes[0].racer[0] && !clockFinished.clock[0]);
  v.snapshot.flags|=w::DeadHeat;
  v.snapshot.lanes[1].position=1;
  frame=p::makeFrame(v);
  assert(!std::strcmp(frame.heading,"RACE COMPLETE - TIE"));
  assert(!frame.lanes[0].winner && !frame.lanes[1].winner);
  v=fresh(w::DisplayMode::Practice,w::DisplayLifecycle::Finished);
  v.snapshot.flags |= w::ResultSealed | w::ResultValid;
  frame=p::makeFrame(v,0,p::ScreenSpec{p::ClockField|p::LaneField|p::RacerField|p::LapsField|
                                       p::GapAheadField|p::PositionField|p::LastLapField|p::BestLapField,2,5});
  assert((frame.fields&p::GapAheadField)==0);
  assert((frame.fields&p::LastLapField)!=0 && (frame.fields&p::BestLapField)!=0);
  assert((frame.fields&p::PositionField)==0 && (frame.fields&p::FinishTimeField)==0);
  v=fresh(w::DisplayMode::Practice,w::DisplayLifecycle::Racing);
  frame=p::makeFrame(v,0,p::ScreenSpec{p::ClockField|p::LaneField|p::RacerField|p::LapsField|
                                       p::GapAheadField|p::PositionField,2,5});
  assert((frame.fields&(p::GapAheadField|p::PositionField))==0);

  v.state=pp::taster_link::health::State::Stale;
  frame=p::makeFrame(v);
  assert(frame.scene==p::Scene::Stale && !frame.showLights && !frame.clock[0]);
  assert(!std::strcmp(frame.status,"LINK STALE"));
}

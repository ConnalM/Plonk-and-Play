#define PP_TIMED_STAGE_ENGINEERING 1
#define PP_DRAG_ENGINEERING 1
#include "engineering_rig.h"

int main() {
  Rig r;
  auto& control=r.c.control;
  r.setup.mode=SessionMode::LapRace;
  r.setup.lapTarget=5;
  r.setup.activeLanes=2;
  r.setup.secondMugId=2;
  r.setup.simulatedSession=false;
  control.setProposedRaceSetup(r.setup);
  auto mapping=*control.proposedRaceSetup();
  const auto racer=mapping.entries[0].mugId;
  assert(racer);
  assert(RaceControlModule::browserRunMapping(mapping,SessionMode::Drag));
  mapping.entries[1].startFinish.input={};
  assert(!RaceControlModule::browserRunMapping(mapping,SessionMode::Drag));
  assert(RaceControlModule::browserRunMapping(mapping,SessionMode::TimedStage));
  mapping.entries[0].mugId=0;
  assert(!RaceControlModule::browserRunMapping(mapping,SessionMode::TimedStage));
  auto select=[&](SessionMode mode,uint32_t laps) {
    Message m{};
    m.type=Type::SetupRequest;
    m.correlation=13;
    m.controlOwner=7;
    m.clientContext=ClientContext::RaceDirectorSmug;
    m.sessionMode=mode;
    m.setupLapTarget=laps;
    m.proposalRevision=control.proposalRevision();
    assert(r.bus.publish(r.e.presentation,m)==Delivery::Delivered);
    r.step(clockUs+1);
  };
  Time release=0;
  auto pulse=[&](int lane,Time at) {
    assert(acceptSimulatedPassage(control,r.input,lane,at,release));
    r.step(at);
    r.step(at+20000);
    Time other=0;
    releaseSimulatedPassages(r.input,release,lane==1?release:other,lane==2?release:other);
    r.step(at+150000);
    r.step(at+170000);
  };
  select(SessionMode::TimedStage,2);
  assert(control.proposedRaceSetup()->mode==SessionMode::LapRace);
  assert(control.armSimulatedSession());
  select(SessionMode::TimedStage,2);
  assert(control.proposedRaceSetup()->mode==SessionMode::TimedStage);
  control.setRequiredCapabilityAvailable(true);
  r.request(second,Type::StartRequest);
  const auto go=control.scheduledGo();
  assert(go);
  assert(!r.c.noticeboard.currentAt(go).raceElapsed);
  pulse(1,go+second);
  assert(r.c.noticeboard.currentAt(go+2020000).raceElapsed==second);
  pulse(1,go+4*second);
  const Time expiry=go+7*second+20000; // simulated passage admitted after debounce
  assert(r.c.noticeboard.currentAt(expiry-1).splitHeld);
  assert(r.c.noticeboard.presentationAt(expiry-1).splitHeld);
  assert(!r.c.noticeboard.currentAt(expiry).splitHeld);
  assert(!r.c.noticeboard.presentationAt(expiry).splitHeld);
  pulse(1,go+8*second);
  auto state=r.c.noticeboard.current();
  assert(state.entryCount && state.entries[0].lane==1 && state.entries[0].mugId==racer);
  assert(!state.splitHeld && state.resultSealed && state.adjustedUs==7*second && state.splits==2);
  assert(state.splitUs[0]==3*second && state.splitUs[1]==4*second);
  r.request(clockUs,Type::SessionOperationRequest,SessionOperation::EndRace);
  assert(control.armSimulatedSession());
  select(SessionMode::Drag,0);
  assert(control.proposedRaceSetup()->mode==SessionMode::Drag);
  control.setRequiredCapabilityAvailable(true);
  assert(control.readiness()!=StartReadiness::Ready);
  assert(!acceptSimulatedPassage(control,r.input,2,clockUs,release));
  pulse(1,clockUs+second);
  assert(control.readiness()==StartReadiness::Ready);
  r.request(clockUs+second,Type::StartRequest);
  auto dragGo=control.scheduledGo();
  pulse(1,dragGo-100000);
  pulse(2,dragGo+6610000);
  state=r.c.noticeboard.current();
  assert(state.entryCount && state.entries[0].lane==1 && state.entries[0].mugId==racer);
  assert(!state.splits && !state.splitUs[0]);
  assert(state.red && state.reactionUs==-80000 && state.resultSealed && state.raceElapsed==6710000);
  r.request(clockUs,Type::SessionOperationRequest,SessionOperation::EndRace);
  select(SessionMode::LapRace,5);
  assert(control.proposedRaceSetup()->activeLanes==2 && !control.simulatedSessionArmed());
  puts("Director setup, passage admission and projections PASS");
}

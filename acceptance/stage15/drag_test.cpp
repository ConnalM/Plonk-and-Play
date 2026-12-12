#define PP_DRAG_ENGINEERING 1
#include "pp/core_runtime_contract.h"
#include "pp/core_runtime_wiring.h"
#include "pp/controller_cycle.h"
#include <cassert>
#include <cstdio>

using namespace pp;
using namespace pp::core_runtime;
static Time clockUs;
uint64_t pp::systemTime() { return clockUs; }
constexpr Time second=1000000;

struct Rig : StartAuthority, TrackConfigurationPersistence {
  bool authorizesStart(uint64_t owner) const override { return owner==7; }
  bool hasController() const override { return true; }
  bool save(const TrackConfiguration&) override { assert(false); return false; }
  Bus bus;
  RuntimeEndpoints e{bus.attach(Role::Lifecycle),bus.attach(Role::Memory),bus.attach(Role::Input),
                     bus.attach(Role::RaceControl),bus.attach(Role::RaceEngine),bus.attach(Role::Presentation)};
  SimulatedDetectorProvider detectors;
  UnavailableHistoryStore history;
  UnavailableTrackRecordStore records;
  Controller c{bus,e.raceControl,e.raceEngine,history,records,detectors,*this,nullptr,nullptr,nullptr};
  InputModule input{bus,e.input,detectors};
  ProposedRaceSetup setup{};
  Rig() {
    clockUs=0;
    assert(subscribeRuntime(bus,e));
    c.control.setControllerStartAuthority(e.presentation,*this);
    setup.mode=SessionMode::Drag;
    setup.startFinish={InputModule::simulatedDetectorIdentity(),1,InputRole::StartFinish};
    setup.selectedMugId=1;
    setup.secondStartFinish.input=InputModule::simulatedDetectorIdentity(1);
    setup.startTiming=0;
    setup.simulatedSession=true;
  }
  void step(Time t) {
    assert(t>=clockUs);
    clockUs=t;
    advanceController(c.control,input,c.engine);
    Message m;
    while(bus.receive(e.presentation,m)) {}
  }
  void request(Time t,Type type,SessionOperation op=SessionOperation::Pause,int confirm=1) {
    Message m{};
    m.type=type; m.operation=op; m.probe=confirm;
    m.clientContext=ClientContext::RaceDirectorSmug;
    m.controlOwner=7; m.sessionMode=SessionMode::None;
    m.correlation=42;
    assert(bus.publish(e.presentation,m)==Delivery::Delivered);
    step(t);
  }
  void start(Time t=5*second) {
    c.control.setProposedRaceSetup(setup);
    c.control.setRequiredCapabilityAvailable(true);
    request(t,Type::StartRequest);
  }
  void cross(Time t,int channel=0,Time lag=0) {
    input.setSimulatedSource(channel,true);
    step(t-SimulatedDetector::DetectionStableUs);
    step(t+lag);
    input.setSimulatedSource(channel,false);
  }
  void clear() {
    step(clockUs);
    step(clockUs+SimulatedDetector::ClearStableUs);
  }
};

using Stage=DetectorProvider::Staging;
static void stage(Rig& r) {
  assert(r.detectors.staging()==Stage::Approach);
  r.start(second);
  assert(!r.c.session.current());
  r.cross(2*second);
  assert(r.detectors.staging()==Stage::RollBack);
  r.start(2*second);
  assert(!r.c.session.current());
  r.clear();
  assert(r.detectors.staging()==Stage::Ready);
  r.input.setSimulatedSource(true);
  r.step(2500000);
  assert(r.detectors.staging()==Stage::Ready && !r.detectors.stagedClear());
  r.input.setSimulatedSource(false);
  r.step(2505000);
  r.start(2510000);
  assert(!r.c.session.current());
  r.step(2525000);
  assert(r.detectors.stagedClear());
  r.cross(3*second);
  assert(r.detectors.staging()==Stage::RollBack);
  r.clear();
  assert(r.detectors.staging()==Stage::Ready);
}

static void race(DragTree tree, int reaction, Time et) {
  Rig r;
  r.setup.dragTree=tree;
  const Time interval=r.setup.redIntervalUs=500000; // test clock only
  stage(r);
  r.start();
  const auto& run=r.c.engine.dragRun();
  const Time start=5*second;
  const Time go=start+(tree==DragTree::Pro ? 1 : 3)*interval;
  assert(run.go==go && !run.red);
  if (tree==DragTree::Sportsman) {
    assert(run.light(start)==DragLight::Amber1);
    assert(run.light(start+interval)==DragLight::Amber2);
    assert(run.light(go-1)==DragLight::Amber3);
  } else assert(run.light(start)==DragLight::AllAmber);
  r.cross(start+100000,1);
  r.clear();
  assert(!run.finish);
  const Time launch=go+reaction;
  r.cross(launch,0,120000); // delayed detection, including across GO
  r.clear();
  assert(run.reactionUs==reaction && run.red==(reaction<0));
  assert(run.light(clockUs)==(reaction<0 ? DragLight::Red : DragLight::Green));
  r.cross(launch+second);
  r.clear();
  assert(run.launch==launch && !run.finish);
  r.cross(launch+et,1,30000);
  assert(!run.sealed);
  r.clear();
  assert(run.sealed && run.elapsedUs==et && run.red==(reaction<0));
  assert(r.c.control.state()==SessionLifecycle::Finished);
  assert(!r.c.engine.recordsEligible() && !r.c.engine.historyEligible());
  assert(!r.history.count() && !r.records.trackRecord());
  r.request(clockUs,Type::SessionOperationRequest,SessionOperation::EndRace);
  assert(!r.c.session.current() && !run.sealed && r.detectors.staging()==Stage::Approach);
}

int main() {
  race(DragTree::Sportsman,230000,6840000);
  race(DragTree::Pro,-80000,6710000);
  race(DragTree::Sportsman,0,6000000);
  Rig r;
  stage(r);
  r.detectors.setFault(1,true);
  r.start();
  assert(!r.c.session.current());
  r.setup.simulatedSession=false;
  assert(!valid(r.setup));
  Rig abort;
  stage(abort);
  abort.start();
  abort.request(clockUs,Type::SessionOperationRequest,SessionOperation::EndRace);
  assert(!abort.c.session.current() && !abort.c.engine.dragRun().go);
  assert(abort.detectors.staging()==Stage::Approach);
  puts("Drag controller PASS");
}

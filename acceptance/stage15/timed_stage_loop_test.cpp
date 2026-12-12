#define PP_TIMED_STAGE_ENGINEERING 1
#include "pp/timed_stage_event.h"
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
    setup.mode=SessionMode::TimedStage;
    setup.startFinish={InputModule::simulatedDetectorIdentity(),1,InputRole::StartFinish};
    setup.selectedMugId=1;
    setup.lapTarget=1;
    setup.startTiming=0;
    setup.falseStartCapability=true;
    setup.falseStartPolicy=1;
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
  const auto& attempt() const { return c.engine.stageAttempt(); }
};

static void eventTest() {
  using Event=TimedStageEvent;
  Event::Plan p{};
  p.mugs=3; p.stages=2;
  p.roster[0]=1; p.roster[1]=2; p.roster[2]=3;
  p.cards[0]={2,true,true,Event::Dnf::Fixed,90*second,0};
  assert(!Event(p).valid());
  p.cards[1]={1,false,false,Event::Dnf::Fixed,90*second,0};
  Event event(p);
  Event::Place rows[Event::MaxMugs]{};
  Rig r;
  auto run=[&](Event& ev,unsigned mug, unsigned stage,unsigned attempt,unsigned duration,bool retry=false) {
    const auto slot=ev.next();
    assert(slot.mug==mug && slot.stage==stage && slot.attempt==attempt);
    r.setup.selectedMugId=mug;
    r.setup.stageSlot={stage,attempt,duration ? StageSanction::Warning : StageSanction::Dnf,0};
    r.start(clockUs+second);
    const Time go=r.c.control.scheduledGo();
    r.cross(duration ? go : go-second);
    r.clear();
    if (duration) {
      r.cross(go+duration*second);
      r.clear();
      assert(!ev.accept(r.c.engine,true));
    }
    assert(ev.accept(r.c.engine,retry));
    assert(!ev.accept(r.c.engine));
    r.request(clockUs,Type::SessionOperationRequest,SessionOperation::EndRace);
    assert(!r.c.session.current());
  };
  run(event,1,1,1,0,true);
  run(event,1,1,1,7);
  run(event,2,1,1,0);
  run(event,3,1,1,12);
  run(event,1,1,2,9);
  run(event,2,1,2,7);
  run(event,3,1,2,8);
  assert(event.classify(rows,1)==Event::Status::Classified);
  assert(rows[0].total==7*second && rows[1].rank==1 && rows[2].rank==3);
  run(event,1,2,1,5);
  assert(event.classify(rows)==Event::Status::Pending);
  run(event,2,2,1,5);
  run(event,3,2,1,6);
  assert(event.complete() && event.classify(rows)==Event::Status::Classified);
  assert(rows[0].total==12*second && rows[0].rank==1 && rows[1].rank==1 && !rows[1].gap);
  assert(rows[2].rank==3 && rows[2].gap==2*second);

  p.order=Event::Order::MugFirst;
  p.mugs=2;
  p.cards[0]={2,true,false,Event::Dnf::SlowestPlus,90*second,5*second};
  p.cards[1]={2,false,false,Event::Dnf::SlowestPlus,90*second,5*second};
  Event all(p);
  for (unsigned i : {1,2}) {
    run(all,i,1,1,0);
    run(all,i,1,2,0);
    run(all,i,2,1,7);
    run(all,i,2,2,i==1 ? 0 : 8);
  }
  assert(all.classify(rows)==Event::Status::Classified);
  assert(rows[0].total==110*second && rows[1].total==105*second);
  p.order=Event::Order::Racer;
  p.cards[0].fallback=Event::Dnf::Exclude;
  Event exclude(p);
  for (unsigned s : {1,2})
    for (unsigned i : {1,2})
      for (unsigned a : {1,2}) run(exclude,i,s,a,s==1 && i==1 ? 0 : 7);
  assert(exclude.classify(rows)==Event::Status::Classified);
  assert(rows[0].excluded && !rows[0].rank && rows[1].rank==1);

  p.stages=1;
  for (bool best : {true,false}) {
    p.cards[0]={2,best,false,Event::Dnf::SlowestPlus,90*second,10*second};
    Event scoring(p);
    run(scoring,1,1,1,30);
    run(scoring,1,1,2,50);
    run(scoring,2,1,1,0);
    run(scoring,2,1,2,0);
    assert(scoring.classify(rows)==Event::Status::Classified);
    assert(rows[0].total==(best ? 30 : 80)*second);
    assert(rows[1].total==(best ? 40 : 120)*second);
  }
  // Owner example: 30 s raw + 5 s sanctions + 10 s DNF penalty.
  p.stages=1;
  p.cards[0]={1,false,false,Event::Dnf::SlowestPlus,90*second,10*second};
  Event adjustedEvent(p);
  r.setup.selectedMugId=1;
  r.setup.stageSlot={1,1,StageSanction::Penalty,5*second};
  r.start(clockUs+second);
  r.cross(r.c.control.scheduledGo()-second);
  r.clear();
  r.request(clockUs,Type::SessionOperationRequest,SessionOperation::RestartRace);
  r.cross(r.c.control.scheduledGo());
  r.clear();
  r.cross(r.attempt().start+30*second);
  r.clear();
  assert(adjustedEvent.accept(r.c.engine));
  r.request(clockUs,Type::SessionOperationRequest,SessionOperation::EndRace);
  run(adjustedEvent,2,1,1,0);
  assert(adjustedEvent.classify(rows)==Event::Status::Classified);
  assert(rows[0].total==35*second && rows[1].total==45*second && rows[1].rank==2);
}

int main() {
  eventTest();
  {
    Rig r;
    r.setup.stageSlot={2,3,StageSanction::Penalty,5*second};
    r.start();
    for (Time t : {9,14}) {
      r.cross(t*second);
      r.clear();
      assert(r.attempt().warning && !r.attempt().start);
      r.request((t+1)*second,Type::SessionOperationRequest,SessionOperation::RestartRace);
    }
    r.cross(21*second);
    r.clear();
    r.cross(93*second+340000);
    r.clear();
    const auto& a=r.attempt();
    assert(a.sealed && a.stage==2 && a.attempt==3 && a.penalty==10*second);
    assert(a.raw==72340000 && a.adjusted==82340000);
  }
  {
    Rig r;
    r.setup.stageSlot.sanction=StageSanction::Dnf;
    r.start();
    r.cross(9*second);
    r.clear();
    assert(r.attempt().dnf && r.attempt().sealed && !r.attempt().start);
    assert(r.c.control.state()==SessionLifecycle::Finished);
  }
  {
    Rig r;
    r.setup.lapTarget=StageSplitCapacity+1;
    assert(!valid(r.setup));
    r.setup.lapTarget=3;
    r.start();
    for (Time t : {12,14,17,21}) {
      r.cross(t*second);
      r.clear();
      assert(r.attempt().sealed==(t==21));
    }
    const auto& a=r.attempt();
    assert(a.raw==9*second && a.splitCount==3);
    assert(a.splits[0]==2*second && a.splits[1]==3*second && a.splits[2]==4*second);
  }
  for (int from : {0,1}) {
    Rig r;
    const int to=1-from;
    r.setup.lapTarget=0;
    r.setup.startFinish.input=InputModule::simulatedDetectorIdentity(from);
    r.setup.stageFinish=r.setup.startFinish.input;
    assert(!valid(r.setup));
    r.setup.stageFinish=InputModule::simulatedDetectorIdentity(to);
    r.detectors.setFault(to,true);
    r.start();
    assert(!r.c.session.current());
    r.detectors.setFault(to,false);
    r.start();
    r.cross(11*second,to);
    r.clear();
    assert(!r.attempt().start);
    r.cross(12*second,from);
    r.clear();
    r.cross(14*second,from);
    r.clear();
    assert(!r.attempt().finish);
    r.cross(19*second,to);
    r.clear();
    assert(r.attempt().sealed && !r.attempt().splitCount && r.attempt().raw==7*second);
  }
  {
    Rig r;
    r.start();
    assert(r.c.control.scheduledGo()==10*second);
    r.step(10*second);
    assert(!r.attempt().start);
    r.cross(11*second,1);
    assert(!r.attempt().start);
    r.cross(12*second,0,100000);
    assert(r.attempt().start==12*second);
    r.input.setSimulatedSource(true);
    r.step(13*second); // continuously blocked, no second edge
    assert(!r.attempt().finish);
    r.input.setSimulatedSource(false);
    r.clear();
    r.cross(19*second,0,300000);
    assert(!r.attempt().sealed && r.attempt().finish==19*second);
    r.clear();
    assert(r.attempt().sealed && r.attempt().raw==7*second && r.attempt().adjusted==7*second);
    assert(r.c.control.state()==SessionLifecycle::Finished);
    assert(!r.c.engine.recordsEligible() && !r.c.engine.historyEligible() && !r.c.engine.persistencePending());
    assert(!r.history.count() && !r.records.trackRecord());
  }
  {
    Rig r;
    r.start();
    r.cross(10*second-1,0,100);
    r.clear();
    assert(r.attempt().warning && !r.attempt().start && r.c.control.state()==SessionLifecycle::Paused);
    r.request(11*second,Type::SessionOperationRequest,SessionOperation::RestartRace,0);
    assert(!r.c.control.scheduledGo());
    r.request(12*second,Type::SessionOperationRequest,SessionOperation::RestartRace);
    assert(r.c.control.scheduledGo()==17*second);
    r.cross(17*second);
    assert(r.attempt().start==17*second);
    r.clear();
    r.cross(18*second);
    r.request(18*second,Type::SessionOperationRequest,SessionOperation::EndRace);
    assert(!r.c.session.current() && !r.attempt().sealed && !r.attempt().start);
    r.clear();
    r.start(19*second);
    r.cross(24*second);
    assert(r.attempt().start==24*second && !r.attempt().finish);
  }
  {
    Rig r;
    r.setup.simulatedSession=false;
    assert(!valid(r.setup));
    r.setup.simulatedSession=true;
    r.detectors.setFault(0,true);
    r.start();
    assert(!r.c.session.current());
  }
  {
    Rig r;
    r.start();
    r.cross(12*second);
    r.clear();
    r.cross(19*second);
    // A fault from the Input endpoint before settlement must suppress sealing.
    Message failure{};
    failure.type=Type::RaceIntegrityFault;
    failure.integrityReason=RaceIntegrityReason::InputEventDeliveryOverrun;
    assert(r.bus.publish(r.e.input,failure)==Delivery::Delivered);
    r.clear();
    assert(r.c.engine.faulted() && !r.attempt().sealed);
    assert(r.c.control.state()==SessionLifecycle::Faulted);
  }
  puts("Timed Stage Loop PASS");
}

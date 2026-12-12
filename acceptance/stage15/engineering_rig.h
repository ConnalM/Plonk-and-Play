#pragma once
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
  UnavailableHistoryStore unavailableHistory;
  UnavailableTrackRecordStore unavailableRecords;
  HistoryStore& history;
  TrackRecordStore& records;
  Controller c{bus,e.raceControl,e.raceEngine,history,records,detectors,*this,nullptr,nullptr,nullptr};
  InputModule input{bus,e.input,detectors};
  ProposedRaceSetup setup{};
  Rig(HistoryStore* log=nullptr, TrackRecordStore* scores=nullptr)
    : history(log?*log:unavailableHistory), records(scores?*scores:unavailableRecords) {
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

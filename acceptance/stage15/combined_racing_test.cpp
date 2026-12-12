#define PP_TIMED_STAGE_ENGINEERING 1
#define PP_DRAG_ENGINEERING 1
#include "engineering_rig.h"

#include <map>
#include <vector>

struct WritableStore final : Store {
  std::map<unsigned,std::vector<uint8_t>> slots;
  unsigned writes=0;
  bool available() const override { return true; }
  bool read(unsigned id,uint8_t* out,size_t n) override {
    auto it=slots.find(id);
    if(it==slots.end() || it->second.size()!=n)return false;
    memcpy(out,it->second.data(),n);
    return true;
  }
  bool write(unsigned id,const uint8_t* data,size_t n) override {
    ++writes;
    slots[id].assign(data,data+n);
    return true;
  }
};

int main() {
  WritableStore storage;
  SlotHistoryStore history(storage);
  SlotTrackRecordStore records(storage);
  uint32_t sequence=0;
  const uint8_t marker[]={1,2,3};
  assert(history.append(marker,sizeof marker,sequence));
  assert(records.observe(1,20*second));
  const auto writes=storage.writes;
  Rig r(&history,&records);
  auto& engine=r.c.engine;
  auto& control=r.c.control;
  auto retire=[&](SessionOperation operation) {
    assert(control.state()==SessionLifecycle::Finished);
    assert(!engine.recordsEligible() && !engine.historyEligible());
    assert(r.history.count()==1 && r.records.trackRecord()==20*second);
    assert(r.records.lanePb(1)==20*second && storage.writes==writes);
    r.request(clockUs,Type::SessionOperationRequest,operation);
    assert(storage.writes==writes);
    assert(!r.c.session.current() && !control.simulatedSessionArmed());
    assert(!engine.completedResult().sealed && !engine.stageAttempt().sealed && !engine.dragRun().sealed);
    assert(r.detectors.staging()==DetectorProvider::Staging::Approach);
  };
  auto circuit=[&]() {
    r.setup.mode=SessionMode::LapRace;
    r.setup.lapTarget=1;
    r.start(clockUs+second);
    r.cross(control.scheduledGo()+second);
    r.clear();
    assert(engine.completedResult().sealed && engine.completedResult().entries[0].laps==1);
    retire(SessionOperation::RaceAgain);
  };
  circuit();
  r.setup.mode=SessionMode::TimedStage;
  r.setup.falseStartCapability=true;
  r.setup.falseStartPolicy=1;
  r.start(clockUs+second);
  r.cross(control.scheduledGo()+2*second);
  r.clear();
  r.cross(control.scheduledGo()+9*second);
  r.clear();
  assert(engine.stageAttempt().sealed && engine.stageAttempt().raw==7*second);
  retire(SessionOperation::EndRace);

  r.setup.mode=SessionMode::Drag;
  r.setup.falseStartCapability=false;
  r.setup.falseStartPolicy=0;
  r.setup.lapTarget=0;
  r.start(clockUs+second);
  assert(!r.c.session.current());
  r.cross(clockUs+second);
  r.clear();
  r.start(clockUs+second);
  r.cross(control.scheduledGo()+230000);
  r.clear();
  r.cross(engine.dragRun().launch+6840000,1);
  assert(!engine.dragRun().sealed);
  r.clear();
  assert(engine.dragRun().sealed && engine.dragRun().elapsedUs==6840000);
  retire(SessionOperation::EndRace);
  circuit();
  puts("Circuit -> Rally -> Drag -> Circuit PASS");
}

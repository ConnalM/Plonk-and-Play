#define PP_TIMED_STAGE_ENGINEERING 1
#define PP_DRAG_ENGINEERING 1
#include "engineering_rig.h"

int main() {
  Rig r;
  auto& engine=r.c.engine;
  auto& control=r.c.control;
  auto retire=[&](SessionOperation operation) {
    assert(control.state()==SessionLifecycle::Finished);
    assert(!engine.recordsEligible() && !engine.historyEligible());
    assert(!r.history.count() && !r.records.trackRecord());
    r.request(clockUs,Type::SessionOperationRequest,operation);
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

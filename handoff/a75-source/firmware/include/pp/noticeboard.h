#pragma once
#include "race_control.h"
#include "race_engine.h"
#include "system_time.h"
namespace pp {
struct NoticeboardEntryState { uint32_t raceEntryId,mugId,laps,classifiedLaps,lapPenalty,position,lapsBehind;uint8_t lane;RaceEngineModule::LiveGapKind gapKind;Time gapTime,lastLapTime,bestLapTime;bool hasLap,waitingForTimingOrigin; bool completed=false,hasOvertimeOffset=false; Time finishDuration=0,overtimeOffset=0; constexpr NoticeboardEntryState(uint32_t id=0,uint32_t mug=0,uint32_t lap=0,Time time=0,bool present=false,Time best=0,bool waiting=false,uint32_t classified=0,uint32_t penalty=0,uint8_t laneValue=0,uint32_t positionValue=0,uint32_t behind=0,RaceEngineModule::LiveGapKind gap=RaceEngineModule::LiveGapKind::None,Time gapValue=0):raceEntryId(id),mugId(mug),laps(lap),classifiedLaps(classified),lapPenalty(penalty),position(positionValue),lapsBehind(behind),lane(laneValue),gapKind(gap),gapTime(gapValue),lastLapTime(time),bestLapTime(best),hasLap(present),waitingForTimingOrigin(waiting){} };
struct NoticeboardState {
#if defined(PP_TIMED_STAGE_ENGINEERING) && defined(PP_DRAG_ENGINEERING)
  DetectorProvider::Staging staging=DetectorProvider::Staging::Approach;
  DragLight light=DragLight::Off;
  int64_t reactionUs=0;
  Time rawUs=0, penaltyUs=0, adjustedUs=0;
  bool launched=false, warning=false, dnf=false, red=false;
  uint32_t splits=0;
  bool splitHeld=false;
  Time lastSplitUs=0;
  Time splitUs[StageSplitCapacity]{};
#endif
  SessionLifecycle lifecycle=SessionLifecycle::Ready;SessionMode sessionMode=SessionMode::None;uint32_t proposalRevision=0;uint32_t raceEntryId=0,laps=0,lapTarget=0;Time lastLapTime=0,scheduledGo=0,pauseEffectiveAt=0,scheduledRestartAt=0,sessionFastestLap=0,durationExpiryAt=0,remainingDuration=0,overtime=0;uint16_t durationMinutes=0;bool durationExpired=false,simulatedSession=false;LapFinishBehaviour finishBehaviour=LapFinishBehaviour::Immediate;RestartMethod restartMethod=RestartMethod::None;bool hasLap=false;NoticeboardEntryState entries[PP_MAX_ENTRIES]{};uint8_t entryCount=0;bool deadHeat=false,raceIntegrityFaulted=false,resultValid=true;RaceIntegrityReason raceIntegrityReason=RaceIntegrityReason::None;bool resultSealed=false;Time winningTime=0,finishTime=0,fastestLap=0;uint32_t historySequence=0;bool persistencePending=false,persistenceFault=false;uint8_t redLightCount=0,redLightsLit=0,startSignal=0;Time redIntervalUs=0,finalDelayUs=0;StartPresentationPhase startPhase=StartPresentationPhase::None;Time startPhaseUntil=0;bool startLightsGreen=false;Time finishDisplayUntil=0,finishDisplayRemaining=0;uint8_t finishDisplayDurationSeconds=5;bool finishDisplayActive=false,practiceSummaryAvailable=false; Time raceElapsed=0;
};
struct NoticeboardTimerState {
  SessionLifecycle lifecycle=SessionLifecycle::Ready;
  SessionMode sessionMode=SessionMode::None;
  bool durationExpired=false;
  LapFinishBehaviour finishBehaviour=LapFinishBehaviour::Immediate;
  Time remainingDuration=0;
  Time overtime=0;
};
// P&P-owned presentation values which change with the authoritative clock or
// start schedule. These are a display stream, not Noticeboard mutations.
struct NoticeboardPresentationState {
#if defined(PP_TIMED_STAGE_ENGINEERING) && defined(PP_DRAG_ENGINEERING)
  uint8_t staging=0, light=0;
  uint32_t splitCount=0;
  bool launched=false;
  bool splitHeld=false;
  Time runSecond=0;
#endif
  SessionLifecycle lifecycle=SessionLifecycle::Ready;
  SessionMode sessionMode=SessionMode::None;
  bool durationExpired=false;
  Time remainingDuration=0;
  Time overtime=0;
  StartPresentationPhase startPhase=StartPresentationPhase::None;
  uint8_t redLightsLit=0;
  uint8_t redLightCount=0;
  bool startLightsGreen=false;
};
class Noticeboard {
#if defined(PP_TIMED_STAGE_ENGINEERING) && defined(PP_DRAG_ENGINEERING)
  // Frozen Loop presentation default. A reconnect observes the original crossing.
  bool holdStageSplit(Time now) const {
    const auto& a=engine_.stageAttempt();
    const Time crossing=engine_.latestStageSplitAt();
    return control_.state()==SessionLifecycle::Racing && crossing && !a.finish &&
           !a.sealed && !a.dnf && !a.warning && now>=crossing && now-crossing<3000000ULL;
  }
#endif
public:
  Noticeboard(const RaceControlModule& c,const RaceEngineModule&e,const ActiveSessionDefinition&a):control_(c),engine_(e),active_(a){}
  void setSession(const SessionDefinition& d){definition_=&d;}
  NoticeboardState current()const{return currentAt(systemTime());}
  NoticeboardTimerState timerAt(Time now)const{
    NoticeboardTimerState s{};
    s.lifecycle=control_.state();
    s.sessionMode=control_.mode();
    s.durationExpired=control_.durationExpired();
    s.finishBehaviour=control_.definition()?control_.definition()->finishBehaviour():LapFinishBehaviour::Immediate;
    s.remainingDuration=control_.durationRemaining(now);
    if(s.sessionMode==SessionMode::Endurance&&s.lifecycle==SessionLifecycle::Racing&&s.finishBehaviour==LapFinishBehaviour::CompleteCurrentLap&&s.durationExpired&&control_.durationExpiryAt()){
      s.overtime=now>control_.durationExpiryAt()?now-control_.durationExpiryAt():0;
    }
    return s;
  }
  NoticeboardPresentationState presentationAt(Time now)const{
    NoticeboardPresentationState s{};
    const auto timer=timerAt(now);
    s.lifecycle=timer.lifecycle;
    s.sessionMode=timer.sessionMode;
    s.durationExpired=timer.durationExpired;
    s.remainingDuration=timer.remainingDuration;
    s.overtime=timer.overtime;
    s.startPhase=control_.startPresentationPhase(now);
    s.redLightsLit=control_.redLightsLit(now);
    s.redLightCount=control_.redLightCount();
    s.startLightsGreen=control_.startLightsGreen(now);
#if defined(PP_TIMED_STAGE_ENGINEERING) && defined(PP_DRAG_ENGINEERING)
    s.staging=uint8_t(control_.staging());
    if (RaceControlModule::engineeringMode(s.sessionMode)) {
      const auto& drag=engine_.dragRun();
      const auto& stage=engine_.stageAttempt();
      const bool strip=s.sessionMode==SessionMode::Drag;
      const Time origin=strip ? drag.launch : stage.start;
      const Time end=strip ? drag.finish : stage.finish;
      s.launched=origin!=0;
      s.runSecond=origin && now>=origin ? ((end ? end : now)-origin)/1000000 : 0;
      s.splitCount=stage.splitCount;
      s.splitHeld=!strip && holdStageSplit(now);
      s.light=uint8_t(drag.light(now));
      if (strip) {
        s.startPhase=StartPresentationPhase::None;
        s.redLightsLit=s.redLightCount=0;
        s.startLightsGreen=false;
      }
    }
#endif
    return s;
  }
  NoticeboardState currentAt(Time now)const{
    NoticeboardState s{};s.lifecycle=control_.state();s.sessionMode=control_.mode();s.proposalRevision=control_.proposalRevision();s.scheduledGo=control_.scheduledGo();s.pauseEffectiveAt=control_.pauseEffectiveAt();s.scheduledRestartAt=control_.scheduledRestartAt();s.restartMethod=control_.restartMethod();s.redLightCount=control_.redLightCount();s.redLightsLit=control_.redLightsLit(now);s.startSignal=control_.startSignal();s.redIntervalUs=control_.definition()?control_.definition()->redIntervalUs():0;s.finalDelayUs=control_.finalDelay();s.lapTarget=control_.definition()?control_.definition()->lapTarget():(control_.proposedRaceSetup()?control_.proposedRaceSetup()->lapTarget:0);s.entryCount=engine_.entryCount();s.durationMinutes=control_.definition()?control_.definition()->durationMinutes():0;s.durationExpiryAt=control_.durationExpiryAt();s.remainingDuration=control_.durationRemaining(now);s.durationExpired=control_.durationExpired();s.simulatedSession=control_.definition()?control_.definition()->simulatedSession():(control_.proposedRaceSetup()?control_.proposedRaceSetup()->simulatedSession:false);s.finishBehaviour=control_.definition()?control_.definition()->finishBehaviour():LapFinishBehaviour::Immediate;
    for(uint8_t i=0;i<s.entryCount;i++){const auto&e=engine_.entryState(i);const uint8_t lane=control_.definition()?control_.definition()->entry(i).lane:uint8_t(i+1);const auto gap=engine_.liveGapKind(i);s.entries[i]=NoticeboardEntryState(e.raceEntryId,e.mugId,e.laps,e.lastLapTime,e.hasLap,e.bestLapTime,e.waitingForTimingOrigin,e.laps>e.lapPenalty?e.laps-e.lapPenalty:0,e.lapPenalty,lane,engine_.livePosition(i),engine_.liveLapsBehind(i),gap,engine_.liveGapValue(i));s.entries[i].completed=engine_.entryCompleted(i);s.entries[i].finishDuration=engine_.entryFinishDuration(i);s.entries[i].hasOvertimeOffset=engine_.entryOvertimeOffset(i,s.entries[i].overtimeOffset);if(e.bestLapTime&&(!s.sessionFastestLap||e.bestLapTime<s.sessionFastestLap))s.sessionFastestLap=e.bestLapTime;}
    if(s.entryCount){s.raceEntryId=s.entries[0].raceEntryId;s.laps=s.entries[0].laps;s.lastLapTime=s.entries[0].lastLapTime;s.hasLap=s.entries[0].hasLap;}
    selectLatestLap(s,engine_);
    if(s.lifecycle!=SessionLifecycle::Ready) s.raceElapsed=engine_.raceElapsedAt(now);
    s.deadHeat=engine_.deadHeat();s.raceIntegrityFaulted=control_.integrityFaulted();s.raceIntegrityReason=control_.integrityReason();s.resultValid=!s.raceIntegrityFaulted;
    const auto&r=engine_.completedResult();s.resultSealed=r.sealed;s.winningTime=r.winningTime;s.finishTime=r.finishTime;s.fastestLap=r.fastestLap;s.overtime=r.overtime&&r.finishTime>r.expiryTime?r.finishTime-r.expiryTime:0;
    // During Finish Current Lap the authoritative expiry boundary is already
    // settled, but the result is not sealed until the eligible lap arrives.
    // Expose live overtime from the same P&P clock so Browser presentation can
    // show it without creating a second timing authority.
    if(s.sessionMode==SessionMode::Endurance&&s.finishBehaviour==LapFinishBehaviour::CompleteCurrentLap&&s.durationExpired&&!s.resultSealed&&s.durationExpiryAt){s.overtime=now>s.durationExpiryAt?now-s.durationExpiryAt:0;}
    s.historySequence=engine_.historySequence();s.persistencePending=engine_.persistencePending();s.persistenceFault=engine_.persistenceFault();s.startPhase=control_.startPresentationPhase(now);s.startPhaseUntil=control_.startPresentationUntil();s.startLightsGreen=control_.startLightsGreen(now);s.finishDisplayActive=control_.finishDisplayActive(now);s.finishDisplayUntil=control_.finishDisplayUntil();s.finishDisplayRemaining=control_.finishDisplayRemaining(now);s.finishDisplayDurationSeconds=control_.finishDisplayDurationSeconds();s.practiceSummaryAvailable=engine_.practiceSummary().available;
#if defined(PP_TIMED_STAGE_ENGINEERING) && defined(PP_DRAG_ENGINEERING)
    s.staging=control_.staging();
    if (s.sessionMode==SessionMode::TimedStage) {
      const auto& a=engine_.stageAttempt();
      s.launched=a.start!=0;
      s.warning=a.warning; s.dnf=a.dnf;
      s.rawUs=a.raw; s.penaltyUs=a.penalty; s.adjustedUs=a.adjusted;
      s.splits=a.splitCount;
      s.splitHeld=holdStageSplit(now);
      for (uint32_t i=0;i<a.splitCount;++i) s.splitUs[i]=a.splits[i];
      if (a.splitCount) s.lastSplitUs=a.splits[a.splitCount-1];
      s.raceElapsed=a.finish ? a.finish-a.start : a.start && now>=a.start ? now-a.start : 0;
      s.resultSealed=a.sealed;
      s.resultValid=a.sealed && !a.dnf && !engine_.faulted();
    } else if (s.sessionMode==SessionMode::Drag) {
      const auto& d=engine_.dragRun();
      s.startPhase=StartPresentationPhase::None;
      s.redLightsLit=s.redLightCount=0;
      s.startLightsGreen=false;
      s.launched=d.launch!=0;
      s.light=d.light(now); s.reactionUs=d.reactionUs; s.red=d.red;
      s.raceElapsed=d.finish ? d.elapsedUs : d.launch && now>=d.launch ? now-d.launch : 0;
      s.resultSealed=d.sealed;
      s.resultValid=d.sealed && !d.red && !engine_.faulted();
    }
#endif
    return s;
  }
  const RaceEngineModule::CompletedRaceResult& completedResult() const{return engine_.completedResult();}
  const ProposedRaceSetup* proposedRaceSetup() const{return control_.proposedRaceSetup();}
  StartReadiness readiness() const{return control_.readiness();}
  uint32_t proposalRevision() const{return control_.proposalRevision();}
  const RaceEngineModule::PracticeSummary& practiceSummary() const{return engine_.practiceSummary();}
private:
  static void selectLatestLap(NoticeboardState&s,const RaceEngineModule&e) __attribute__((noinline)){Time latest=0;for(uint8_t i=0;i<s.entryCount;i++){const auto&entry=e.entryState(i);if(entry.hasLap&&entry.recordCount&&entry.lastCrossing>=latest){latest=entry.lastCrossing;s.raceEntryId=entry.raceEntryId;s.laps=entry.laps;s.lastLapTime=entry.lastLapTime;s.hasLap=true;}}}
  const RaceControlModule&control_;const RaceEngineModule&engine_;const ActiveSessionDefinition&active_;const SessionDefinition*definition_=nullptr;
};
}

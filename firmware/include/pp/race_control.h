#pragma once
#include "core.h"
#include "session_definition.h"
#include "history_store.h"
#include "record_store.h"
#include "track_configuration.h"
#include "mug_catalog.h"
#include "taster_link_gate.h"
#include "system_time.h"

namespace pp {

enum class SessionLifecycle : uint8_t { Ready, Starting, Racing, Paused, Restarting, Finished, Faulted };
enum class StartReadiness : uint8_t { Ready, LifecycleNotStartable, InvalidRaceSetup, CapabilityUnavailable };
enum class StartPresentationPhase : uint8_t { None, Countdown, ResumeCountdown, Go };
enum class ReadinessSeverity : uint8_t { None, Blocking };
struct ReadinessContext { uint8_t version=1; StartReadiness readiness=StartReadiness::LifecycleNotStartable; ReadinessSeverity severity=ReadinessSeverity::Blocking; bool blocking=true; uint8_t lane=0; };

class RaceControlModule : public MugCatalogAuthority {
public:
  static constexpr Time StartLeadUs=1000000;
  static constexpr Time DefaultRedIntervalUs=1000000;
  static constexpr Time DefaultFinalDelayMinUs=500000;
  static constexpr Time DefaultFinalDelayMaxUs=2000000;
  RaceControlModule(Bus& bus,Bus::Endpoint endpoint,ActiveSessionDefinition& active, HistoryStore* history=nullptr, TrackRecordStore* records=nullptr, DetectorProvider* detectorProvider=nullptr, TrackConfigurationPersistence* trackConfigurationPersistence=nullptr, RacerSelectionPersistence* racerSelectionPersistence=nullptr, MugCatalog* mugCatalog=nullptr):bus_(bus),endpoint_(endpoint),active_(active),history_(history),records_(records),detectorProvider_(detectorProvider),trackConfigurationPersistence_(trackConfigurationPersistence),racerSelectionPersistence_(racerSelectionPersistence),mugCatalog_(mugCatalog) {}
  // Stage 6/7 preparation supplies an already-fixed external definition. It
  // does not exercise Browser START acceptance or create a competing path.
  void resetForFixture(){definition_=nullptr;setup_=nullptr;requiredCapabilityAvailable_=false;practiceSummaryPending_=false;state_=SessionLifecycle::Ready;go_=pauseAt_=scheduledRestart_=settledAt_=durationExpiry_=durationRemaining_=finishDisplayUntil_=goPresentationUntil_=0;restartMethod_=RestartMethod::None;startCommitted_=false;integrityFaulted_=false;pauseSettled_=false;durationExpired_=false;durationPublished_=false;resumeScheduled_=false;finishDisplayActive_=false;changed();}
  void resetRaceForFixture(){definition_=nullptr;requiredCapabilityAvailable_=false;practiceSummaryPending_=false;state_=SessionLifecycle::Ready;go_=pauseAt_=scheduledRestart_=settledAt_=durationExpiry_=durationRemaining_=finishDisplayUntil_=goPresentationUntil_=0;restartMethod_=RestartMethod::None;startCommitted_=false;integrityFaulted_=false;pauseSettled_=false;durationExpired_=false;durationPublished_=false;resumeScheduled_=false;finishDisplayActive_=false;changed();}
  void prepare(const SessionDefinition& definition){definition_=&definition;setup_=nullptr;practiceSummaryPending_=false;state_=SessionLifecycle::Ready;go_=pauseAt_=scheduledRestart_=settledAt_=durationExpiry_=durationRemaining_=finishDisplayUntil_=goPresentationUntil_=0;restartMethod_=RestartMethod::None;startCommitted_=false;integrityFaulted_=false;pauseSettled_=false;durationExpired_=false;durationPublished_=false;resumeScheduled_=false;finishDisplayActive_=false;changed();}
  // Stage 8 supplies the mutable working setup and current required-capability
  // availability. Race Control alone validates and commits an active session.
  void setProposedRaceSetup(const ProposedRaceSetup& setup){proposedSetup_=normalised(setup);setup_=&proposedSetup_;++proposalRevision_;definition_=active_.current();advanceRemoteRevision();}
  // Race Control remains the sole start-readiness authority.  The owning
  // integration supplies the current required-capability snapshot; consumers
  // never infer readiness from detector events or cached Browser state.
  void setRequiredCapabilityAvailable(bool available){if(requiredCapabilityAvailable_!=available)advanceRemoteRevision();requiredCapabilityAvailable_=available;}
  void setDetectorProvider(DetectorProvider& provider){detectorProvider_=&provider;}
  void setMugCatalog(MugCatalog& catalog){mugCatalog_=&catalog;}
  // The physical Taster's local START is a distinct, non-official source.
  void setStandaloneTasterEndpoint(Bus::Endpoint endpoint){standaloneTasterSource_=endpoint.id;}
  void setControllerStartAuthority(Bus::Endpoint endpoint, const StartAuthority& authority){controllerSource_=endpoint.id;controllerAuthority_=&authority;advanceRemoteRevision();}
  // The simulated-racing fixture is armed before START through a dedicated
  // test-only Browser action. The flag is carried by the controller-owned
  // proposal and frozen into SessionDefinition; ordinary setup requests never
  // set it.
  bool armSimulatedSession(){
    if(state_!=SessionLifecycle::Ready||startCommitted_||!setup_)return false;
    if(proposedSetup_.simulatedSession)return true;
    proposedSetup_.simulatedSession=true;setup_=&proposedSetup_;++proposalRevision_;changed();return true;
  }
  bool simulatedSessionArmed()const{return setup_&&setup_->simulatedSession;}
  bool simulatedSessionActive()const{return definition_&&definition_->simulatedSession();}
  uint32_t sessionExitRevision()const{return sessionExitRevision_;}
  // Named-MUG creation is a controller-authoritative installation operation.
  // Browser supplies only its current logical context; lifecycle and storage
  // gates remain here beside the existing setup authority.
  MugCreateResult createMug(ClientContext context, const char* name, uint32_t& id) override {
    id = 0;
    if (context != ClientContext::RaceDirectorSmug) return MugCreateResult::PermissionDenied;
    if (state_ != SessionLifecycle::Ready || startCommitted_) return MugCreateResult::LifecycleNotStartable;
    if (!mugCatalog_ || !mugCatalog_->loaded() || !mugCatalog_->available()) return MugCreateResult::StorageUnavailable;
    switch (mugCatalog_->create(name, id)) {
      case MugCatalog::Result::Accepted: return MugCreateResult::Accepted;
      case MugCatalog::Result::InvalidName: return MugCreateResult::InvalidName;
      case MugCatalog::Result::CapacityFull: return MugCreateResult::CapacityFull;
      case MugCatalog::Result::IdExhausted: return MugCreateResult::IdExhausted;
      case MugCatalog::Result::NotLoaded:
      case MugCatalog::Result::StorageUnavailable: return MugCreateResult::StorageUnavailable;
      default: return MugCreateResult::StorageUnavailable;
    }
  }
  bool start(Time now){
    if(!definition_||state_!=SessionLifecycle::Ready||startCommitted_)return false;
    return beginStart(now);
  }
  void tick(Time now){
    Message event;
    while(bus_.receive(endpoint_,event)) {
      if(event.type==Type::StartRequest) handleStart(event,now);
      else if(event.type==Type::SessionOperationRequest) handleOperation(event,now);
      else if(event.type==Type::SetupRequest) handleSetup(event);
      else if(event.type==Type::PauseSettled){pauseSettled_=true;settledAt_=event.relevantTime;changed();}
#ifdef PP_TIMED_STAGE_ENGINEERING
      else if(event.type==Type::FalseStart && mode()==SessionMode::TimedStage &&
              event.correlation==definition_->sessionId() &&
              (state_==SessionLifecycle::Starting || state_==SessionLifecycle::Racing)) {
        state_=SessionLifecycle::Paused;
        go_=goPresentationUntil_=0;
        changed();
      }
      else if(event.type==Type::CompetitionComplete && event.sessionMode==SessionMode::TimedStage &&
              (mode()!=SessionMode::TimedStage || event.correlation!=definition_->sessionId())) continue;
#endif
#ifdef PP_DRAG_ENGINEERING
      else if(event.type==Type::CompetitionComplete && event.sessionMode==SessionMode::Drag &&
              (mode()!=SessionMode::Drag || event.correlation!=definition_->sessionId())) continue;
#endif
      else if(event.type==Type::CompetitionComplete){if(state_!=SessionLifecycle::Faulted){state_=SessionLifecycle::Finished;restartMethod_=RestartMethod::None;scheduledRestart_=0;startFinishDisplay(now);changed();}}
      else if(event.type==Type::RaceIntegrityFault){integrityFaulted_=true;integrityReason_=event.integrityReason;state_=SessionLifecycle::Faulted;restartMethod_=RestartMethod::None;scheduledRestart_=0;changed();}
    }
    if(state_==SessionLifecycle::Starting&&now>=go_){
      state_=SessionLifecycle::Racing;
      goPresentationUntil_=go_+1000000ULL;
      if(resumeScheduled_){
        // Resume uses the same authoritative start boundary as the normal
        // Lap Race start sequence. The future Resume operation is published
        // when accepted, so the Race Engine knows the boundary before a
        // crossing at GO can arrive; this transition only makes GO visible.
        resumeScheduled_=false;
        if(mode()==SessionMode::Endurance){durationExpiry_=go_+durationRemaining_;durationRemaining_=0;durationExpired_=false;durationPublished_=false;}
        publishFact(Type::Resumed,go_);
      } else if(mode()==SessionMode::Endurance){
        durationExpiry_=go_+(definition_?definition_->durationUs():0);durationPublished_=false;
      }
      changed();
    }
    if(state_==SessionLifecycle::Racing&&mode()==SessionMode::Endurance&&!durationExpired_&&durationExpiry_&&now>=durationExpiry_){durationExpired_=true;durationRemaining_=0;if(!durationPublished_){Message expiry{};expiry.type=Type::EnduranceExpired;expiry.relevantTime=durationExpiry_;if(bus_.publish(endpoint_,expiry)==Delivery::Delivered)durationPublished_=true;}changed();}
    if(state_==SessionLifecycle::Restarting&&now>=scheduledRestart_){state_=SessionLifecycle::Racing;publishFact(Type::Resumed,now);changed();}
    if(finishDisplayActive_&&now>=finishDisplayUntil_){finishDisplayActive_=false;finishDisplayUntil_=0;changed();}
  }
  SessionLifecycle state()const{return state_;}
  SessionMode mode()const{return definition_?definition_->mode():SessionMode::None;}
  Time scheduledGo()const{return go_;}
  Time startPresentationUntil()const{return goPresentationUntil_?goPresentationUntil_:go_;}
  // GREEN is an explicit Session Definition choice.  The one-second
  // authoritative GO interval exists for both styles, but only GREEN
  // illuminates the five physical pod positions; LIGHTS OUT leaves them
  // dormant at GO and during ordinary racing.
  bool startLightsGreen(Time now)const{return state_==SessionLifecycle::Racing&&goPresentationUntil_&&now<goPresentationUntil_&&definition_&&definition_->startSignal()==1;}
  Time pauseEffectiveAt()const{return pauseAt_;}
  Time scheduledRestartAt()const{return scheduledRestart_;}
  Time durationExpiryAt()const{return durationExpiry_;}
  Time durationRemaining(Time now)const{if(mode()!=SessionMode::Endurance)return 0;if(durationExpired_)return 0;if(state_==SessionLifecycle::Paused||(state_==SessionLifecycle::Starting&&resumeScheduled_))return durationRemaining_;if(durationExpiry_&&now<durationExpiry_)return durationExpiry_-now;return 0;}
  bool durationExpired()const{return durationExpired_;}
  bool resumeScheduled()const{return resumeScheduled_;}
  // Authoritative current sequential red-light step.  The Browser receives
  // this value and never reconstructs it from scheduledGo or wall-clock time.
  uint8_t redLightsLit(Time now)const{
    if(!definition_||!go_||state_!=SessionLifecycle::Starting)return 0;
    const uint8_t reds=definition_->redLightCount();const Time interval=definition_->redIntervalUs();
    if(!reds||!interval||now>=go_)return 0;
    const Time sequence=Time(reds)*interval+finalDelay_;if(go_<sequence)return reds;
    const Time first=go_-sequence;if(now<first)return 0;
    const Time elapsed=now-first;const uint64_t step=uint64_t(elapsed/interval)+1;return step>reds?reds:uint8_t(step);
  }
  StartPresentationPhase startPresentationPhase(Time now)const{if(!definition_||!go_)return StartPresentationPhase::None;if(state_==SessionLifecycle::Starting)return now>=go_?StartPresentationPhase::Go:(resumeScheduled_?StartPresentationPhase::ResumeCountdown:StartPresentationPhase::Countdown);if(state_==SessionLifecycle::Racing&&now<goPresentationUntil_)return StartPresentationPhase::Go;return StartPresentationPhase::None;}
  bool finishDisplayActive(Time now)const{return finishDisplayActive_&&now<finishDisplayUntil_;}
  Time finishDisplayUntil()const{return finishDisplayUntil_;}
  Time finishDisplayRemaining(Time now)const{return finishDisplayActive(now)?finishDisplayUntil_-now:0;}
  uint8_t finishDisplayDurationSeconds()const{return finishDisplayDurationSeconds_;}
  void setFinishDisplayDurationSeconds(uint8_t seconds){finishDisplayDurationSeconds_=seconds>60?60:seconds;}
  ReadinessContext readinessContext()const{ReadinessContext c{};c.readiness=readiness();c.blocking=c.readiness!=StartReadiness::Ready;c.severity=c.blocking?ReadinessSeverity::Blocking:ReadinessSeverity::None;return c;}
  RestartMethod restartMethod()const{return restartMethod_;}
  bool pauseSettled()const{return pauseSettled_;}
  Delivery lastFactDelivery()const{return lastFactDelivery_;}
  const SessionDefinition* definition()const{return definition_;}
  const ProposedRaceSetup* proposedRaceSetup()const{return setup_;}
  uint32_t proposalRevision()const{return proposalRevision_;}
  StartReadiness readiness()const{
    if(state_!=SessionLifecycle::Ready||startCommitted_)return StartReadiness::LifecycleNotStartable;
    if(!setup_||!valid(*setup_))return StartReadiness::InvalidRaceSetup;
    RequestRejection identityFailure = RequestRejection::InvalidRaceSetup;
    if (!validMugIdentity(setup_->entries[0].mugId, identityFailure) ||
        (setup_->activeLanes > 1 && !validMugIdentity(setup_->entries[1].mugId, identityFailure)))
      return StartReadiness::InvalidRaceSetup;
#if defined(PP_TIMED_STAGE_ENGINEERING) && defined(PP_DRAG_ENGINEERING)
    if (engineeringMode(setup_->mode) && (!detectorProvider_ ||
        !requiredDetectorCapabilitiesHealthy(*setup_,*detectorProvider_) ||
        (setup_->mode==SessionMode::Drag && !detectorProvider_->stagedClear())))
      return StartReadiness::CapabilityUnavailable;
#endif
    if(!requiredCapabilityAvailable_)return StartReadiness::CapabilityUnavailable;
    return StartReadiness::Ready;
  }
  static bool standaloneMode(SessionMode mode) {
    return mode==SessionMode::LapRace || mode==SessionMode::Endurance;
  }
  static bool engineeringMode(SessionMode mode) {
#if defined(PP_TIMED_STAGE_ENGINEERING) && defined(PP_DRAG_ENGINEERING)
    return mode==SessionMode::TimedStage || mode==SessionMode::Drag;
#else
    (void)mode;
    return false;
#endif
  }
#if defined(PP_TIMED_STAGE_ENGINEERING) && defined(PP_DRAG_ENGINEERING)
  // Selection needs a valid mapping, not a staged car. START separately
  // verifies the live detector provider, identity, lifecycle and staging.
  static bool browserRunMapping(const ProposedRaceSetup& setup, SessionMode mode) {
    const auto first=setup.entries[0].startFinish.input;
    if (!setup.activeLanes || !setup.entries[0].mugId) return false;
    if (mode==SessionMode::TimedStage)
      return first==InputModule::simulatedDetectorIdentity(0) ||
             first==InputModule::simulatedDetectorIdentity(1);
    if (mode!=SessionMode::Drag || first!=InputModule::simulatedDetectorIdentity(0))
      return false;
    const auto second=setup.activeLanes>1 ? setup.entries[1].startFinish.input
                                          : setup.secondStartFinish.input;
    return second==InputModule::simulatedDetectorIdentity(1);
  }
  DetectorProvider::Staging staging() const {
    return detectorProvider_ ? detectorProvider_->staging() : DetectorProvider::Staging::Approach;
  }
#endif
  static bool supportedMode(SessionMode mode){return engineeringMode(mode)|| mode==SessionMode::LapRace||mode==SessionMode::OpenPractice||mode==SessionMode::Endurance;}
  bool startCommitted()const{return startCommitted_;} bool integrityFaulted()const{return integrityFaulted_;} RaceIntegrityReason integrityReason()const{return integrityReason_;}
  uint8_t redLightCount()const{return definition_?definition_->redLightCount():5;} uint8_t startSignal()const{return definition_?definition_->startSignal():0;} uint8_t startTiming()const{return definition_?definition_->startTiming():2;} Time finalDelay()const{return finalDelay_;}
  // Optional remote ingress. Owner loop only, after authenticated transport
  // admission and after processing ordinary Race Control events. No network
  // worker may call these methods. No Bus request or result correlation is
  // allocated for the remote path; all actual sporting handlers are shared.
  bool openRemoteTaster(taster_link::Session fresh) {
    if(remoteSession_.valid() || !remoteGate_.open(fresh)) return false;
    remoteSession_=fresh;return true;
  }
  void closeRemoteTaster() {
    remoteGate_.disconnect();remoteSession_={};
  }
  taster_link::Context remoteTasterContext() const {
    namespace tl=taster_link;
    const auto stamp=controllerAuthority_?controllerAuthority_->standaloneStamp():StandaloneAuthorityStamp{};
    tl::Lifecycle life=tl::Lifecycle::Other;
    switch(state_) {
      case SessionLifecycle::Ready: life=tl::Lifecycle::Ready;break;
      case SessionLifecycle::Starting: life=tl::Lifecycle::Starting;break;
      case SessionLifecycle::Racing: life=tl::Lifecycle::Racing;break;
      case SessionLifecycle::Paused: life=tl::Lifecycle::Paused;break;
      case SessionLifecycle::Finished: life=tl::Lifecycle::Finished;break;
      default: break;
    }
    const bool activeSupported=remoteMode(mode());
    const bool proposedSupported=setup_ && remoteMode(setup_->mode) &&
      setup_->activeLanes>=1 && setup_->activeLanes<=2;
    const bool fixedModes=life==tl::Lifecycle::Ready?
      (mode()==SessionMode::None || activeSupported):activeSupported;
    const bool fixedLanes=!definition_ || (definition_->entryCount()>=1 && definition_->entryCount()<=2);
    const bool allowed=remoteSession_.valid() && stamp.generation && stamp.allowed &&
      remoteRevision_ && life!=tl::Lifecycle::Other && fixedModes && proposedSupported &&
      fixedLanes && !integrityFaulted_;
    return {remoteSession_,stamp.generation,remoteRevision_,
      definition_?definition_->sessionId():0,proposalRevision_,life,allowed};
  }
  taster_link::Status submitRemoteTaster(const taster_link::Command& cmd,Time now) {
    return remoteGate_.submit(cmd,remoteTasterContext(),now);
  }
  taster_link::Status remoteTasterResult(taster_link::Session session,uint64_t id) const {
    return remoteGate_.result(session,id);
  }
  // Called by the Core owner only, with no intervening owner-loop mutation.
  // Returns whether a real handler was invoked, not whether it accepted.
  bool executeRemoteTaster() {
    namespace tl=taster_link;
    tl::Command cmd{};
    if(!remoteGate_.take(remoteTasterContext(),systemTime(),cmd)) return false;
    Message request{};
    request.clientContext=ClientContext::StandaloneTaster;
    // The sole private direct invocation below is not a spoofed local
    // endpoint or Browser token. Never accept arbitrary native Messages.
    if(cmd.action==tl::Action::Setup) {
      if(!setup_) {remoteGate_.complete(cmd.session,cmd.id,false);return false;}
      request.type=Type::SetupRequest;
      request.sessionMode=cmd.mode==tl::Mode::Laps?SessionMode::LapRace:SessionMode::Endurance;
      request.setupLapTarget=cmd.mode==tl::Mode::Laps?cmd.value:setup_->lapTarget;
      request.setupDurationMinutes=cmd.mode==tl::Mode::Timed?cmd.value:setup_->durationMinutes;
      request.setupFinishPolicy=static_cast<uint8_t>(cmd.mode==tl::Mode::Laps?
        LapFinishBehaviour::CompleteFullRaceDistance:LapFinishBehaviour::CompleteCurrentLap);
      request.proposalRevision=cmd.proposalRevision;
    } else if(cmd.action==tl::Action::Start) {
      request.type=Type::StartRequest;request.sessionMode=SessionMode::None;
    } else {
      request.type=Type::SessionOperationRequest;
      switch(cmd.action) {
        case tl::Action::Pause:request.operation=SessionOperation::Pause;break;
        case tl::Action::Resume:request.operation=SessionOperation::Resume;break;
        case tl::Action::Abandon:request.operation=SessionOperation::EndRace;request.probe=1;break;
        case tl::Action::RaceAgain:request.operation=SessionOperation::RaceAgain;break;
        default:remoteGate_.complete(cmd.session,cmd.id,false);return false;
      }
    }
    // Final atomic authority claim is the execution linearisation point:
    // a committed lease transition BEFORE it invalidates the command, even
    // after takeover/release. A later transition is ordered AFTER the claim.
    // No persistence, Bus publication or handler runs under the lease lock.
    if(systemTime()>=cmd.expiresAtUs || !controllerAuthority_ ||
       !controllerAuthority_->claimStandalone(cmd.authorityGeneration)) {
      remoteGate_.complete(cmd.session,cmd.id,false);return false;
    }
    // Recheck the monotonic deadline after any wait for the short lease
    // mutex; use the fresh owner time for the actual sporting handler.
    const Time now=systemTime();
    if(now>=cmd.expiresAtUs) {
      remoteGate_.complete(cmd.session,cmd.id,false);return false;
    }
    remoteExecuting_=true;remoteAccepted_=false;
    if(request.type==Type::SetupRequest) handleSetup(request);
    else if(request.type==Type::StartRequest) handleStart(request,now);
    else handleOperation(request,now);
    remoteExecuting_=false;
    remoteGate_.complete(cmd.session,cmd.id,remoteAccepted_);
    return true;
  }
private:
  static bool remoteMode(SessionMode mode) {
    return mode==SessionMode::LapRace || mode==SessionMode::Endurance;
  }
  void advanceRemoteRevision() {
    if(remoteRevision_) remoteRevision_=remoteRevision_==UINT64_MAX?0:remoteRevision_+1;
  }
  bool beginStart(Time now){
    if (definition_ && definition_->mode()==SessionMode::OpenPractice) {
      go_=0; finalDelay_=0; goPresentationUntil_=0; state_=SessionLifecycle::Racing; changed(); return true;
    }
    Time scheduledGo=0, delay=0;
    if(!calculateStartSchedule(now,scheduledGo,delay))return false;
    Message scheduled{};scheduled.type=Type::GoScheduled;scheduled.relevantTime=scheduledGo;
#ifdef PP_TIMED_STAGE_ENGINEERING
    if (mode()==SessionMode::TimedStage) {
      scheduled.countdownAt=now;
      scheduled.correlation=definition_->sessionId();
    }
#endif
#ifdef PP_DRAG_ENGINEERING
    if (mode()==SessionMode::Drag) {
      scheduled.treeStart=now;
      scheduled.correlation=definition_->sessionId();
    }
#endif
    if(bus_.publish(endpoint_,scheduled)!=Delivery::Delivered)return false;
    go_=scheduledGo; finalDelay_=delay; goPresentationUntil_=0; state_=SessionLifecycle::Starting; changed();return true;
  }
  bool calculateStartSchedule(Time now,Time& scheduledGo,Time& delay)const{
    if(!definition_)return false;
#ifdef PP_DRAG_ENGINEERING
    if (mode()==SessionMode::Drag) {
      delay=definition_->redIntervalUs()*(definition_->dragTree()==DragTree::Pro ? 1 : 3);
      scheduledGo=now+delay;
      return scheduledGo>now;
    }
#endif
#if defined(PP_STAGE8_ACCEPTANCE) || defined(PP_STAGE9_ACCEPTANCE) || defined(PP_STAGE9_DEMO) || defined(PP_STAGE10_ACCEPTANCE) || defined(PP_STAGE10_DEMO) || defined(PP_STAGE11_ACCEPTANCE) || defined(PP_STAGE11_DEMO) || defined(PP_STAGE12_ACCEPTANCE) || defined(PP_STAGE12_DEMO)
    scheduledGo=now+StartLeadUs; delay=StartLeadUs;
#else
    const uint8_t reds=definition_->redLightCount();
    const Time interval=definition_->redIntervalUs();
    delay=0;
    if(definition_->startTiming()==1) delay=definition_->fixedFinalDelayUs();
    else if(definition_->startTiming()==2) {
      // A single deterministic selection is committed into the schedule. The
      // product build seeds this from the controller clock; acceptance tests
      // may drive the clock deterministically.
      const Time span=DefaultFinalDelayMaxUs-DefaultFinalDelayMinUs;
      delay=DefaultFinalDelayMinUs+((now^uint64_t(nextSessionId_)*1103515245u)%(span+1));
    }
    scheduledGo=now+Time(reds)*interval+delay;
#endif
    return true;
  }
  void result(uint32_t correlation,RequestResult value,RequestRejection reason=RequestRejection::None){
    if(remoteExecuting_) {remoteAccepted_=value==RequestResult::Accepted;return;}
    Message response{};response.type=Type::RequestResult;response.correlation=correlation;response.requestResult=value;response.rejection=reason;
    bus_.publish(endpoint_,response);
  }
  void reject(uint32_t correlation,RequestRejection reason){result(correlation,RequestResult::Rejected,reason);}
  void publishOperation(SessionOperation op,RestartMethod method,Time at){
    Message m{};m.type=Type::SessionOperation;m.operation=op;m.restartMethod=method;m.relevantTime=at;
    bus_.publish(endpoint_,m);
  }
  void publishFact(Type type,Time at){Message f{};f.type=type;f.relevantTime=at;f.restartMethod=restartMethod_;lastFactDelivery_=bus_.publish(endpoint_,f);}
  void handleOperation(const Message& request,Time now){
    const bool tasterControl=remoteExecuting_ || (request.clientContext==ClientContext::StandaloneTaster&&request.source==standaloneTasterSource_&&(!controllerAuthority_||!controllerAuthority_->hasController()));
    const bool controllerControl=request.clientContext==ClientContext::RaceDirectorSmug&&controllerAuthority_&&request.source==controllerSource_&&controllerAuthority_->authorizesStart(request.controlOwner);
#if !defined(ARDUINO)
    const bool fixtureControl=!controllerAuthority_&&request.clientContext==ClientContext::RaceDirectorSmug&&request.source!=standaloneTasterSource_;
#else
    const bool fixtureControl=false;
#endif
    if (tasterControl && setup_ && !standaloneMode(setup_->mode)) {
      reject(request.correlation,RequestRejection::PermissionDenied); return;
    }
    if(!tasterControl&&!controllerControl&&!fixtureControl){reject(request.correlation,RequestRejection::PermissionDenied);return;}
#ifdef PP_TIMED_STAGE_ENGINEERING
    if (mode()==SessionMode::TimedStage) {
      if (!controllerControl || request.probe!=1) {
        reject(request.correlation,RequestRejection::PermissionDenied); return;
      }
      // Confirmed Restart after a warning means the Director has repositioned
      // the car. Keep the same frozen attempt, but require a new countdown.
      if (request.operation==SessionOperation::RestartRace && state_==SessionLifecycle::Paused &&
          detectorProvider_ && requiredDetectorCapabilitiesHealthy(*definition_,*detectorProvider_) &&
          beginStart(now)) {
        result(request.correlation,RequestResult::Accepted); return;
      }
      if (request.operation==SessionOperation::EndRace && state_!=SessionLifecycle::Faulted) {
        retireSession();
        go_=goPresentationUntil_=0;
        finishDisplayActive_=false;
        changed(); result(request.correlation,RequestResult::Accepted); return;
      }
      reject(request.correlation,RequestRejection::LifecycleNotAbandonable); return;
    }
#endif
#ifdef PP_DRAG_ENGINEERING
    if (mode()==SessionMode::Drag) {
      if (!controllerControl || request.probe!=1 || request.operation!=SessionOperation::EndRace ||
          state_==SessionLifecycle::Faulted) {
        reject(request.correlation,RequestRejection::LifecycleNotAbandonable); return;
      }
      retireSession();
      go_=goPresentationUntil_=0;
      finishDisplayActive_=false;
      changed(); result(request.correlation,RequestResult::Accepted); return;
    }
#endif
    if(request.operation==SessionOperation::ClearHistory||request.operation==SessionOperation::ClearLane1Records||request.operation==SessionOperation::ClearLane2Records||request.operation==SessionOperation::ClearTrackRecord||request.operation==SessionOperation::ClearAllRecords){
      if(request.probe!=1){reject(request.correlation,RequestRejection::ConfirmationRequired);return;}
      bool cleared=false;
      if(request.operation==SessionOperation::ClearHistory)cleared=history_&&history_->clear();
      else if(request.operation==SessionOperation::ClearLane1Records)cleared=records_&&records_->clearLane(1);
      else if(request.operation==SessionOperation::ClearLane2Records)cleared=records_&&records_->clearLane(2);
      else if(request.operation==SessionOperation::ClearTrackRecord)cleared=records_&&records_->clearTrack();
      else cleared=records_&&records_->clearAll();
      if(!cleared){reject(request.correlation,RequestRejection::StorageUnavailable);return;}
      changed();result(request.correlation,RequestResult::Accepted);return;
    }
    if(request.operation==SessionOperation::RaceAgain){
      if(state_!=SessionLifecycle::Finished||!definition_){reject(request.correlation,RequestRejection::LifecycleNotRaceAgain);return;}
       copySetupFromDefinition();active_.permitReplacement();retireSession();
      // RACE AGAIN starts a new session proposal. Clear all run-bound timing
      // and expiry state so a completed Endurance race cannot leak into the
      // next STARTING/RACING presentation.
      go_=pauseAt_=scheduledRestart_=settledAt_=durationExpiry_=durationRemaining_=finishDisplayUntil_=goPresentationUntil_=0;
      finalDelay_=0;restartMethod_=RestartMethod::None;pauseSettled_=false;
      durationExpired_=false;durationPublished_=false;resumeScheduled_=false;
      changed();result(request.correlation,RequestResult::Accepted);return;
    }
    if(request.operation==SessionOperation::PracticeAgain){
      if(state_!=SessionLifecycle::Ready||!practiceSummaryPending_||!setup_||setup_->mode!=SessionMode::OpenPractice){reject(request.correlation,RequestRejection::LifecycleNotPracticeAgain);return;}
      publishOperation(SessionOperation::PracticeAgain,RestartMethod::None,now);
      practiceSummaryPending_=false;changed();result(request.correlation,RequestResult::Accepted);return;
    }
    if(request.operation==SessionOperation::Resume){
      if(state_!=SessionLifecycle::Paused){reject(request.correlation,RequestRejection::LifecycleNotResumable);return;}
      if(!pauseSettled_){reject(request.correlation,RequestRejection::PauseSettlementPending);return;}
      if(mode()==SessionMode::Endurance&&durationExpired_){reject(request.correlation,RequestRejection::LifecycleNotResumable);return;}
      if(mode()!=SessionMode::OpenPractice){
        Time resumeGo=0,resumeDelay=0;
        if(!calculateStartSchedule(now,resumeGo,resumeDelay)){reject(request.correlation,RequestRejection::SessionDefinitionUnavailable);return;}
        // Keep paused duration frozen until authoritative GO. Race Engine
        // receives the future Relevant-Time operation immediately, preventing
        // pre-GO crossings while the normal configured countdown is presented.
        publishOperation(SessionOperation::Resume,RestartMethod::None,resumeGo);
        go_=resumeGo;finalDelay_=resumeDelay;goPresentationUntil_=0;resumeScheduled_=true;state_=SessionLifecycle::Starting;changed();result(request.correlation,RequestResult::Accepted);return;
      }
      publishOperation(SessionOperation::Resume,RestartMethod::None,now);
      state_=SessionLifecycle::Racing;publishFact(Type::Resumed,now);changed();result(request.correlation,RequestResult::Accepted);return;
    }
    if(request.operation==SessionOperation::EndSession){
      if(mode()!=SessionMode::OpenPractice || (state_!=SessionLifecycle::Racing&&state_!=SessionLifecycle::Paused)){reject(request.correlation,RequestRejection::LifecycleNotEndable);return;}
      if(state_==SessionLifecycle::Paused&&!pauseSettled_){reject(request.correlation,RequestRejection::PauseSettlementPending);return;}
      publishOperation(SessionOperation::EndSession,RestartMethod::None,now);
        retireSession();practiceSummaryPending_=true;go_=pauseAt_=scheduledRestart_=settledAt_=0;restartMethod_=RestartMethod::None;pauseSettled_=false;resumeScheduled_=false;changed();result(request.correlation,RequestResult::Accepted);return;
    }
    if(request.operation==SessionOperation::SkipFinishDisplay){
      if(state_!=SessionLifecycle::Finished||!finishDisplayActive(now)){reject(request.correlation,RequestRejection::LifecycleNotStartable);return;}
      finishDisplayActive_=false;finishDisplayUntil_=0;changed();result(request.correlation,RequestResult::Accepted);return;
    }
    if(request.operation==SessionOperation::RestartRace||request.operation==SessionOperation::EndRace){
      if(request.probe!=1){reject(request.correlation,RequestRejection::ConfirmationRequired);return;}
      // Lap Race abandonment retains the settled-pause fence. Endurance is
      // also explicitly abandonable while actively racing; a paused
      // Endurance session still has to complete that same settlement fence.
      const bool enduranceRacing=request.operation==SessionOperation::EndRace&&mode()==SessionMode::Endurance&&state_==SessionLifecycle::Racing;
      const bool settledPause=state_==SessionLifecycle::Paused&&pauseSettled_;
      if(!enduranceRacing&&!settledPause){reject(request.correlation,RequestRejection::LifecycleNotAbandonable);return;}
      if(request.operation==SessionOperation::RestartRace){
        if(definition_){copySetupFromDefinition();active_.permitReplacement();}
         retireSession();go_=pauseAt_=scheduledRestart_=settledAt_=0;restartMethod_=RestartMethod::None;pauseSettled_=false;resumeScheduled_=false;changed();result(request.correlation,RequestResult::Accepted);return;
      }
       // END RACE is an abandonment, but the committed setup remains the
       // valid proposal for the next session. Copy it before clearing the
       // active definition so the Browser can edit mode/duration/finish
       // without losing entries or lane mappings.
        if(definition_){copySetupFromDefinition();active_.permitReplacement();}
        retireSession();go_=pauseAt_=scheduledRestart_=settledAt_=finalDelay_=durationExpiry_=durationRemaining_=goPresentationUntil_=0;restartMethod_=RestartMethod::None;pauseSettled_=false;durationExpired_=false;durationPublished_=false;resumeScheduled_=false;changed();result(request.correlation,RequestResult::Accepted);return;
    }
    if(request.operation==SessionOperation::Pause){
      if(state_!=SessionLifecycle::Racing){reject(request.correlation,RequestRejection::LifecycleNotPausable);return;}
      pauseAt_=now;pauseSettled_=false;settledAt_=0;if(mode()==SessionMode::Endurance&&durationExpiry_){durationRemaining_=durationExpiry_>now?durationExpiry_-now:0;durationExpiry_=0;}publishOperation(SessionOperation::Pause,RestartMethod::None,pauseAt_);
      state_=SessionLifecycle::Paused;publishFact(Type::Paused,pauseAt_);changed();result(request.correlation,RequestResult::Accepted);return;
    }
    if(state_!=SessionLifecycle::Paused){reject(request.correlation,RequestRejection::LifecycleNotRestartable);return;}
    if(!pauseSettled_){reject(request.correlation,RequestRejection::PauseSettlementPending);return;}
    restartMethod_=request.operation==SessionOperation::HonourRestart?RestartMethod::Honour:RestartMethod::Grid;
    scheduledRestart_=now+3000000;publishOperation(request.operation,restartMethod_,scheduledRestart_);
    state_=SessionLifecycle::Restarting;publishFact(Type::RestartScheduled,scheduledRestart_);changed();result(request.correlation,RequestResult::Accepted);
  }
  void handleSetup(const Message& request){
    const bool tasterSetup=remoteExecuting_ || (request.clientContext==ClientContext::StandaloneTaster&&request.source==standaloneTasterSource_&&(!controllerAuthority_||!controllerAuthority_->hasController()));
    const bool controllerSetup=request.clientContext==ClientContext::RaceDirectorSmug&&controllerAuthority_&&request.source==controllerSource_&&controllerAuthority_->authorizesStart(request.controlOwner);
#if !defined(ARDUINO)
    const bool fixtureSetup=!controllerAuthority_&&request.clientContext==ClientContext::RaceDirectorSmug&&request.source!=standaloneTasterSource_;
#else
    const bool fixtureSetup=false;
#endif
    if (tasterSetup && (!standaloneMode(request.sessionMode) || (setup_ && !standaloneMode(setup_->mode)))) {
      reject(request.correlation,RequestRejection::PermissionDenied); return;
    }
    if(!tasterSetup&&!controllerSetup&&!fixtureSetup){reject(request.correlation,RequestRejection::PermissionDenied);return;}
    if(state_!=SessionLifecycle::Ready||startCommitted_){reject(request.correlation,RequestRejection::LifecycleNotStartable);return;}
    if(!setup_){reject(request.correlation,RequestRejection::InvalidRaceSetup);return;}
    if(request.proposalRevision!=proposalRevision_){reject(request.correlation,RequestRejection::ProposalRevisionConflict);return;}
    // Detector installation and racer identity persistence are independent
    // Browser actions.  Refuse a hand-crafted combined mutation before either
    // namespace can be committed; the generic Store boundary cannot atomically
    // publish both records together.
    if (request.setupAssignmentMask != 0 && request.setupRacerAssignmentMask != 0) {
      reject(request.correlation, RequestRejection::InvalidRaceSetup);
      return;
    }
    ProposedRaceSetup candidate=*setup_;
#if defined(PP_TIMED_STAGE_ENGINEERING) && defined(PP_DRAG_ENGINEERING)
    if (engineeringMode(candidate.mode) || engineeringMode(request.sessionMode)) {
      if (!controllerSetup || request.setupAssignmentMask || request.setupRacerAssignmentMask ||
          (engineeringMode(request.sessionMode) && !candidate.simulatedSession)) {
        reject(request.correlation,RequestRejection::PermissionDenied); return;
      }
      if (!engineeringMode(candidate.mode)) circuitSetup_=candidate;
      const bool armed=candidate.simulatedSession;
      if (circuitSetup_.activeLanes==2) candidate=circuitSetup_;
      candidate.simulatedSession=armed;
      if (engineeringMode(request.sessionMode)) {
        if (!browserRunMapping(candidate,request.sessionMode)) {
          reject(request.correlation,RequestRejection::InvalidRaceSetup); return;
        }
        candidate.activeLanes=1;
        candidate.secondStartFinish=candidate.entries[1].startFinish;
        candidate.falseStartCapability=request.sessionMode==SessionMode::TimedStage;
        candidate.falseStartPolicy=candidate.falseStartCapability ? 1 : 0;
        candidate.dragTree=DragTree::Sportsman;
        candidate.stageSlot={};
        candidate.stageFinish={};
      }
    }
#endif
    candidate.mode=request.sessionMode;
    candidate.lapTarget=request.setupLapTarget;
    candidate.durationMinutes=request.setupDurationMinutes;
    candidate.finish=static_cast<LapFinishBehaviour>(request.setupFinishPolicy);
#if defined(PP_TIMED_STAGE_ENGINEERING) && defined(PP_DRAG_ENGINEERING)
    if (engineeringMode(candidate.mode)) {
      candidate.durationMinutes=0;
      candidate.finish=LapFinishBehaviour::Immediate;
      if (candidate.mode==SessionMode::Drag) candidate.lapTarget=0;
    }
#endif
    if (request.setupAssignmentMask != 0) {
      // Track Setup is a bounded two-lane installation operation.  The
      // proposal remains Race Control's authority; Browser values are only a
      // requested replacement and are validated here before publication.
      if (request.setupAssignmentMask != 0x03 || candidate.activeLanes != 2) {
        reject(request.correlation, RequestRejection::InvalidRaceSetup);
        return;
      }
      candidate.entries[0].startFinish.input = request.setupLane1;
      candidate.entries[0].startFinish.lane = 1;
      candidate.entries[0].startFinish.role = InputRole::StartFinish;
      candidate.entries[1].startFinish.input = request.setupLane2;
      candidate.entries[1].startFinish.lane = 2;
      candidate.entries[1].startFinish.role = InputRole::StartFinish;
      candidate.startFinish = candidate.entries[0].startFinish;
      candidate.secondStartFinish = candidate.entries[1].startFinish;
    }
    if (request.setupRacerAssignmentMask != 0) {
      // Racer identity is a separate two-lane assignment from detector
      // identity. Race Control validates and publishes both through the same
      // authoritative proposal boundary; Browser values are never trusted.
      if (request.setupRacerAssignmentMask != 0x03 || candidate.activeLanes != 2 ||
          !request.setupLane1MugId || !request.setupLane2MugId ||
          request.setupLane1MugId == request.setupLane2MugId) {
        reject(request.correlation, RequestRejection::InvalidRaceSetup);
        return;
      }
      candidate.entries[0].mugId = request.setupLane1MugId;
      candidate.entries[1].mugId = request.setupLane2MugId;
      candidate.selectedMugId = request.setupLane1MugId;
      candidate.secondMugId = request.setupLane2MugId;
    }
    if(!supportedMode(candidate.mode)||!valid(candidate)){reject(request.correlation,RequestRejection::InvalidRaceSetup);return;}
    if (request.setupAssignmentMask != 0 &&
        (!detectorProvider_ || !requiredDetectorCapabilitiesHealthy(candidate, *detectorProvider_))) {
      reject(request.correlation, RequestRejection::RequiredCapabilityUnavailable);
      return;
    }
    if (request.setupAssignmentMask != 0) {
      const TrackConfiguration configuration = TrackConfiguration::fromSetup(candidate);
      if (!trackConfigurationPersistence_ || !trackConfigurationPersistence_->save(configuration)) {
        reject(request.correlation, RequestRejection::StorageUnavailable);
        return;
      }
    }
    if (request.setupRacerAssignmentMask != 0) {
      RequestRejection identityFailure = RequestRejection::InvalidRaceSetup;
      if (!validMugIdentity(candidate.entries[0].mugId, identityFailure) ||
          !validMugIdentity(candidate.entries[1].mugId, identityFailure)) {
        reject(request.correlation, identityFailure);
        return;
      }
      if (!racerSelectionPersistence_ ||
          !racerSelectionPersistence_->save(candidate.entries[0].mugId, candidate.entries[1].mugId)) {
        reject(request.correlation, RequestRejection::StorageUnavailable);
        return;
      }
    }
#if defined(PP_TIMED_STAGE_ENGINEERING) && defined(PP_DRAG_ENGINEERING)
    if (candidate.mode!=setup_->mode && detectorProvider_) detectorProvider_->resetStaging();
#endif
    proposedSetup_=normalised(candidate);setup_=&proposedSetup_;practiceSummaryPending_=false;++proposalRevision_;changed();result(request.correlation,RequestResult::Accepted);
  }
  void handleStart(const Message& request,Time now){
    const bool standaloneStart=remoteExecuting_ || (request.clientContext==ClientContext::StandaloneTaster&&standaloneTasterSource_!=0&&request.source==standaloneTasterSource_&&(!controllerAuthority_||!controllerAuthority_->hasController()));
    bool controllerStart=request.clientContext==ClientContext::RaceDirectorSmug&&controllerAuthority_&&request.source==controllerSource_&&controllerAuthority_->authorizesStart(request.controlOwner);
#if !defined(ARDUINO)
    // Host fixtures without an ingress adapter are explicit test-only shims;
    // production firmware remains fail-closed without the registered authority.
    if(!controllerAuthority_)controllerStart=request.clientContext==ClientContext::RaceDirectorSmug&&request.source!=standaloneTasterSource_;
#endif
    if (standaloneStart && setup_ && !standaloneMode(setup_->mode)) {
      reject(request.correlation,RequestRejection::PermissionDenied); return;
    }
    if(!standaloneStart&&!controllerStart){reject(request.correlation,RequestRejection::PermissionDenied);return;}
    // startCommitted_ reserves the race before a second closely arriving
    // request can be accepted, even if presentation has not yet refreshed.
    if(state_!=SessionLifecycle::Ready||startCommitted_){reject(request.correlation,RequestRejection::LifecycleNotStartable);return;}
    if(request.sessionMode!=SessionMode::None||request.durationMinutes||request.finishPolicy){reject(request.correlation,RequestRejection::InvalidRaceSetup);return;}
    if(readiness()==StartReadiness::InvalidRaceSetup){reject(request.correlation,RequestRejection::InvalidRaceSetup);return;}
    if(readiness()==StartReadiness::CapabilityUnavailable){reject(request.correlation,RequestRejection::RequiredCapabilityUnavailable);return;}
    if(!setup_){reject(request.correlation,RequestRejection::InvalidRaceSetup);return;}
    // The shared Browser proposal may legitimately exceed the fixed Taster's
    // lap limit. Reject only remote LAPS START, without changing the proposal
    // or blocking the explicit Setup command that can bring it into range.
    if(remoteExecuting_ && setup_->mode==SessionMode::LapRace && setup_->lapTarget>999) {
      reject(request.correlation,RequestRejection::InvalidRaceSetup);return;
    }
#ifdef PP_TIMED_STAGE_ENGINEERING
    if (setup_->mode==SessionMode::TimedStage &&
        (!controllerStart || !controllerAuthority_ || !detectorProvider_ ||
         !requiredDetectorCapabilitiesHealthy(*setup_,*detectorProvider_))) {
      reject(request.correlation,RequestRejection::RequiredCapabilityUnavailable); return;
    }
#endif
#ifdef PP_DRAG_ENGINEERING
    if (setup_->mode==SessionMode::Drag &&
        (!controllerStart || !controllerAuthority_ || !detectorProvider_ ||
         !detectorProvider_->stagedClear() ||
         !requiredDetectorCapabilitiesHealthy(*setup_,*detectorProvider_))) {
      reject(request.correlation,RequestRejection::RequiredCapabilityUnavailable); return;
    }
#endif
    ProposedRaceSetup requested=*setup_;
    if (!freezeMugNames(requested)) {
      reject(request.correlation, RequestRejection::InvalidRaceSetup);
      return;
    }
    const uint32_t sessionId=nextSessionId_,firstEntryId=nextRaceEntryId_;
    bool officialRecordEligible=controllerStart;
#ifdef PP_TIMED_STAGE_ENGINEERING
    if (requested.mode==SessionMode::TimedStage) officialRecordEligible=false;
#endif
#ifdef PP_DRAG_ENGINEERING
    if (requested.mode==SessionMode::Drag) officialRecordEligible=false;
#endif
    if(!active_.commit(requested,sessionId,firstEntryId,officialRecordEligible)){reject(request.correlation,RequestRejection::SessionDefinitionUnavailable);return;}
    ++nextSessionId_;nextRaceEntryId_+=requested.activeLanes;
    definition_=active_.current(); practiceSummaryPending_=false;
    startCommitted_=true;
    // The fixed data and one authoritative GO schedule exist before this
    // externally visible acceptance result.
    if(!beginStart(now)){startCommitted_=false;reject(request.correlation,RequestRejection::SessionDefinitionUnavailable);return;}
    result(request.correlation,RequestResult::Accepted);
  }
  void startFinishDisplay(Time now){finishDisplayActive_=finishDisplayDurationSeconds_!=0;finishDisplayUntil_=finishDisplayActive_?now+Time(finishDisplayDurationSeconds_)*1000000:0;}
  void changed(){advanceRemoteRevision();Message notice{};notice.type=Type::NoticeboardChanged;bus_.publish(endpoint_,notice);}
  void retireSession(){
#ifdef PP_DRAG_ENGINEERING
    // Circuit and Loop passages must never pre-stage the next Drag run.
    if (detectorProvider_) detectorProvider_->resetStaging();
#endif
    // A following START in the same bus drain must not consume readiness
    // calculated for the retiring simulated session.
    if(simulatedSessionActive()||simulatedSessionArmed())requiredCapabilityAvailable_=false;
    if(setup_ && proposedSetup_.simulatedSession){
      proposedSetup_.simulatedSession=false;
      ++proposalRevision_;
    }
    active_.clearForFixture();
    definition_=nullptr;
    state_=SessionLifecycle::Ready;
    startCommitted_=false;
    ++sessionExitRevision_;
  }
  void copySetupFromDefinition(){
    proposedSetup_={};
    proposedSetup_.lapTarget=definition_->lapTarget(); proposedSetup_.durationMinutes=definition_->durationMinutes(); proposedSetup_.finish=definition_->finishBehaviour(); proposedSetup_.activeLanes=definition_->entryCount();
    proposedSetup_.mode=definition_->mode();
    proposedSetup_.startsBeforeStartFinish=true; proposedSetup_.optionalFeaturesEnabled=false;
    proposedSetup_.redLightCount=definition_->redLightCount(); proposedSetup_.startSignal=definition_->startSignal(); proposedSetup_.startTiming=definition_->startTiming();
    proposedSetup_.redIntervalUs=definition_->redIntervalUs(); proposedSetup_.fixedFinalDelayUs=definition_->fixedFinalDelayUs();
    proposedSetup_.falseStartCapability=definition_->falseStartCapability(); proposedSetup_.falseStartPolicy=definition_->falseStartPolicy();
    for(uint8_t i=0;i<definition_->entryCount();++i){proposedSetup_.entries[i].startFinish=definition_->role(i);proposedSetup_.entries[i].mugId=definition_->entry(i).mugId;copyMugName(proposedSetup_.entries[i].mugName,definition_->entry(i).mugName,definition_->entry(i).mugId);}
    // Keep accepted source-level aliases synchronized for legacy fixtures and
    // two-entry Browser/demo compatibility; indexed entries are authoritative.
    if(definition_->entryCount()>0){proposedSetup_.startFinish=definition_->role(0);proposedSetup_.selectedMugId=definition_->entry(0).mugId;}
    if(definition_->entryCount()>1){proposedSetup_.secondStartFinish=definition_->role(1);proposedSetup_.secondMugId=definition_->entry(1).mugId;}
    proposedSetup_=normalised(proposedSetup_);setup_=&proposedSetup_;++proposalRevision_;
  }
  bool validMugIdentity(uint32_t id, RequestRejection& rejection) const {
    if (id == 1 || id == 2) return true;
    if (!id) { rejection = RequestRejection::InvalidRaceSetup; return false; }
    if (!mugCatalog_) return true; // source-compatible non-production fixtures
    if (!mugCatalog_->loaded() || !mugCatalog_->available()) {
      rejection = RequestRejection::StorageUnavailable;
      return false;
    }
    MugCatalog::Entry entry{};
    if (!mugCatalog_->find(id, entry, false)) {
      rejection = RequestRejection::InvalidRaceSetup;
      return false;
    }
    return true;
  }
  bool freezeMugNames(ProposedRaceSetup& setup) const {
    const ProposedRaceSetup normalized = normalised(setup);
    setup = normalized;
    for (uint8_t i = 0; i < normalized.activeLanes && i < PP_MAX_ENTRIES; ++i) {
      const uint32_t id = normalized.entries[i].mugId;
      if (id > 2 && mugCatalog_) {
        if (!mugCatalog_->loaded() || !mugCatalog_->available()) return false;
        MugCatalog::Entry entry{};
        if (!mugCatalog_->find(id, entry, false)) return false;
        copyMugName(setup.entries[i].mugName, entry.name, id);
      } else {
        copyMugName(setup.entries[i].mugName, nullptr, id);
      }
    }
    return true;
  }
#if defined(PP_TIMED_STAGE_ENGINEERING) && defined(PP_DRAG_ENGINEERING)
  ProposedRaceSetup circuitSetup_{};
#endif
  Bus& bus_;Bus::Endpoint endpoint_;ActiveSessionDefinition& active_;HistoryStore* history_=nullptr;TrackRecordStore* records_=nullptr;DetectorProvider* detectorProvider_=nullptr;TrackConfigurationPersistence* trackConfigurationPersistence_=nullptr;RacerSelectionPersistence* racerSelectionPersistence_=nullptr;MugCatalog* mugCatalog_=nullptr;const SessionDefinition* definition_=nullptr;const ProposedRaceSetup* setup_=nullptr;uint16_t standaloneTasterSource_=0,controllerSource_=0;const StartAuthority* controllerAuthority_=nullptr;
  SessionLifecycle state_=SessionLifecycle::Ready;Time go_=0,pauseAt_=0,scheduledRestart_=0,settledAt_=0,finalDelay_=0,durationExpiry_=0,durationRemaining_=0,finishDisplayUntil_=0,goPresentationUntil_=0;RestartMethod restartMethod_=RestartMethod::None;bool requiredCapabilityAvailable_=false,startCommitted_=false,integrityFaulted_=false,practiceSummaryPending_=false,pauseSettled_=false,durationExpired_=false,durationPublished_=false,resumeScheduled_=false,finishDisplayActive_=false;uint8_t finishDisplayDurationSeconds_=5;Delivery lastFactDelivery_=Delivery::Invalid;RaceIntegrityReason integrityReason_=RaceIntegrityReason::None;
  uint32_t nextSessionId_=1,nextRaceEntryId_=1;
  ProposedRaceSetup proposedSetup_{}; uint32_t proposalRevision_=1,sessionExitRevision_=0;
  taster_link::CommandGate remoteGate_{};
  taster_link::Session remoteSession_{};
  uint64_t remoteRevision_=1;
  bool remoteExecuting_=false,remoteAccepted_=false;
};

} // namespace pp

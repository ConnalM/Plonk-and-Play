#pragma once
#if defined(PP_TIMED_STAGE_ENGINEERING) && defined(PP_DRAG_ENGINEERING)
#include "taster_link_health.h"
#include <cstdio>

namespace pp::taster_link {
// Read-only text for the standalone role. Consume the link owner's view,
// never an unqualified packet or a locally advanced sporting clock.
struct RacingCard {
  const char* title="";
  const char* status="";
  char time[64]{};
  char detail[96]{};
};

inline bool renderRacingCard(const health::View& view,RacingCard& card) {
  using namespace wire;
  card={};
  const auto& s=view.snapshot;
  if(!view.hasSnapshot) return false;
  const bool setup=s.lifecycle==DisplayLifecycle::Ready;
  const DisplayMode mode=setup?s.proposalMode:s.activeMode;
  if(mode!=DisplayMode::Drag && mode!=DisplayMode::TimedStage) return false;
  if(view.state!=health::State::Fresh || !validDisplay(s)) {
    card.status=view.state==health::State::Synchronising?"Synchronising":"Link stale";
    return true;
  }
  const bool drag=mode==DisplayMode::Drag;
  card.title=drag?"Drag · simulated":"Rally · simulated";
  if(s.lifecycle==DisplayLifecycle::Faulted || (s.flags&IntegrityFault)) {
    card.status="Timing fault";
    return true;
  }
  if(setup) {
    constexpr const char* cues[]={"Move forward to stage","Roll back","Staged"};
    card.status=drag?cues[s.staging]:"Loop setup";
    return true;
  }
  const bool finished=s.lifecycle==DisplayLifecycle::Finished;
  if(s.red) card.status="Red light";
  else if(s.dnf) card.status="DNF";
  else if(s.warning) card.status="Reposition";
  else if(finished) card.status=(s.flags&ResultSealed)?"Finished":"Settling";
  else if(s.lifecycle==DisplayLifecycle::Paused) card.status="Paused";
  else if(s.lifecycle==DisplayLifecycle::Restarting) card.status="Restarting";
  else if(s.launched) card.status="Running";
  // The Drag tree uses its own sampled light, independent of circuit Green.
  else if(drag && s.lifecycle==DisplayLifecycle::Racing && s.light==5 &&
          view.coreNow.upper<s.phaseUntilUs) card.status="GO";
  else if(s.lifecycle==DisplayLifecycle::Starting) {
    constexpr const char* countdown[]={"Countdown","Amber 1","Amber 2","Amber 3","All amber"};
    card.status=drag && s.light<=4?countdown[s.light]:"Countdown";
  } else card.status="Armed";

  using U=unsigned long long;
  auto sec=[](uint64_t us){return U(us/1000000);};
  auto ms=[](uint64_t us){return U(us/1000%1000);};
  if(drag) {
    if(s.launched) {
      std::snprintf(card.time,sizeof card.time,"ET %llu.%03llu s",sec(s.elapsedUs),ms(s.elapsedUs));
      std::snprintf(card.detail,sizeof card.detail,"Reaction %c%llu.%03llu s",
                    s.red?'-':'+',sec(s.reactionMagnitudeUs),ms(s.reactionMagnitudeUs));
    }
  } else {
    const bool scored=finished && (s.flags&ResultSealed) && !s.dnf;
    const auto t=scored?s.adjustedUs:s.elapsedUs;
    if(!s.dnf) std::snprintf(card.time,sizeof card.time,"%s %llu.%03llu s",
                            scored?"Adjusted":"Stage",sec(t),ms(t));
    std::snprintf(card.detail,sizeof card.detail,"Splits %u · Last %llu.%03llu s · Penalty %llu.%03llu s",
                  unsigned(s.splits),sec(s.lastSplitUs),ms(s.lastSplitUs),sec(s.penaltyUs),ms(s.penaltyUs));
  }
  return true;
}
} // namespace pp::taster_link
#endif

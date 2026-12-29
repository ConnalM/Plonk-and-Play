#pragma once

#include "taster_link_health.h"
#include <cstdio>
#include <cstring>

namespace pp::taster_link::presentation {

enum class Scene : uint8_t { Unavailable, Synchronising, Stale, Unsupported,
                             Ready, Starting, Racing, Paused, Finished, Fault };

// V21's approved declarative screen shape. The Core stores profiles and sends
// only the currently applied configuration with each authoritative snapshot.
enum Field : uint16_t {
  ClockField=1u<<0, LaneField=1u<<1, RacerField=1u<<2, LapsField=1u<<3,
  GapAheadField=1u<<4, PositionField=1u<<5, LastLapField=1u<<6,
  BestLapField=1u<<7, FinishTimeField=1u<<8, ReactionField=1u<<9
};
enum class Preset : uint8_t { ClockOnly, LapCounts, Standings, All };
constexpr uint16_t presetFields(Preset preset) {
  switch(preset) {
    case Preset::ClockOnly: return ClockField;
    case Preset::LapCounts: return LaneField|LapsField;
    case Preset::Standings: return LaneField|RacerField|LapsField|PositionField;
    case Preset::All: return ClockField|LaneField|RacerField|LapsField|GapAheadField|
      PositionField|LastLapField|BestLapField;
  }
  return 0;
}
struct ScreenSpec {
  uint16_t fields = ClockField|LaneField|RacerField|LapsField;
  uint8_t lanesPerPage = 2; // Product shape permits 1..8; this transport carries two.
  uint8_t dwellSeconds = 5;
};
struct AuxiliaryConfig {
  char name[24]{};
  wire::DisplayMode association = wire::DisplayMode::None; // None means Manual/any.
  bool cycle = false;
  uint8_t screenCount = 1;
  ScreenSpec screens[8]{};
};
constexpr ScreenSpec kFactoryV21Screen{};
inline AuxiliaryConfig factoryV21Config() {
  AuxiliaryConfig config{};
  std::snprintf(config.name,sizeof config.name,"Factory default");
  config.screens[0]=kFactoryV21Screen;
  return config;
}
inline bool validAuxiliaryConfig(const AuxiliaryConfig& config) {
  constexpr uint16_t allowed=ClockField|LaneField|RacerField|LapsField|GapAheadField|
    PositionField|LastLapField|BestLapField;
  if (!config.name[0] || !std::memchr(config.name,'\0',sizeof config.name) ||
      !config.screenCount || config.screenCount>8) return false;
  for(uint8_t i=0;i<config.screenCount;++i) {
    const auto& screen=config.screens[i];
    if (!screen.fields || (screen.fields&~allowed) || !screen.lanesPerPage ||
        screen.lanesPerPage>8 || screen.dwellSeconds<2 || screen.dwellSeconds>60)
      return false;
  }
  return true;
}

struct Lane {
  bool present = false;
  bool winner = false;
  wire::Graphic graphic = wire::Graphic::GreenMgb;
  char label[wire::LabelSize]{};
  char racer[wire::LabelSize]{};
  char progress[32]{};
  char last[16]{};
  char best[16]{};
  char gapAhead[16]{};
  char position[12]{};
  char finish[16]{};
};

struct Frame {
  Scene scene = Scene::Unavailable;
  wire::DisplayMode mode = wire::DisplayMode::None;
  char heading[64]{};
  char status[32]{};
  char clockLabel[16]{};
  char clock[20]{};
  bool simulated = false;
  bool showLights = false;
  bool green = false;
  bool fullScreenStart = false;
  bool paused = false;
  uint8_t overlay = 0; // 0 none, 1 PAUSED, 2 RESUME, 3 GO
  uint8_t redCount = 0;
  uint8_t redLit = 0;
  uint8_t pausePhase = 0;
  uint8_t laneCount = 0;
  uint8_t firstLane = 0;
  uint8_t pageIndex = 0;
  uint8_t pageCount = 1;
  uint8_t screenIndex = 0;
  uint16_t fields = 0;
  Lane lanes[2]{};
};

struct SequenceSelection { ScreenSpec screen{}; uint8_t screenIndex=0; uint8_t pageIndex=0; };

// Taster-local presentation cursor. It consumes only the Core's committed
// auxiliary configuration carried with each coherent display snapshot. It
// never changes race state and pauses dwell/page movement for event overlays.
class SequenceCursor {
 public:
  SequenceSelection update(const health::View& view,uint64_t nowMs) {
    SequenceSelection out{};
    if(!view.hasSnapshot || !wire::validDisplay(view.snapshot)) { reset(); return out; }
    const auto& s=view.snapshot;
    const auto count=s.auxiliaryScreenCount ? s.auxiliaryScreenCount : uint8_t(1);
    const auto mode=s.lifecycle==wire::DisplayLifecycle::Ready ? s.proposalMode : s.activeMode;
    if(revision_!=s.auxiliaryConfigRevision || count!=screenCount_ || mode!=mode_) {
      revision_=s.auxiliaryConfigRevision; screenCount_=count; mode_=mode;
      screen_=page_=0; dwellAt_=nowMs; wasRacing_=false;
    }
    const bool racing=view.state==health::State::Fresh &&
      s.lifecycle==wire::DisplayLifecycle::Racing && s.phase!=wire::Phase::Countdown &&
      s.phase!=wire::Phase::ResumeCountdown && s.phase!=wire::Phase::Go;
    if(racing && !wasRacing_) dwellAt_=nowMs;
    if(racing) {
      const uint8_t lanes=s.entryCount>2?2:s.entryCount;
      const uint16_t fields=s.auxiliaryFields[screen_];
      const bool hasLanes=(fields&~uint16_t(ClockField))!=0;
      const uint8_t limit=s.auxiliaryLanesPerPage[screen_] ? s.auxiliaryLanesPerPage[screen_] : 1;
      const uint8_t pageCount=hasLanes && lanes ? static_cast<uint8_t>((lanes+limit-1U)/limit) : 1;
      const uint8_t dwell=s.auxiliaryDwellSeconds[screen_];
      if(dwell>=2 && nowMs>=dwellAt_ && nowMs-dwellAt_>=uint64_t(dwell)*1000ULL) {
        dwellAt_=nowMs;
        if(page_+1<pageCount) ++page_;
        else { page_=0; screen_=s.auxiliaryCycle && screen_+1<count ? static_cast<uint8_t>(screen_+1) : 0; }
      }
    }
    wasRacing_=racing;
    out.screenIndex=screen_; out.pageIndex=page_;
    out.screen={s.auxiliaryFields[screen_],s.auxiliaryLanesPerPage[screen_],s.auxiliaryDwellSeconds[screen_]};
    return out;
  }
  void reset() { screen_=page_=screenCount_=0;revision_=0;mode_=wire::DisplayMode::None;dwellAt_=0;wasRacing_=false; }
 private:
  uint32_t revision_=0;
  uint8_t screen_=0,page_=0,screenCount_=0;
  uint64_t dwellAt_=0;
  bool wasRacing_=false;
  wire::DisplayMode mode_=wire::DisplayMode::None;
};

inline bool requiresFullRedraw(const Frame& old, const Frame& next) {
  return old.scene!=next.scene || old.mode!=next.mode ||
    std::strcmp(old.heading,next.heading) || old.laneCount!=next.laneCount ||
    old.fields!=next.fields || old.pageIndex!=next.pageIndex ||
    old.fullScreenStart!=next.fullScreenStart || old.overlay!=next.overlay ||
    old.paused!=next.paused;
}

inline void formatClock(uint64_t us, char* out, size_t size) {
  if (!out || !size) return;
  const uint64_t totalSeconds = us / 1000000ULL;
  std::snprintf(out, size, "%02llu:%02llu",
                static_cast<unsigned long long>(totalSeconds / 60ULL),
                static_cast<unsigned long long>(totalSeconds % 60ULL));
}

inline void formatLapTime(uint64_t us, char* out, size_t size) {
  if (!out || !size) return;
  const uint64_t hundredths = (us + 5000ULL) / 10000ULL;
  const uint64_t seconds = hundredths / 100ULL;
  std::snprintf(out, size, "%02llu:%02llu.%02llu",
                static_cast<unsigned long long>(seconds / 60ULL),
                static_cast<unsigned long long>(seconds % 60ULL),
                static_cast<unsigned long long>(hundredths % 100ULL));
}

inline const wire::DisplayLane* findLane(const wire::DisplaySnapshot& s,
                                         uint8_t lane) {
  const uint8_t count=s.lifecycle==wire::DisplayLifecycle::Ready
      ? uint8_t(2) : s.entryCount;
  for (uint8_t i = 0; i < count && i < 2; ++i)
    if (s.lanes[i].lane == lane) return &s.lanes[i];
  return nullptr;
}
inline uint8_t laneForPage(const wire::DisplaySnapshot& s,uint8_t rowIndex) {
  if(s.lifecycle!=wire::DisplayLifecycle::Ready || s.proposedLanes!=1)
    return static_cast<uint8_t>(rowIndex+1);
  for(uint8_t lane=1;lane<=2;++lane) if(findLane(s,lane)) return lane;
  return static_cast<uint8_t>(rowIndex+1);
}

// Pure read-only projection for the graphical S5 auxiliary. It accepts only
// the already validated health view and uses racer, classification, position,
// and gap facts that the Core projected into that coherent snapshot.
inline Frame makeFrame(const health::View& view, uint32_t pausedElapsedMs = 0,
                       ScreenSpec screen = kFactoryV21Screen,
                       uint8_t requestedPage = 0) {
  Frame f{};
  if (screen.lanesPerPage < 1) screen.lanesPerPage = 1;
  if (screen.lanesPerPage > 8) screen.lanesPerPage = 8;
  screen.fields &= (ClockField|LaneField|RacerField|LapsField|GapAheadField|
                    PositionField|LastLapField|BestLapField);
  f.fields = screen.fields;
  if (!view.hasSnapshot) {
    f.scene = view.state == health::State::Synchronising
                  ? Scene::Synchronising : Scene::Unavailable;
    std::snprintf(f.heading, sizeof f.heading, "P&P AUXILIARY");
    std::snprintf(f.status, sizeof f.status, "%s",
                  f.scene == Scene::Synchronising ? "SYNCHRONISING" : "CORE UNAVAILABLE");
    return f;
  }

  const auto& s = view.snapshot;
  if (!wire::validDisplay(s)) {
    f.scene = Scene::Fault;
    std::snprintf(f.heading, sizeof f.heading, "P&P AUXILIARY");
    std::snprintf(f.status, sizeof f.status, "INVALID DISPLAY DATA");
    return f;
  }
  f.mode = s.lifecycle == wire::DisplayLifecycle::Ready ? s.proposalMode : s.activeMode;
  if (f.mode != wire::DisplayMode::Laps && f.mode != wire::DisplayMode::Timed &&
      f.mode != wire::DisplayMode::Practice) {
    f.scene = Scene::Unsupported;
    std::snprintf(f.heading, sizeof f.heading, "P&P AUXILIARY");
    std::snprintf(f.status, sizeof f.status, "WAITING FOR CORE");
    return f;
  }

  std::snprintf(f.heading, sizeof f.heading, "%s",
                f.mode == wire::DisplayMode::Laps ? "LAP RACE" :
                f.mode == wire::DisplayMode::Timed ? "ENDURANCE" : "OPEN PRACTICE");
  f.simulated = (s.flags & wire::Simulated) != 0;
  const bool fresh = view.state == health::State::Fresh;
  if (!fresh) {
    f.scene = view.state == health::State::Synchronising ? Scene::Synchronising : Scene::Stale;
    std::snprintf(f.status, sizeof f.status, "%s",
                  f.scene == Scene::Synchronising ? "SYNCHRONISING" : "LINK STALE");
  } else if ((s.flags & wire::IntegrityFault) || s.lifecycle == wire::DisplayLifecycle::Faulted) {
    f.scene = Scene::Fault;
    std::snprintf(f.status, sizeof f.status, "TIMING FAULT");
  } else {
    switch (s.lifecycle) {
      case wire::DisplayLifecycle::Ready:
        f.scene = Scene::Ready; std::snprintf(f.status, sizeof f.status, "READY"); break;
      case wire::DisplayLifecycle::Starting:
        f.scene = Scene::Starting; std::snprintf(f.status, sizeof f.status, "%s",
          s.phase == wire::Phase::ResumeCountdown ? "RESUME COUNTDOWN" : "STARTING"); break;
      case wire::DisplayLifecycle::Racing:
        f.scene = Scene::Racing; std::snprintf(f.status, sizeof f.status, "%s",
          s.phase == wire::Phase::Countdown ? "STARTING" : "RACING"); break;
      case wire::DisplayLifecycle::Paused:
        f.scene = Scene::Paused; f.paused = true;
        f.pausePhase = static_cast<uint8_t>((pausedElapsedMs / 500U) & 1U);
        std::snprintf(f.status, sizeof f.status, "PAUSED"); break;
      case wire::DisplayLifecycle::Finished:
        f.scene = Scene::Finished; std::snprintf(f.status, sizeof f.status, "RACE FINISHED"); break;
      case wire::DisplayLifecycle::Restarting:
        f.scene = Scene::Starting; std::snprintf(f.status, sizeof f.status, "RESUME COUNTDOWN"); break;
      default:
        f.scene = Scene::Fault; std::snprintf(f.status, sizeof f.status, "TIMING FAULT"); break;
    }
  }
  if (f.scene==Scene::Finished) {
    if (f.mode==wire::DisplayMode::Practice)
      std::snprintf(f.heading,sizeof f.heading,"PRACTICE SUMMARY");
    else if ((s.flags&(wire::DeadHeat|wire::ResultValid|wire::ResultSealed))==
             (wire::DeadHeat|wire::ResultValid|wire::ResultSealed))
      std::snprintf(f.heading,sizeof f.heading,"RACE COMPLETE - TIE");
    else
      std::snprintf(f.heading,sizeof f.heading,"RACE COMPLETE");
  }

  const bool ready = s.lifecycle == wire::DisplayLifecycle::Ready;
  if (f.mode == wire::DisplayMode::Laps) {
    std::snprintf(f.clockLabel, sizeof f.clockLabel, "ELAPSED");
    if (ready) formatClock(0, f.clock, sizeof f.clock);
    else if (fresh) formatClock(s.elapsedUs, f.clock, sizeof f.clock);
    f.laneCount = ready ? (s.proposedLanes ? s.proposedLanes : 2) : s.entryCount;
  } else if (f.mode == wire::DisplayMode::Timed) {
    std::snprintf(f.clockLabel, sizeof f.clockLabel, "%s",
                  ready ? "TARGET TIME" : (s.flags & wire::DurationExpired) ? "OVERTIME" : "TIME LEFT");
    if (ready) formatClock(static_cast<uint64_t>(s.proposalMinutes) * 60000000ULL,
                           f.clock, sizeof f.clock);
    else if (fresh && (s.flags & wire::DurationExpired))
      std::snprintf(f.clock,sizeof f.clock,"+%lu",static_cast<unsigned long>(s.overtimeUs/60000000ULL));
    else if (fresh) formatClock(s.remainingUs,f.clock,sizeof f.clock);
    f.laneCount = ready ? (s.proposedLanes ? s.proposedLanes : 2) : s.entryCount;
  } else {
    std::snprintf(f.clockLabel, sizeof f.clockLabel, "ELAPSED");
    if (ready) formatClock(0, f.clock, sizeof f.clock);
    else if (fresh) formatClock(s.elapsedUs, f.clock, sizeof f.clock);
    f.laneCount = ready ? (s.proposedLanes ? s.proposedLanes : 2) : s.entryCount;
  }
  uint8_t availableLanes = f.laneCount > 2 ? 2 : f.laneCount;
  f.pageCount = static_cast<uint8_t>((availableLanes + screen.lanesPerPage - 1U) /
                                     screen.lanesPerPage);
  if (!f.pageCount) f.pageCount=1;
  f.pageIndex = requestedPage < f.pageCount ? requestedPage :
                static_cast<uint8_t>(f.pageCount-1U);
  f.screenIndex=requestedPage;
  f.firstLane = static_cast<uint8_t>(f.pageIndex*screen.lanesPerPage);
  f.laneCount = availableLanes > f.firstLane
      ? static_cast<uint8_t>(availableLanes-f.firstLane) : 0;
  if (f.laneCount > screen.lanesPerPage) f.laneCount=screen.lanesPerPage;
  if (f.laneCount > 2) f.laneCount=2;

  const uint32_t target = ready ? s.proposalLaps : s.activeLaps;
  if (f.scene == Scene::Finished) {
    f.fields &= static_cast<uint16_t>(~ClockField);
    f.clock[0]='\0';
    f.clockLabel[0]='\0';
    if ((s.flags&(wire::ResultValid|wire::ResultSealed))==(wire::ResultValid|wire::ResultSealed)) {
      f.fields=LaneField|RacerField|LapsField|BestLapField;
      if (f.mode==wire::DisplayMode::Practice) f.fields|=LastLapField;
      else f.fields|=PositionField|FinishTimeField;
    }
  }
  if (f.mode==wire::DisplayMode::Practice)
    f.fields&=static_cast<uint16_t>(~(GapAheadField|PositionField));
  uint8_t uniqueWinnerLane=0;
  if (fresh && f.scene==Scene::Finished && f.mode!=wire::DisplayMode::Practice &&
      (s.flags&(wire::ResultValid|wire::ResultSealed|wire::DeadHeat))==
        (wire::ResultValid|wire::ResultSealed)) {
    uint8_t firstCount=0;
    for(uint8_t i=0;i<s.entryCount;++i) if(s.lanes[i].position==1) {
      uniqueWinnerLane=s.lanes[i].lane;
      ++firstCount;
    }
    if(firstCount!=1) uniqueWinnerLane=0;
  }
  if (!(f.fields&~ClockField)) {
    f.laneCount=0;
    f.firstLane=0;
    f.pageIndex=0;
    f.pageCount=1;
  }
  for (uint8_t i = 0; i < f.laneCount; ++i) {
    auto& row = f.lanes[i];
    const uint8_t laneId = laneForPage(s,static_cast<uint8_t>(f.firstLane+i));
    row.graphic = laneId == 1 ? wire::Graphic::GreenMgb : wire::Graphic::RedEtype;
    row.present = true;
    const auto* lane = findLane(s, laneId);
    if (lane) row.graphic = s.graphics[laneId - 1];
    row.winner=uniqueWinnerLane!=0 && lane && laneId==uniqueWinnerLane && lane->position==1;
    if (laneId <= s.labels.size() && s.labels[laneId-1][0])
      std::snprintf(row.label,sizeof row.label,"%s",s.labels[laneId-1].data());
    else
      std::snprintf(row.label,sizeof row.label,"LANE %u",static_cast<unsigned>(laneId));
    if(lane && lane->racerName[0])
      std::snprintf(row.racer,sizeof row.racer,"%s",lane->racerName.data());
    else std::snprintf(row.racer,sizeof row.racer,"--");
    if(lane && lane->gap==wire::Gap::Laps && lane->lapsBehind)
      std::snprintf(row.gapAhead,sizeof row.gapAhead,"%lu LAP%s",
                    static_cast<unsigned long>(lane->lapsBehind),lane->lapsBehind==1?"":"S");
    else if(lane && lane->gap==wire::Gap::Time && lane->gapUs)
      formatLapTime(lane->gapUs,row.gapAhead,sizeof row.gapAhead);
    else std::snprintf(row.gapAhead,sizeof row.gapAhead,"--");
    const uint32_t laps = lane ? lane->laps : 0;
    if(f.scene==Scene::Finished && lane) {
      std::snprintf(row.progress,sizeof row.progress,"%lu LAPS",
                    static_cast<unsigned long>(lane->laps));
    } else if (f.mode == wire::DisplayMode::Laps) {
      std::snprintf(row.progress, sizeof row.progress, "%lu / %lu",
                    static_cast<unsigned long>(laps), static_cast<unsigned long>(target));
    } else {
      std::snprintf(row.progress, sizeof row.progress, "%lu LAPS",
                    static_cast<unsigned long>(laps));
    }
    if (fresh && lane && (lane->flags & wire::HasLap))
      formatLapTime(lane->lastLapUs, row.last, sizeof row.last);
    else std::snprintf(row.last, sizeof row.last, "--:--.--");
    if (fresh && lane && lane->bestLapUs)
      formatLapTime(lane->bestLapUs, row.best, sizeof row.best);
    else std::snprintf(row.best, sizeof row.best, "--:--.--");
    // Practice is non-competitive. Never show position there.
    if (fresh && f.mode != wire::DisplayMode::Practice && lane && lane->position)
      std::snprintf(row.position, sizeof row.position, "P%lu",
                    static_cast<unsigned long>(lane->position));
    else row.position[0] = '\0';
    if (fresh && s.lifecycle == wire::DisplayLifecycle::Finished && lane && lane->finishUs)
      formatLapTime(lane->finishUs, row.finish, sizeof row.finish);
    else row.finish[0] = '\0';
  }

  if (uniqueWinnerLane) {
    const auto* winner=findLane(s,uniqueWinnerLane);
    if(winner) {
      const char* name=winner->racerName[0] ? winner->racerName.data() :
        (winner->lane>=1 && winner->lane<=2 && s.labels[winner->lane-1][0]
          ? s.labels[winner->lane-1].data() : (winner->lane==2 ? "LANE 2" : "LANE 1"));
      std::snprintf(f.heading,sizeof f.heading,"WINNER: %.52s",name);
    }
  }

  // Countdown lamps are copied from a fresh Core snapshot. GO is shown only
  // when the conservative clock interval proves scheduled goUs has passed;
  // packet arrival never becomes a timing authority.
  if (fresh && (s.phase == wire::Phase::Countdown ||
                s.phase == wire::Phase::ResumeCountdown || s.phase == wire::Phase::Go)) {
    f.showLights = true;
    f.redCount = s.redCount;
    f.redLit = s.redLit;
    const bool resuming = s.phase == wire::Phase::ResumeCountdown ||
                          s.restart != wire::Restart::None;
    f.fullScreenStart = !resuming;
    if (!resuming && (s.phase == wire::Phase::Countdown || s.phase == wire::Phase::Go)) {
      f.laneCount = 0;
    } else if (resuming) {
      f.overlay = 2;
    }
    if (s.phase == wire::Phase::Go) {
      f.redLit=0;
      if (!s.goUs) {
        std::snprintf(f.status, sizeof f.status, "SYNCING START");
      } else if (view.coreNow.lower < s.goUs) {
        std::snprintf(f.status, sizeof f.status, "%s",
                      view.coreNow.upper >= s.goUs ? "SYNCING GO" : "GO SCHEDULED");
      } else if (s.phaseUntilUs && view.coreNow.upper < s.phaseUntilUs) {
        f.green = s.startSignal == 1 && (s.flags & wire::Green) != 0;
        if (resuming) f.overlay=3;
        std::snprintf(f.status, sizeof f.status, "GO!");
      }
    }
  }
  if (f.paused) {
    f.overlay=1;
  }
  return f;
}

inline Frame makeConfiguredFrame(const health::View& view,uint32_t pausedElapsedMs,
                                 const SequenceSelection& selection) {
  auto frame=makeFrame(view,pausedElapsedMs,selection.screen,selection.pageIndex);
  frame.screenIndex=selection.screenIndex;
  return frame;
}

}  // namespace pp::taster_link::presentation

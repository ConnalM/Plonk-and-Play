#pragma once

#include "taster_link_health.h"
#include <cstdio>
#include <cstring>

namespace pp::taster_link::presentation {

enum class Scene : uint8_t { Unavailable, Synchronising, Stale, Unsupported,
                             Ready, Starting, Racing, Paused, Finished, Fault };

struct Lane {
  bool present = false;
  wire::Graphic graphic = wire::Graphic::GreenMgb;
  char progress[20]{};
  char last[16]{};
  char best[16]{};
  char position[12]{};
  char finish[16]{};
};

struct Frame {
  Scene scene = Scene::Unavailable;
  wire::DisplayMode mode = wire::DisplayMode::None;
  char heading[24]{};
  char status[32]{};
  char clockLabel[16]{};
  char clock[20]{};
  bool simulated = false;
  bool showLights = false;
  bool green = false;
  bool paused = false;
  uint8_t redCount = 0;
  uint8_t redLit = 0;
  uint8_t pausePhase = 0;
  uint8_t laneCount = 0;
  Lane lanes[2]{};
};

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
  for (uint8_t i = 0; i < s.entryCount && i < 2; ++i)
    if (s.lanes[i].lane == lane) return &s.lanes[i];
  return nullptr;
}

// Pure read-only projection for the graphical S5 auxiliary. It accepts only
// the already validated health view; it owns no race state and never infers
// racer names, winners, or V21 predecessor gaps from unrelated fields.
inline Frame makeFrame(const health::View& view, uint32_t pausedElapsedMs = 0) {
  Frame f{};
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

  const bool ready = s.lifecycle == wire::DisplayLifecycle::Ready;
  if (f.mode == wire::DisplayMode::Laps) {
    std::snprintf(f.clockLabel, sizeof f.clockLabel, "ELAPSED");
    if (fresh && !ready) formatClock(s.elapsedUs, f.clock, sizeof f.clock);
    f.laneCount = ready ? (s.proposedLanes ? s.proposedLanes : 2) : s.entryCount;
  } else if (f.mode == wire::DisplayMode::Timed) {
    std::snprintf(f.clockLabel, sizeof f.clockLabel, "%s",
                  ready ? "TARGET TIME" : (s.flags & wire::DurationExpired) ? "OVERTIME" : "TIME LEFT");
    if (ready) formatClock(static_cast<uint64_t>(s.proposalMinutes) * 60000000ULL,
                           f.clock, sizeof f.clock);
    else if (fresh) formatClock((s.flags & wire::DurationExpired) ? s.overtimeUs : s.remainingUs,
                                f.clock, sizeof f.clock);
    f.laneCount = ready ? (s.proposedLanes ? s.proposedLanes : 2) : s.entryCount;
  } else {
    std::snprintf(f.clockLabel, sizeof f.clockLabel, "ELAPSED");
    if (fresh && !ready) formatClock(s.elapsedUs, f.clock, sizeof f.clock);
    f.laneCount = ready ? (s.proposedLanes ? s.proposedLanes : 2) : s.entryCount;
  }
  if (f.laneCount > 2) f.laneCount = 2;

  const uint32_t target = ready ? s.proposalLaps : s.activeLaps;
  for (uint8_t i = 0; i < f.laneCount; ++i) {
    auto& row = f.lanes[i];
    const uint8_t laneId = static_cast<uint8_t>(i + 1);
    row.graphic = laneId == 1 ? wire::Graphic::GreenMgb : wire::Graphic::RedEtype;
    row.present = true;
    const auto* lane = ready ? nullptr : findLane(s, laneId);
    if (lane) row.graphic = s.graphics[laneId - 1];
    const uint32_t laps = lane ? lane->laps : 0;
    if (f.mode == wire::DisplayMode::Laps) {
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

  // Countdown lamps are copied from a fresh Core snapshot. GO is shown only
  // when the conservative clock interval proves scheduled goUs has passed;
  // packet arrival never becomes a timing authority.
  if (fresh && (s.phase == wire::Phase::Countdown ||
                s.phase == wire::Phase::ResumeCountdown || s.phase == wire::Phase::Go)) {
    f.showLights = true;
    f.redCount = s.redCount;
    f.redLit = s.redLit;
    if (s.phase == wire::Phase::Go) {
      if (!s.goUs) {
        std::snprintf(f.status, sizeof f.status, "SYNCING START");
      } else if (view.coreNow.lower < s.goUs) {
        std::snprintf(f.status, sizeof f.status, "%s",
                      view.coreNow.upper >= s.goUs ? "SYNCING GO" : "GO SCHEDULED");
      } else if (s.phaseUntilUs && view.coreNow.upper < s.phaseUntilUs) {
        f.green = true;
        std::snprintf(f.status, sizeof f.status, "GO!");
      }
    }
  }
  if (f.paused) {
    f.showLights = true;
    f.redCount = 5;
    f.redLit = 0;
  }
  return f;
}

}  // namespace pp::taster_link::presentation

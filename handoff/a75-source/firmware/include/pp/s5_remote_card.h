#pragma once
#include "taster_link_racing_view.h"

namespace pp::taster_link {
inline RacingCard remoteCard(const health::View& view) {
  RacingCard card{};
  if (renderRacingCard(view, card)) return card;
  card.title = "P&P auxiliary";
  if (!view.hasSnapshot) {
    card.status = "Pairing unavailable";
    return card;
  }
  using namespace wire;
  const auto& s = view.snapshot;
  if (view.state != health::State::Fresh || !validDisplay(s)) {
    card.status = "Link stale";
    return card;
  }
  if (s.flags & IntegrityFault) {
    card.status = "Timing fault";
    return card;
  }
  const auto mode = s.lifecycle == DisplayLifecycle::Ready ? s.proposalMode : s.activeMode;
  switch (mode) {
    case DisplayMode::Laps: card.title = "Laps"; break;
    case DisplayMode::Timed: card.title = "Endurance"; break;
    case DisplayMode::Practice: card.title = "Practice"; break;
    default: card.status = "Waiting for Core"; return card;
  }
  constexpr const char* states[] = {"Ready", "Starting", "Racing", "Paused",
                                    "Restarting", "Finished", "Fault"};
  card.status = states[static_cast<unsigned>(s.lifecycle)];
  if (s.lifecycle != DisplayLifecycle::Ready && s.lifecycle != DisplayLifecycle::Faulted)
    std::snprintf(card.time, sizeof card.time, "Elapsed %llu.%03llu s",
                  static_cast<unsigned long long>(s.elapsedUs / 1000000),
                  static_cast<unsigned long long>(s.elapsedUs / 1000 % 1000));
  if (s.flags & Simulated) std::snprintf(card.detail, sizeof card.detail, "Simulated");
  return card;
}
}

#pragma once

#include "race_control.h"
#include "race_engine.h"
#include "noticeboard.h"
#include "system_time.h"

namespace pp {

class Controller final {
public:
  Controller(Bus& bus, Bus::Endpoint controlEndpoint, Bus::Endpoint engineEndpoint,
             HistoryStore& history, TrackRecordStore& records, DetectorProvider& detectors,
             TrackConfigurationPersistence& track, RacerSelectionPersistence* persistence,
             MugCatalog* catalogue, ActiveDetailStore* details)
      : control(bus, controlEndpoint, session, &history, &records, &detectors, &track,
                persistence, catalogue),
        engine(bus, engineEndpoint, session, &history, &records, details),
        noticeboard(control, engine, session), output{bus.attach(Role::Output)} {}

  ActiveSessionDefinition session;
  RaceControlModule control;
  RaceEngineModule engine;
  Noticeboard noticeboard;
  OutputModule output;
};

// Keep authoritative time boundaries ahead of detector sampling on both roles.
inline void advanceController(RaceControlModule& control, InputModule& input,
                              RaceEngineModule& engine) {
  control.tick(systemTime());
  input.tick(systemTime());
  engine.tick();
}

template<class ServiceFixture>
inline void advanceController(RaceControlModule& control, InputModule& input,
                              RaceEngineModule& engine, ServiceFixture serviceFixture) {
  const auto before=control.sessionExitRevision();
  control.tick(systemTime());
  serviceFixture(before!=control.sessionExitRevision());
  input.tick(systemTime());
  engine.tick();
}

inline bool acceptSimulatedPassage(RaceControlModule& control, InputModule& input,
                                  uint8_t lane, Time now, Time& release) {
  if (lane < 1 || lane > 2 || release) return false;
  const auto mode = control.mode();
  const bool racing=control.state()==SessionLifecycle::Racing;
  bool admitted=racing && control.simulatedSessionActive() &&
    (mode==SessionMode::LapRace || mode==SessionMode::Endurance || mode==SessionMode::OpenPractice);
#if defined(PP_TIMED_STAGE_ENGINEERING) && defined(PP_DRAG_ENGINEERING)
  const auto* setup=control.proposedRaceSetup();
  if (control.state()==SessionLifecycle::Ready && setup && setup->mode==SessionMode::Drag)
    admitted=lane==1 && control.simulatedSessionArmed();
  if (RaceControlModule::engineeringMode(mode) && control.simulatedSessionActive())
    admitted=racing || control.state()==SessionLifecycle::Starting;
#endif
  if (!admitted) return false;
  if (lane == 1) input.setSimulatedSource(true);
  else input.setSimulatedSourceB(true);
  release = now + 150000;
  return true;
}

inline void releaseSimulatedPassages(InputModule& input, Time now, Time& a, Time& b) {
  if (a && now >= a) { input.setSimulatedSource(false); a = 0; }
  if (b && now >= b) { input.setSimulatedSourceB(false); b = 0; }
}

inline void cancelSimulatedPassages(InputModule& input, Time& a, Time& b) {
  input.setSimulatedSource(false);
  input.setSimulatedSourceB(false);
  a=b=0;
}

}  // namespace pp

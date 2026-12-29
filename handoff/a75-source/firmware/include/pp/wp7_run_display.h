#pragma once
#if defined(PP_TIMED_STAGE_ENGINEERING) && defined(PP_DRAG_ENGINEERING)
#include <algorithm>
#include "taster_surface.h"
#include <cstdio>

namespace pp {
enum class RunInk { Text, Muted, Amber, Green, Red, Off };

// 800 x 480 Integrated Display. The caller paints immediately. Only Core
// advances phases, times and split holds. No touch or command callbacks.
template<class Text, class Lamp>
void paintRunDisplay(const TasterSnapshot& sample, Text text, Lamp lamp) {
  using Ink=RunInk;
  const auto& s=sample.state;
  const auto& p=sample.proposal;
  const bool setup=s.lifecycle==SessionLifecycle::Ready;
  const auto mode=setup?p.mode:s.sessionMode;
  if (!RaceControlModule::engineeringMode(mode)) return;
  const bool drag=mode==SessionMode::Drag;
  const bool fault=s.raceIntegrityFaulted || s.lifecycle==SessionLifecycle::Faulted;
  const bool armed=setup?p.simulatedSession:s.simulatedSession;
  const bool active=!setup && !fault;
  const bool red=active && drag && s.red;
  const bool held=active && !drag && s.lifecycle==SessionLifecycle::Racing &&
                  s.splitHeld && s.splits && !s.resultSealed && !s.warning && !s.dnf;
  const unsigned mug=setup?p.entries[0].mugId:(s.entryCount?s.entries[0].mugId:0);
  char line[80]{};
  char racer[20]="MUG -";
  if (mug) std::snprintf(racer,sizeof racer,"MUG %u",mug);
  if (drag) std::snprintf(line,sizeof line,"SPORTSMAN  /  %s",racer);
  else std::snprintf(line,sizeof line,"LOOP  /  STAGE %u  /  %s  /  ATTEMPT %u",
                     unsigned(p.stageSlot.stage),racer,unsigned(p.stageSlot.attempt));
  text(400,16,line,false,Ink::Text);
  text(400,435,armed?"SIMULATED  /  RACE DIRECTOR CONTROL":"RACE DIRECTOR CONTROL",false,Ink::Muted);

  if (drag) {
    constexpr const char* labels[]={"PRE-STAGE","STAGE","AMBER 1","AMBER 2","AMBER 3","GREEN","RED"};
    for(int i=0;i<7;++i) {
      Ink ink=Ink::Off;
      if (!fault && setup && armed && i==1 && s.staging==DetectorProvider::Staging::RollBack)
        ink=Ink::Amber;
      if (active && red && i==6) ink=Ink::Red;
      if (active && !red && i==5 && s.light==DragLight::Green) ink=Ink::Green;
      if (active && !red && i>=2 && i<=4 &&
          (s.light==DragLight::AllAmber || int(s.light)==i-1)) ink=Ink::Amber;
      text(90,70+49*i,labels[i],false,ink==Ink::Off?Ink::Muted:Ink::Text);
      lamp(195,82+49*i,16,ink);
    }
  } else {
    for(int i=0;i<5;++i)
      lamp(260+70*i,93,22,!active?Ink::Off:s.startLightsGreen?Ink::Green:
           i<s.redLightsLit?Ink::Red:Ink::Off);
  }

  const int x=drag?510:400;
  const bool waiting=setup && !armed;
  const char* status=fault?"TIMING FAULT":waiting?"AWAIT SIMULATOR ARM":
    setup && drag && s.staging==DetectorProvider::Staging::Approach?"MOVE FORWARD TO STAGE":
    setup && drag && s.staging==DetectorProvider::Staging::RollBack?"ROLL BACK":
    setup?(sample.readiness==StartReadiness::Ready?"READY":"NOT READY"):
    red?"RED LIGHT":s.dnf?"DNF":s.warning?"FALSE START":
    s.resultSealed?"FINISHED":s.lifecycle==SessionLifecycle::Finished?"SETTLING":
    s.lifecycle==SessionLifecycle::Paused?"PAUSED":held?"LATEST SPLIT":
    s.launched?"RUNNING":s.lifecycle==SessionLifecycle::Starting?"START SEQUENCE":
    drag?(s.light==DragLight::Green?"GO":"STAGING"):"GO / ARMED";
  text(x,143,status,true,fault||red||(active&&(s.warning||s.dnf))?Ink::Red:Ink::Amber);
  if (fault || waiting) return;
  if (drag) {
    if (!active || !s.launched) return;
    std::snprintf(line,sizeof line,"ET %.2f s",double(s.raceElapsed)/1e6);
    text(x,226,line,!red,Ink::Text);
    std::snprintf(line,sizeof line,"REACTION %+.2f s",double(s.reactionUs)/1e6);
    text(x,300,line,false,Ink::Text);
    return;
  }
  if (active && (s.dnf || s.warning)) return;
  const bool precise=held || (active && s.resultSealed);
  const Time us=setup?0:held?s.lastSplitUs:s.raceElapsed;
  const auto ticks=static_cast<unsigned long long>(us/10000+(precise && us%10000>=5000));
  if (precise) std::snprintf(line,sizeof line,"%02llu:%02llu.%02llu",ticks/6000,ticks/100%60,ticks%100);
  else std::snprintf(line,sizeof line,"%02llu:%02llu",ticks/6000,ticks/100%60);
  text(x,214,line,true,Ink::Text);
  std::snprintf(line,sizeof line,"LAP %u / %u",setup?0u:unsigned(s.splits),unsigned(s.lapTarget));
  text(x,284,line,false,Ink::Text);
  if (active && s.resultSealed) {
    std::snprintf(line,sizeof line,"PENALTY %.2f s    ADJUSTED %.2f s",
                  double(s.penaltyUs)/1e6,double(s.adjustedUs)/1e6);
    text(x,345,line,false,Ink::Text);
  }
}
} // namespace pp
#endif

#define PP_TIMED_STAGE_ENGINEERING 1
#define PP_DRAG_ENGINEERING 1
#include "engineering_rig.h"
#include <array>
#include "pp/wp7_run_display.h"
#include <string>
#include <vector>
#include "pp/taster_link_racing_view.h"
#include "pp/taster_link_display_projection.h"
#include "pp/taster_link_wire.h"

namespace w=pp::taster_link::wire;
struct ReadOnly : TasterAuthority {
  TasterSnapshot data{};
  TasterSnapshot snapshot() const override { return data; }
  bool submitSetup(uint32_t,SessionMode,uint32_t,uint16_t,LapFinishBehaviour,uint32_t) override { assert(false); return false; }
  bool submitOperation(uint32_t,SessionOperation,bool) override { assert(false); return false; }
  bool submitStart(uint32_t) override { assert(false); return false; }
  bool result(uint32_t,RequestResult&,RequestRejection&) const override { return false; }
};

struct Frame {
  std::string labels;
  std::vector<RunInk> lamps;
  explicit Frame(const TasterSnapshot& sample) {
    paintRunDisplay(sample,[&](int x,int y,const char* label,bool large,RunInk){
      assert(x>0 && x<800 && y>=0 && y+(large?40:24)<=480);
      labels+=label;
      labels+='|';
    },[&](int x,int y,int radius,RunInk color){
      assert(x>=radius && x+radius<800 && y>=radius && y+radius<480);
      lamps.push_back(color);
    });
  }
  bool has(const char* text) const { return labels.find(text)!=std::string::npos; }
};

static void checkPanel() {
  TasterSnapshot sample{};
  auto& s=sample.state;
  auto& p=sample.proposal;
  p.mode=SessionMode::Drag;
  p.entries[0].mugId=7;
  s.staging=DetectorProvider::Staging::Ready;
  assert(Frame(sample).has("AWAIT SIMULATOR ARM"));
  p.simulatedSession=true;
  s.staging=DetectorProvider::Staging::RollBack;
  Frame stage(sample);
  assert(stage.has("ROLL BACK") && stage.lamps.size()==7);
  assert(stage.lamps[0]==RunInk::Off && stage.lamps[1]==RunInk::Amber);
  s.lifecycle=SessionLifecycle::Starting;
  s.sessionMode=p.mode;
  s.simulatedSession=true;
  s.light=DragLight::Amber2;
  Frame tree(sample);
  assert(tree.lamps[3]==RunInk::Amber && tree.lamps[1]==RunInk::Off);
  assert(!tree.has("ET ") && !tree.has("REACTION"));
  s.lifecycle=SessionLifecycle::Racing;
  s.light=DragLight::Green;
  assert(Frame(sample).has("GO|") && Frame(sample).lamps[5]==RunInk::Green);
  s.launched=true;
  s.reactionUs=231414;
  s.raceElapsed=1329067;
  assert(Frame(sample).has("REACTION +0.23 s") && Frame(sample).has("ET 1.33 s"));
  p.mode=s.sessionMode=SessionMode::TimedStage;
  s.splits=2; s.lapTarget=3; s.lastSplitUs=1750000;
  s.raceElapsed=67500000; s.splitHeld=true;
  Frame split(sample);
  assert(split.lamps.size()==5 && split.has("LATEST SPLIT") && split.has("00:01.75"));
  assert(split.has("LAP 2 / 3"));
  s.splitHeld=false;
  assert(Frame(sample).has("01:07|"));
  s.warning=true;
  assert(Frame(sample).has("FALSE START") && !Frame(sample).has("01:07"));
  s.warning=false;
  s.splitHeld=true; s.resultSealed=true; s.dnf=true;
  assert(Frame(sample).has("DNF") && !Frame(sample).has("ADJUSTED"));
  s.dnf=false;
  assert(Frame(sample).has("01:07.50") && !Frame(sample).has("LATEST SPLIT"));
  s.raceIntegrityFaulted=true;
  assert(Frame(sample).has("TIMING FAULT") && !Frame(sample).has("01:07"));
  p.mode=s.sessionMode=SessionMode::LapRace;
  assert(Frame(sample).labels.empty());
}

int main() {
  checkPanel();
  using namespace pp::taster_link;
  {
    ReadOnly panel;
    panel.data.proposal.mode=SessionMode::OpenPractice;
    panel.data.readiness=StartReadiness::Ready;
    TasterSurfaceModel ui(panel);
    ui.sync();
    assert(ui.auxiliaryOnly() && !ui.startEnabled() && !ui.start() && !ui.abandon());
    ui.toggleMode();
    assert(!ui.adjustPreview(1));
    panel.data.proposal.mode=SessionMode::LapRace;
    ui.sync();
    assert(!ui.auxiliaryOnly() && ui.startEnabled());
  }
  for (bool drag : {false,true}) {
    Rig r;
    ReadOnly panel;
    if (drag) {
      r.cross(second);
      r.clear();
    } else {
      r.setup.mode=SessionMode::TimedStage;
      r.setup.falseStartCapability=true;
      r.setup.falseStartPolicy=1;
      r.setup.lapTarget=1;
    }
    panel.data.proposal=r.setup;
    panel.data.readiness=StartReadiness::Ready;
    TasterSurfaceModel ui(panel);
    ui.sync();
    assert(ui.auxiliaryOnly() && !ui.startEnabled() && !ui.start() && !ui.abandon());
    ui.toggleMode(); ui.adjust(1);
    assert(!ui.adjustPreview(1));
    r.start();
    const Time go=r.c.control.scheduledGo();
    r.cross(drag ? go-80000 : go+second);
    r.clear();
    r.cross(drag ? go+6630000 : go+8*second,drag?1:0);
    r.clear();
    auto& sample=panel.data;
    sample.state=r.c.noticeboard.current();
    Frame shown(sample);
    assert(shown.has("MUG 1"));
    if (drag) {
      assert(shown.has("RED LIGHT") && shown.lamps[6]==RunInk::Red);
      assert(shown.has("REACTION -0.08 s") && shown.has("ET 6.71 s"));
    } else assert(shown.has("FINISHED") && shown.has("00:07.00"));
    sample.proposalRevision=sample.state.proposalRevision;
    Context context{{12,34},5,9,42,sample.proposalRevision,Lifecycle::Finished,true};
    w::DisplaySnapshot view{}, decoded{};
    std::array<std::array<char,w::LabelSize>,2> racerNames{};
    std::strcpy(racerNames[0].data(),"Test Racer");
    assert(w::projectDisplay(sample,nullptr,0,context,clockUs,view,nullptr,nullptr,0,&racerNames));
    assert(!view.tasterAllowed);
    uint8_t bytes[w::DisplayPayloadSize]{};
    assert(w::encodeDisplay(view,bytes,sizeof(bytes)));
    assert(w::decodeDisplay(context.session,bytes,sizeof(bytes),decoded));
    assert(!std::strcmp(decoded.lanes[0].racerName.data(),"Test Racer"));
    uint8_t legacy[w::LegacyDisplayPayloadSize]{};
    assert(w::encodeDisplayLegacy(view,legacy,sizeof(legacy)));
    w::DisplaySnapshot legacyDecoded{};
    assert(w::decodeDisplayLegacy(context.session,legacy,sizeof(legacy),legacyDecoded));
    assert(!legacyDecoded.lanes[0].racerName[0]);
    assert(legacyDecoded.auxiliaryScreenCount==1 && legacyDecoded.auxiliaryFields[0]==15);
    if (drag) {
      assert(decoded.activeMode==w::DisplayMode::Drag && decoded.red);
      assert(decoded.reactionMagnitudeUs==80000 && decoded.elapsedUs==6710000);
    } else {
      assert(decoded.activeMode==w::DisplayMode::TimedStage && decoded.splits==1);
      assert(decoded.lastSplitUs==7000000 && decoded.adjustedUs==7000000);
    }
    // Feed the actual decoded result through a synchronised client.
    health::Client client;
    const auto t=clockUs-2200;
    assert(client.open(context.session,t));
    RacingCard card{};
    assert(!renderRacingCard(client.view(t),card));
    w::Ping ping{};
    assert(client.startPing(t,ping));
    assert(client.acceptPong(context.session,{ping.token,t,t+1000,t+1200},clockUs));
    assert(client.acceptSnapshot(decoded,clockUs));
    assert(renderRacingCard(client.view(clockUs),card));
    assert(strstr(card.title,"simulated"));
    assert(!strcmp(card.status,drag?"Red light":"Finished"));
    assert(!strcmp(card.time,drag?"ET 6.710 s":"Adjusted 7.000 s"));
    assert(strstr(card.detail,drag?"Reaction -0.080 s":"Last 7.000 s"));
    assert(!client.beginTouch(clockUs));
    if(drag) {
      auto active=decoded;
      active.lifecycle=w::DisplayLifecycle::Racing;
      active.flags=w::Simulated;
      active.red=active.launched=false;
      active.light=5;
      active.phase=w::Phase::None;
      active.phaseUntilUs=clockUs+10000;
      assert(client.acceptSnapshot(active,clockUs));
      assert(renderRacingCard(client.view(clockUs),card) && !strcmp(card.status,"GO"));
      assert(renderRacingCard(client.view(clockUs+10000),card) && strcmp(card.status,"GO"));
    }
    assert(renderRacingCard(client.view(clockUs+second),card));
    assert(!strcmp(card.status,"Link stale") && !card.time[0] && !card.detail[0]);
    assert(!renderRacingCard(health::View{},card) && !card.status[0]);
    bytes[329]=0; // zero the factory screen field mask in the new config extension
    assert(!w::decodeDisplay(context.session,bytes,sizeof(bytes),decoded));
    view.tasterAllowed=true;
    assert(!w::validDisplay(view));
  }
  {
    Rig r;
    r.cross(second);
    r.clear();
    r.start();
    r.step(r.c.control.scheduledGo()+10000);
    TasterSnapshot sample{};
    sample.state=r.c.noticeboard.current();
    Frame shown(sample);
    assert(shown.has("MUG 1"));
    assert(shown.has("GO|") && shown.lamps[5]==RunInk::Green);
    sample.proposal=r.setup;
    sample.proposalRevision=sample.state.proposalRevision;
    Context context{{12,34},5,9,42,sample.proposalRevision,Lifecycle::Racing,true};
    health::View live{};
    live.hasSnapshot=true;
    live.state=health::State::Fresh;
    live.coreNow.upper=clockUs;
    assert(w::projectDisplay(sample,nullptr,0,context,clockUs,live.snapshot));
    RacingCard card{};
    assert(renderRacingCard(live,card) && !strcmp(card.status,"GO"));
    live.coreNow.upper=live.snapshot.phaseUntilUs;
    assert(renderRacingCard(live,card) && strcmp(card.status,"GO"));
    live.snapshot.lifecycle=w::DisplayLifecycle::Faulted;
    assert(renderRacingCard(live,card) && !strcmp(card.status,"Timing fault"));
    live.snapshot.activeMode=live.snapshot.proposalMode=w::DisplayMode::Laps;
    assert(!renderRacingCard(live,card) && !card.title[0]);
  }
  puts("Read-only auxiliary display PASS");
}

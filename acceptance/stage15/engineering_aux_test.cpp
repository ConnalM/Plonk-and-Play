#define PP_TIMED_STAGE_ENGINEERING 1
#define PP_DRAG_ENGINEERING 1
#include "engineering_rig.h"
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

int main() {
  using namespace pp::taster_link;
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
    sample.proposalRevision=sample.state.proposalRevision;
    Context context{{12,34},5,9,42,sample.proposalRevision,Lifecycle::Finished,true};
    w::DisplaySnapshot view{}, decoded{};
    assert(w::projectDisplay(sample,nullptr,0,context,clockUs,view));
    assert(!view.tasterAllowed);
    uint8_t bytes[w::DisplayPayloadSize]{};
    assert(w::encodeDisplay(view,bytes,sizeof(bytes)));
    assert(w::decodeDisplay(context.session,bytes,sizeof(bytes),decoded));
    if (drag) {
      assert(decoded.activeMode==w::DisplayMode::Drag && decoded.red);
      assert(decoded.reactionMagnitudeUs==80000 && decoded.elapsedUs==6710000);
    } else {
      assert(decoded.activeMode==w::DisplayMode::TimedStage && decoded.splits==1);
      assert(decoded.lastSplitUs==7000000 && decoded.adjustedUs==7000000);
    }
    bytes[322]=1;
    assert(!w::decodeDisplay(context.session,bytes,sizeof(bytes),decoded));
    view.tasterAllowed=true;
    assert(!w::validDisplay(view));
  }
  puts("Read-only auxiliary display PASS");
}

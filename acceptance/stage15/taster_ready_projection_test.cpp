#include "pp/taster_link_display_projection.h"
#include <cassert>
#include <cstring>

namespace w=pp::taster_link::wire;
namespace p=pp::taster_link::presentation;

static pp::TasterSnapshot readySample() {
  pp::TasterSnapshot sample{};
  sample.proposalRevision=9;
  sample.state.proposalRevision=9;
  sample.state.lifecycle=pp::SessionLifecycle::Ready;
  sample.state.sessionMode=pp::SessionMode::LapRace;
  sample.proposal.mode=pp::SessionMode::LapRace;
  sample.proposal.activeLanes=2;
  sample.proposal.lapTarget=10;
  sample.readiness=pp::StartReadiness::Ready;
  return sample;
}

int main() {
  static_assert(w::DisplayPayloadSize==410);
  static_assert(w::LegacyDisplayPayloadSize==322);
  pp::Context context{{7,11},3,5,13,9,pp::Lifecycle::Ready,true};
  auto sample=readySample();
  sample.proposal.entries[0].startFinish.lane=2;
  std::strcpy(sample.proposal.entries[0].mugName,"Alice");
  sample.proposal.entries[1].startFinish.lane=1;
  std::strcpy(sample.proposal.entries[1].mugName,"Bob");
  w::DisplaySnapshot display{};
  assert(w::projectDisplay(sample,nullptr,0,context,1000,display));
  assert(display.entryCount==0 && display.lanes[0].lane==1 &&
         !std::strcmp(display.lanes[0].racerName.data(),"Bob"));
  assert(display.lanes[1].lane==2 &&
         !std::strcmp(display.lanes[1].racerName.data(),"Alice"));

  uint8_t full[w::DisplayPayloadSize]{};
  assert(w::encodeDisplayPayload(display,full,sizeof full,true));
  w::DisplaySnapshot decoded{};
  assert(w::decodeDisplayPayload(context.session,full,sizeof full,decoded,true));
  assert(!std::strcmp(decoded.lanes[0].racerName.data(),"Bob"));
  uint8_t legacy[w::LegacyDisplayPayloadSize]{};
  assert(w::encodeDisplayLegacy(display,legacy,sizeof legacy));
  w::DisplaySnapshot oldPeer{};
  assert(w::decodeDisplayPayload(context.session,legacy,sizeof legacy,oldPeer,false));
  assert(w::emptyLane(oldPeer.lanes[0]) && w::emptyLane(oldPeer.lanes[1]));

  sample=readySample();
  assert(w::projectDisplay(sample,nullptr,0,context,1001,display));
  assert(w::emptyLane(display.lanes[0]) && w::emptyLane(display.lanes[1]));

  sample=readySample();
  sample.proposal.activeLanes=1;
  sample.proposal.entries[0].startFinish.lane=2;
  std::strcpy(sample.proposal.entries[0].mugName,"Solo");
  assert(w::projectDisplay(sample,nullptr,0,context,1002,display));
  assert(display.proposedLanes==1 && w::emptyLane(display.lanes[0]));
  assert(display.lanes[1].lane==2 && !std::strcmp(display.lanes[1].racerName.data(),"Solo"));

  pp::taster_link::health::View view{};
  view.hasSnapshot=true;
  view.state=pp::taster_link::health::State::Fresh;
  view.snapshot=display;
  const auto frame=p::makeFrame(view);
  assert(frame.laneCount==1 && !std::strcmp(frame.lanes[0].label,"LANE 2"));
  assert(!std::strcmp(frame.lanes[0].racer,"Solo"));
  return 0;
}

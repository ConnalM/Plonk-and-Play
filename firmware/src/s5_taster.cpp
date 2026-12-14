#if defined(PP_S5_LINK_CHECK)
#include "pp/s4_production_role_guard.h"
#if !defined(PP_S4_PRODUCTION_TASTER) || !defined(PP_DRAG_ENGINEERING) || !defined(PP_TIMED_STAGE_ENGINEERING)
#error "S5 display requires the guarded Taster role and schema 2"
#endif
#include "pp/taster_link_startup_taster_esp.h"
#include "pp/s5_protected_store_esp.h"
#include "pp/s5_remote_card.h"
#define PP_S5_TASTER_PANEL 1
#include "pp/board_display_esp32s3.h"

namespace {
pp::Esp32S3BoardDisplay panel;
auto& linkOwner() {
  return pp::taster_link::startup::TasterRuntime::bootInstance(
      pp::s5::entropyReady, pp::s5::localBoot().port);
}
}

void setup() {
  pp::s5::startLink(linkOwner());
  panel.begin();
}

void loop() {
  auto& role = linkOwner();
  role.poll({});
  const auto card = pp::taster_link::remoteCard(role.view());
  static pp::taster_link::RacingCard previous{};
  if (strcmp(card.title, previous.title) || strcmp(card.status, previous.status) ||
      strcmp(card.time, previous.time) || strcmp(card.detail, previous.detail)) {
    panel.showRemote(card.title, card.status, card.time, card.detail);
    previous = card;
  }
  delay(10);
}
#endif

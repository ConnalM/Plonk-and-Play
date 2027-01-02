#if defined(PP_S5_DIRECT)
#include "pp/s4_production_role_guard.h"
#if !defined(PP_S4_PRODUCTION_TASTER) || !defined(PP_DRAG_ENGINEERING) || !defined(PP_TIMED_STAGE_ENGINEERING)
#error "S5 display requires the guarded Taster role and schema 2"
#endif
#include "pp/direct_display_esp.h"
#include "pp/direct_display_recovery.h"
#include "pp/s5_remote_card.h"
#include "pp/system_time.h"
#include <esp_wifi.h>
#include <TAMC_GT911.h>
#include <nvs.h>
#define PP_S5_TASTER_PANEL 1
#include "pp/board_display_esp32s3.h"
#include "pp/taster_graphical_renderer.h"

namespace {
using namespace pp::taster_link;
using namespace pp::taster_link::direct;
using namespace pp::taster_link::presentation;
constexpr char ssid[]="Plonk-and-Play";
pp::Esp32S3BoardDisplay panel;
Renderer graphicalRenderer(panel);
SequenceCursor auxiliarySequence;
TAMC_GT911 touch(19,20,17,18,800,480);
// Store only the radio locator. Treat read errors as faults, never as
// permission to select a replacement Core.
bool locator(Id& id, bool save) {
  nvs_handle_t handle{};
  auto err=nvs_open("pp-display",save?NVS_READWRITE:NVS_READONLY,&handle);
  if (err!=ESP_OK) return !save && err==ESP_ERR_NVS_NOT_FOUND;
  if (save) {
    err=nvs_set_blob(handle,"core",id.data(),id.size());
    if (err==ESP_OK) err=nvs_commit(handle);
  }
  Id value{};
  size_t length=value.size();
  if (err==ESP_OK) err=nvs_get_blob(handle,"core",value.data(),&length);
  nvs_close(handle);
  if (!save && err==ESP_ERR_NVS_NOT_FOUND) return true;
  if (err!=ESP_OK || length!=value.size() || !validId(value) || (save && value!=id))
    return false;
  id=value;
  return true;
}
direct::Client displayClient;
direct::Recovery displayRecovery;
direct::sr::Network liveNetwork{};
Choices choices;
Id saved{}, target{};
enum class Stage { Halt, Wait, Scan, Select, Join, Live, Recover };
Stage stage=Stage::Halt;
uint64_t until=0;
bool touchReady=false;
bool pausedLast=false;
uint32_t pausedSinceMs=0;
RacingCard previousRemote{};
bool havePreviousRemote=false;
int pending=-1;
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
uint64_t diagAt=0;
bool traceAssociated=false,traceIdentity=false,traceIp=false;
const char* traceName(ClientTraceKind kind) {
  switch(kind) {
    case ClientTraceKind::ConnectStart: return "tcp_connect_start";
    case ClientTraceKind::ConnectReady: return "tcp_connect_ready";
    case ClientTraceKind::ConnectError: return "tcp_connect_error";
    case ClientTraceKind::RequestComplete: return "request_complete";
    case ClientTraceKind::ReplyProgress: return "reply_progress";
    case ClientTraceKind::ReplyComplete: return "reply_complete";
    case ClientTraceKind::DecodeReject: return "decode_reject";
    case ClientTraceKind::ResponseAccepted: return "response_accepted";
    case ClientTraceKind::ResponseTimeout: return "response_timeout";
    case ClientTraceKind::SendError: return "send_error";
    case ClientTraceKind::ReceiveError: return "receive_error";
  }
  return "unknown";
}
void printLocator(const char* name,const Id& id) {
  Serial.printf("%s=%02X:%02X:%02X:%02X:%02X:%02X",name,id[0],id[1],id[2],id[3],id[4],id[5]);
}
void reportSelection(const Id& id,const char* source,uint64_t now) {
  Serial.printf("[AUXJOIN] t_us=%llu event=selection source=%s valid=%u ",
    (unsigned long long)now,source,validId(id)?1u:0u);
  printLocator("bssid",id);
  Serial.println();
}
void flushJoinTrace() {
  ClientTraceRecord record{};
  while(displayClient.takeTrace(record))
    Serial.printf("[AUXJOIN] t_us=%llu event=%s error=%d\n",
      (unsigned long long)record.atUs,traceName(record.kind),record.error);
}
void reportScanStart(int result,uint64_t now) {
  Serial.printf("[AUXSCAN] t_us=%llu phase=start result=%d hidden=0 ssid=%s ",(unsigned long long)now,result,ssid);
  printLocator("saved",saved);
  Serial.println();
}
void reportScanComplete(int rows,bool complete,uint32_t ssidMatches,uint32_t openMatches,
                        uint32_t invalidBssids,const Choices& result,bool savedMatch,
                        const char* reason,uint64_t now) {
  Serial.printf("[AUXSCAN] t_us=%llu phase=complete rows=%d complete=%u ssid_matches=%lu open_matches=%lu invalid_bssid=%lu candidates=%u saved_present=%u saved_match=%u reason=%s ",(unsigned long long)now,
    rows,complete?1u:0u,(unsigned long)ssidMatches,(unsigned long)openMatches,
    (unsigned long)invalidBssids,(unsigned)result.count,saved!=Id{}?1u:0u,savedMatch?1u:0u,reason);
  printLocator("saved",saved);
  if (result.count) { Serial.print(" candidates="); for (size_t i=0;i<result.count;++i) { if(i) Serial.print(","); Serial.printf("c%u",(unsigned)i); printLocator("",result.ids[i]); } }
  Serial.println();
}
void flushDiagnostics(uint64_t now) {
  if (now<diagAt) return;
  const auto d=displayClient.takeDiagnostics();
  if (d.clientConnectTimeout || d.clientResponseTimeout || d.clientSendClosed || d.clientSendError || d.clientReceiveClosed ||
      d.clientReceiveError || d.clientDecodeReject || d.clientResponseReceived || d.staleRecovery)
    Serial.printf("[AUXDIAG] t_us=%llu connect_timeout=%lu response_timeout=%lu send_closed=%lu send_error=%lu recv_closed=%lu recv_error=%lu decode=%lu responses=%lu stale_recovery=%lu\n",
      (unsigned long long)now,(unsigned long)d.clientConnectTimeout,(unsigned long)d.clientResponseTimeout,(unsigned long)d.clientSendClosed,(unsigned long)d.clientSendError,
      (unsigned long)d.clientReceiveClosed,(unsigned long)d.clientReceiveError,(unsigned long)d.clientDecodeReject,
      (unsigned long)d.clientResponseReceived,(unsigned long)d.staleRecovery);
  diagAt=now+5000000;
}
#endif

bool enforceLowLatencyStationPolicy(const char* boundary) {
  const esp_err_t setResult=esp_wifi_set_ps(WIFI_PS_NONE);
  wifi_ps_type_t actual{};
  const esp_err_t getResult=esp_wifi_get_ps(&actual);
  const bool ok=setResult==ESP_OK && getResult==ESP_OK && actual==WIFI_PS_NONE;
  Serial.printf("[WIFI] STA_POWER_SAVE policy=NONE boundary=%s set=%d get=%d actual=%d ok=%u\n",
                boundary ? boundary : "unknown",static_cast<int>(setResult),
                static_cast<int>(getResult),static_cast<int>(actual),ok?1u:0u);
  return ok;
}

void waitForScan(uint64_t now, const char* reason) {
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  Serial.printf("[AUXSTATE] t_us=%llu event=wait reason=%s from_stage=%u\n",
    (unsigned long long)now,reason,static_cast<unsigned>(stage));
#endif
  displayClient.stop();
  auxiliarySequence.reset();
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  traceAssociated=false; traceIdentity=false; traceIp=false;
  if (!strcmp(reason,"Link stale")) displayClient.noteStaleRecovery();
#endif
  WiFi.disconnect(false,false);
  stage=Stage::Wait;
  until=now+2000000;
  graphicalRenderer.invalidate();
  havePreviousRemote=false;
  panel.showRemote("P&P auxiliary",reason,"","");
}
void recoverDisplay(const direct::sr::Network& net,uint64_t now) {
  displayRecovery.begin(displayClient,net,now);
  stage=Stage::Recover;
  auxiliarySequence.reset();
  graphicalRenderer.invalidate();
  havePreviousRemote=false;
  panel.showRemote("P&P auxiliary","Link stale","","");
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  displayClient.noteStaleRecovery();
  Serial.printf("[AUXSTATE] t_us=%llu event=recover reason=Link stale\n",(unsigned long long)now);
#endif
}
void join(Id id,uint64_t now) {
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  Serial.printf("[AUXSTATE] t_us=%llu event=join ",(unsigned long long)now);printLocator("target",id);Serial.println();
#endif
  target=id;
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  traceAssociated=false; traceIdentity=false; traceIp=false;
  reportSelection(id,"selected",now);
#endif
  graphicalRenderer.invalidate();
  panel.showRemote("P&P auxiliary","Connecting","","");
  WiFi.begin(ssid,nullptr,0,target.data(),true);
  if (!enforceLowLatencyStationPolicy("join")) {
    stage=Stage::Halt;
    panel.showRemote("P&P auxiliary","Wi-Fi power policy failed","","");
    return;
  }
  stage=Stage::Join;
  until=now+10000000;
}
void discover(uint64_t now) {
  if (stage==Stage::Wait) {
    if (now<until) return;
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
    const int scanResult=WiFi.scanNetworks(true,false);
    reportScanStart(scanResult,now);
    if (scanResult!=WIFI_SCAN_RUNNING)
#else
    if (WiFi.scanNetworks(true,false)!=WIFI_SCAN_RUNNING)
#endif
      return waitForScan(now,"Scan unavailable");
    stage=Stage::Scan;
    until=now+15000000;
    return;
  }
  if (stage==Stage::Select) {
    if (now>=until) return waitForScan(now,"Refreshing list");
    if (!touchReady || !touch.read()) { pending=-2; return; }
    if (!touch.hasFreshSample()) return;
    if (!touch.touches) {
      if (pending>=0) join(choices.ids[pending],now);
      pending=-1;
      return;
    }
    const int y=touch.points[0].y;
    const int row=y<64?-1:(y-64)/48;
    if (touch.touches!=1 || row<0 || size_t(row)>=choices.count ||
        (pending!=-1 && pending!=row)) pending=-2;
    else pending=row;
    return;
  }
  const int rows=WiFi.scanComplete();
  if (rows==WIFI_SCAN_RUNNING && now<until) return;
  if (rows==WIFI_SCAN_RUNNING) esp_wifi_scan_stop();
  choices={};
  choices.incomplete=rows<0 || rows>64;
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  uint32_t ssidMatches=0, openMatches=0, invalidBssids=0;
  for (int i=0;i<rows && !choices.incomplete;++i) {
    if (WiFi.SSID(i)!=ssid) continue;
    ++ssidMatches;
    if (WiFi.encryptionType(i)!=WIFI_AUTH_OPEN) continue;
    ++openMatches;
    Id id{};
    if (auto* b=WiFi.BSSID(i)) memcpy(id.data(),b,id.size());
    if (!validId(id)) ++invalidBssids;
    choices.add(id);
  }
#else
  for (int i=0;i<rows && !choices.incomplete;++i) {
    if (WiFi.SSID(i)!=ssid || WiFi.encryptionType(i)!=WIFI_AUTH_OPEN) continue;
    Id id{};
    if (auto* b=WiFi.BSSID(i)) memcpy(id.data(),b,id.size());
    choices.add(id);
  }
#endif
  WiFi.scanDelete();
  const auto id=choices.automatic(saved);
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  const char* selectionSource=(saved!=Id{} && id==saved)?"saved":"single";
  reportSelection(id,selectionSource,now);
  const bool savedMatch=validId(id) && saved!=Id{} && id==saved;
  const char* reason=validId(id) ? (saved!=Id{} ? "saved_match" : "single_candidate") :
    (rows<0 || rows>64) ? "scan_incomplete" :
    !ssidMatches ? "ssid_not_found" : !openMatches ? "auth_rejected" :
    !choices.count ? "no_valid_bssid" : saved!=Id{} ? "saved_bssid_not_found" : "multiple_candidates";
  reportScanComplete(rows,rows>=0 && rows<=64,ssidMatches,openMatches,invalidBssids,choices,savedMatch,reason,now);
#endif
  if (validId(id)) return join(id,now);
  if (saved!=Id{}) return waitForScan(now,"Saved Core unavailable");
  if (choices.incomplete || !choices.count) return waitForScan(now,"Searching for Core");
  stage=Stage::Select;
  pending=-1;
  until=now+20000000;
  panel.showChoices(choices);
}
void service(uint64_t now) {
  if (stage==Stage::Halt) return;
  if (stage!=Stage::Join && stage!=Stage::Live && stage!=Stage::Recover) return discover(now);
  wifi_ap_record_t ap{};
  if (WiFi.status()!=WL_CONNECTED || esp_wifi_sta_get_ap_info(&ap)!=ESP_OK) {
    if (stage!=Stage::Join || now>=until) waitForScan(now,"Core disconnected");
    return;
  }
  Id connected{};
  memcpy(connected.data(),ap.bssid,connected.size());
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  if (!traceAssociated) {
    Serial.printf("[AUXJOIN] t_us=%llu event=associated status=%d ",(unsigned long long)now,static_cast<int>(WiFi.status()));
    printLocator("bssid",connected);
    Serial.println();
    traceAssociated=true;
  }
#endif
  const bool identityMatches=matchesAccessPoint(target,connected,
    !strcmp(reinterpret_cast<const char*>(ap.ssid),ssid),ap.authmode==WIFI_AUTH_OPEN);
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  if (!identityMatches) {
    Serial.printf("[AUXJOIN] t_us=%llu event=identity_rejected ",(unsigned long long)now);
    printLocator("target",target); Serial.print(" "); printLocator("connected",connected); Serial.println();
  } else if (!traceIdentity) {
    Serial.printf("[AUXJOIN] t_us=%llu event=identity_validated ",(unsigned long long)now);
    printLocator("bssid",connected); Serial.println();
    traceIdentity=true;
  }
#endif
  if (!identityMatches) return waitForScan(now,"Core mismatch");
  const auto net=network(false);
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  if (net.ready && !traceIp) {
    Serial.printf("[AUXJOIN] t_us=%llu event=ip_ready local=%lu core=%lu generation=%llu\n",
      (unsigned long long)now,(unsigned long)net.local,(unsigned long)net.core,
      (unsigned long long)net.generation);
    traceIp=true;
  }
#endif
  if (stage==Stage::Live && !liveNetwork.same(net)) return waitForScan(now,"Core disconnected");
  if (stage==Stage::Recover) {
    if (!displayRecovery.poll(displayClient,net,now)) return waitForScan(now,"Core unavailable");
  } else {
    displayClient.poll(net,now);
  }
  const auto view=displayClient.view(pp::systemTime());
  if (!view.hasSnapshot || view.state!=health::State::Fresh) {
    if (stage==Stage::Live) {
      recoverDisplay(net,now);
    } else if (stage==Stage::Join && now>=until) {
      waitForScan(now,view.state==health::State::Synchronising?"Synchronising":"Link stale");
    }
    return;
  }
  if (stage!=Stage::Live) {
    if (saved==Id{}) {
      if (!locator(target,true)) {
        displayClient.stop(); stage=Stage::Halt;
        panel.showRemote("P&P auxiliary","Cannot save Core","","");
        return;
      }
      saved=target;
    }
    liveNetwork=net;
    stage=Stage::Live;
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
    Serial.printf("[AUXSTATE] t_us=%llu event=live ",(unsigned long long)now);printLocator("target",target);Serial.println();
#endif
  }
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  if (now>=diagAt) {
    const auto d=displayClient.takeDiagnostics();
    if (d.clientConnectTimeout || d.clientResponseTimeout || d.clientSendClosed || d.clientSendError || d.clientReceiveClosed ||
        d.clientReceiveError || d.clientDecodeReject || d.clientResponseReceived || d.staleRecovery)
      Serial.printf("[AUXDIAG] t_us=%llu connect_timeout=%lu response_timeout=%lu send_closed=%lu send_error=%lu recv_closed=%lu recv_error=%lu decode=%lu responses=%lu stale_recovery=%lu\n",
        (unsigned long long)now,(unsigned long)d.clientConnectTimeout,(unsigned long)d.clientResponseTimeout,(unsigned long)d.clientSendClosed,(unsigned long)d.clientSendError,
        (unsigned long)d.clientReceiveClosed,(unsigned long)d.clientReceiveError,(unsigned long)d.clientDecodeReject,
        (unsigned long)d.clientResponseReceived,(unsigned long)d.staleRecovery);
    diagAt=now+5000000;
  }
#endif
  if (view.snapshot.lifecycle==wire::DisplayLifecycle::Paused && !pausedLast) {
    pausedLast=true;
    pausedSinceMs=millis();
  } else if (view.snapshot.lifecycle!=wire::DisplayLifecycle::Paused) {
    pausedLast=false;
  }
  const auto selected=auxiliarySequence.update(view,now/1000ULL);
  const auto frame=makeConfiguredFrame(view,pausedLast?millis()-pausedSinceMs:0,selected);
  if (frame.scene==Scene::Unsupported) {
    graphicalRenderer.invalidate();
    const auto card=remoteCard(view);
    if (!havePreviousRemote || strcmp(card.title,previousRemote.title) ||
        strcmp(card.status,previousRemote.status) || strcmp(card.time,previousRemote.time) ||
        strcmp(card.detail,previousRemote.detail)) {
      panel.showRemote(card.title,card.status,card.time,card.detail);
      previousRemote=card;
      havePreviousRemote=true;
    }
  } else {
    havePreviousRemote=false;
    graphicalRenderer.draw(frame);
  }
}
}

void setup() {
  Serial.begin(115200);
  if (!panel.begin()) return;
  panel.showRemote("P&P auxiliary","Core unavailable","","");
  if (!locator(saved,false)) {
    panel.showRemote("P&P auxiliary","Core memory error","","");
    return;
  }
  Wire.begin(19,20);
  for (uint8_t addr : {0x5D,0x14}) {
    Wire.beginTransmission(addr);
    if (!Wire.endTransmission() && touch.begin(addr)) {
      touch.setRotation(ROTATION_INVERTED); touchReady=true; break;
    }
  }
  WiFi.persistent(false);
  WiFi.setAutoReconnect(false);
  if (!direct::watch(false) || !WiFi.mode(WIFI_STA)) return;
  if (!enforceLowLatencyStationPolicy("station_init")) {
    panel.showRemote("P&P auxiliary","Wi-Fi power policy failed","","");
    return;
  }
  waitForScan(pp::systemTime(),"Searching for Core");
}
void loop() {
  const auto now=pp::systemTime();
  service(now);
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  flushJoinTrace();
  flushDiagnostics(now);
#endif
  delay(10);
}
#endif

#if defined(PP_S5_DIRECT)
#include "pp/s4_production_role_guard.h"
#if !defined(PP_S4_PRODUCTION_TASTER) || !defined(PP_DRAG_ENGINEERING) || !defined(PP_TIMED_STAGE_ENGINEERING)
#error "S5 display requires the guarded Taster role and schema 2"
#endif
#if defined(PP_S5_TASTER_LOCATOR_MAINTENANCE)
#if !defined(PP_S5_DIRECT_DIAGNOSTICS)
#error "Locator maintenance requires the isolated S5 diagnostics build"
#endif
#include "pp/taster_locator_maintenance.h"
#include <cstdio>
#include <driver/uart.h>
#include <esp_mac.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <nvs.h>
#include <nvs_flash.h>

namespace {
using namespace pp::locator_maintenance;
constexpr Address TasterFactoryMac{0x3C, 0x84, 0x27, 0xFB, 0x4D, 0x84};
constexpr char Namespace[] = "pp-display";
constexpr char Key[] = "core";
constexpr uart_port_t Port = UART_NUM_0;

class LocatorStore {
public:
  ~LocatorStore() { closeWriter(); }

  Read read(Address& value) {
    nvs_handle_t reader;
    error = nvs_open(Namespace, NVS_READONLY, &reader);
    if (error == ESP_ERR_NVS_NOT_FOUND) return Read::Missing;
    if (error != ESP_OK) return Read::Error;
    std::size_t size = value.size();
    error = nvs_get_blob(reader, Key, value.data(), &size);
    nvs_close(reader);
    if (error == ESP_ERR_NVS_NOT_FOUND) return Read::Missing;
    if (error == ESP_OK && size != value.size()) error = ESP_ERR_NVS_INVALID_LENGTH;
    return error == ESP_OK ? Read::Found : Read::Error;
  }

  bool erase() {
    error = nvs_open(Namespace, NVS_READWRITE, &writer_);
    if (error != ESP_OK) return false;
    writerOpen_ = true;
    error = nvs_erase_key(writer_, Key);
    return error == ESP_OK;
  }

  bool commit() {
    error = nvs_commit(writer_);
    closeWriter();
    return error == ESP_OK;
  }

  esp_err_t error = ESP_OK;

private:
  void closeWriter() {
    if (!writerOpen_) return;
    nvs_close(writer_);
    writerOpen_ = false;
  }

  nvs_handle_t writer_{};
  bool writerOpen_ = false;
};

const char* resultName(Result result) {
  switch (result) {
    case Result::Cleared: return "CLEARED";
    case Result::AlreadyAbsent: return "ALREADY_ABSENT";
    case Result::ReadFailed: return "READ_FAILED";
    case Result::UnexpectedLocator: return "UNEXPECTED_LOCATOR";
    case Result::EraseFailed: return "ERASE_FAILED";
    case Result::CommitFailed: return "COMMIT_FAILED";
    case Result::VerifyFailed: return "VERIFY_FAILED";
  }
  return "UNKNOWN";
}
}  // namespace

// Use ESP-IDF startup directly: Arduino initArduino() can erase the entire
// partition on an NVS initialization error.
extern "C" void __wrap_app_main() {
  std::setvbuf(stdout, nullptr, _IONBF, 0);
  Address factoryMac{};
  if (esp_efuse_mac_get_default(factoryMac.data()) != ESP_OK || factoryMac != TasterFactoryMac) {
    std::puts("[LOCATOR-MAINT] WRONG_DEVICE");
    return;
  }
  uart_config_t config{};
  config.baud_rate = 115200;
  config.data_bits = UART_DATA_8_BITS;
  config.parity = UART_PARITY_DISABLE;
  config.stop_bits = UART_STOP_BITS_1;
  config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
  config.source_clk = UART_SCLK_DEFAULT;
  if (uart_param_config(Port, &config) != ESP_OK ||
      uart_driver_install(Port, 256, 0, 0, nullptr, 0) != ESP_OK ||
      uart_flush_input(Port) != ESP_OK) {
    std::puts("[LOCATOR-MAINT] UART_FAILED");
    return;
  }
  std::printf("[LOCATOR-MAINT] READY type %s followed by Enter\n", Command);
  Trigger trigger;
  for (;;) {
    std::uint8_t byte;
    const int count = uart_read_bytes(Port, &byte, 1, portMAX_DELAY);
    if (count < 0) {
      std::puts("[LOCATOR-MAINT] UART_READ_FAILED");
      return;
    }
    if (count != 1 || !trigger.accept(static_cast<char>(byte))) continue;
    const esp_err_t init = nvs_flash_init();
    if (init != ESP_OK) {
      std::printf("[LOCATOR-MAINT] INIT_FAILED %s\n", esp_err_to_name(init));
      return;
    }
    LocatorStore store;
    const Result result = forgetObsoleteCore(store);
    const esp_err_t error = (result == Result::Cleared || result == Result::AlreadyAbsent)
      ? ESP_OK : store.error;
    std::printf("[LOCATOR-MAINT] %s %s\n", resultName(result), esp_err_to_name(error));
    return;
  }
}
#else
#include "pp/direct_display_esp.h"
#include "pp/s5_remote_card.h"
#include "pp/system_time.h"
#include <esp_wifi.h>
#include <TAMC_GT911.h>
#include <nvs.h>
#define PP_S5_TASTER_PANEL 1
#include "pp/board_display_esp32s3.h"

namespace {
using namespace pp::taster_link;
using namespace pp::taster_link::direct;
constexpr char ssid[]="Plonk-and-Play";
pp::Esp32S3BoardDisplay panel;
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
Choices choices;
Id saved{}, target{};
enum class Stage { Halt, Wait, Scan, Select, Join, Live };
Stage stage=Stage::Halt;
uint64_t until=0;
bool touchReady=false, repaint=true;
int pending=-1;
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
uint64_t diagAt=0;
void printLocator(const char* name,const Id& id) {
  Serial.printf("%s=%02X:%02X:%02X:%02X:%02X:%02X",name,id[0],id[1],id[2],id[3],id[4],id[5]);
}
void reportScanStart(int result) {
  Serial.printf("[AUXSCAN] phase=start result=%d hidden=0 ssid=%s ",result,ssid);
  printLocator("saved",saved);
  Serial.println();
}
void reportScanComplete(int rows,bool complete,uint32_t ssidMatches,uint32_t openMatches,
                        uint32_t invalidBssids,const Choices& result,bool savedMatch,
                        const char* reason) {
  Serial.printf("[AUXSCAN] phase=complete rows=%d complete=%u ssid_matches=%lu open_matches=%lu invalid_bssid=%lu candidates=%u saved_present=%u saved_match=%u reason=%s ",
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
    Serial.printf("[AUXDIAG] connect_timeout=%lu response_timeout=%lu send_closed=%lu send_error=%lu recv_closed=%lu recv_error=%lu decode=%lu responses=%lu stale_recovery=%lu\n",
      (unsigned long)d.clientConnectTimeout,(unsigned long)d.clientResponseTimeout,(unsigned long)d.clientSendClosed,(unsigned long)d.clientSendError,
      (unsigned long)d.clientReceiveClosed,(unsigned long)d.clientReceiveError,(unsigned long)d.clientDecodeReject,
      (unsigned long)d.clientResponseReceived,(unsigned long)d.staleRecovery);
  diagAt=now+5000000;
}
#endif

void waitForScan(uint64_t now, const char* reason) {
  displayClient.stop();
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  if (!strcmp(reason,"Link stale")) displayClient.noteStaleRecovery();
#endif
  WiFi.disconnect(false,false);
  stage=Stage::Wait;
  until=now+2000000;
  panel.showRemote("P&P auxiliary",reason,"","");
}
void join(Id id,uint64_t now) {
  target=id;
  panel.showRemote("P&P auxiliary","Connecting","","");
  WiFi.begin(ssid,nullptr,0,target.data(),true);
  stage=Stage::Join;
  until=now+10000000;
}
void discover(uint64_t now) {
  if (stage==Stage::Wait) {
    if (now<until) return;
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
    const int scanResult=WiFi.scanNetworks(true,false);
    reportScanStart(scanResult);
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
  const bool savedMatch=validId(id) && saved!=Id{} && id==saved;
  const char* reason=validId(id) ? (saved!=Id{} ? "saved_match" : "single_candidate") :
    (rows<0 || rows>64) ? "scan_incomplete" :
    !ssidMatches ? "ssid_not_found" : !openMatches ? "auth_rejected" :
    !choices.count ? "no_valid_bssid" : saved!=Id{} ? "saved_bssid_not_found" : "multiple_candidates";
  reportScanComplete(rows,rows>=0 && rows<=64,ssidMatches,openMatches,invalidBssids,choices,savedMatch,reason);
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
  if (stage!=Stage::Join && stage!=Stage::Live) return discover(now);
  wifi_ap_record_t ap{};
  if (WiFi.status()!=WL_CONNECTED || esp_wifi_sta_get_ap_info(&ap)!=ESP_OK) {
    if (stage==Stage::Live || now>=until) waitForScan(now,"Core disconnected");
    return;
  }
  if (memcmp(ap.bssid,target.data(),target.size()) || ap.authmode!=WIFI_AUTH_OPEN ||
      strcmp(reinterpret_cast<const char*>(ap.ssid),ssid))
    return waitForScan(now,"Core mismatch");
  displayClient.poll(network(false),now);
  const auto view=displayClient.view(pp::systemTime());
  if (!view.hasSnapshot || view.state!=health::State::Fresh) {
    if (stage==Stage::Live || now>=until) waitForScan(now,"Link stale");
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
    stage=Stage::Live;
    repaint=true;
  }
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  if (now>=diagAt) {
    const auto d=displayClient.takeDiagnostics();
    if (d.clientConnectTimeout || d.clientResponseTimeout || d.clientSendClosed || d.clientSendError || d.clientReceiveClosed ||
        d.clientReceiveError || d.clientDecodeReject || d.clientResponseReceived || d.staleRecovery)
      Serial.printf("[AUXDIAG] connect_timeout=%lu response_timeout=%lu send_closed=%lu send_error=%lu recv_closed=%lu recv_error=%lu decode=%lu responses=%lu stale_recovery=%lu\n",
        (unsigned long)d.clientConnectTimeout,(unsigned long)d.clientResponseTimeout,(unsigned long)d.clientSendClosed,(unsigned long)d.clientSendError,
        (unsigned long)d.clientReceiveClosed,(unsigned long)d.clientReceiveError,(unsigned long)d.clientDecodeReject,
        (unsigned long)d.clientResponseReceived,(unsigned long)d.staleRecovery);
    diagAt=now+5000000;
  }
#endif
  const auto card=remoteCard(view);
  static RacingCard previous{};
  if (repaint || strcmp(card.title,previous.title) || strcmp(card.status,previous.status) ||
      strcmp(card.time,previous.time) || strcmp(card.detail,previous.detail)) {
    panel.showRemote(card.title,card.status,card.time,card.detail);
    previous=card; repaint=false;
  }
}
}

void setup() {
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  Serial.begin(115200);
#endif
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
  waitForScan(pp::systemTime(),"Searching for Core");
}
void loop() {
  const auto now=pp::systemTime();
  service(now);
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  flushDiagnostics(now);
#endif
  delay(10);
}
#endif  // PP_S5_TASTER_LOCATOR_MAINTENANCE
#endif

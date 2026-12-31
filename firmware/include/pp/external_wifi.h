#pragma once

#include <Arduino.h>
#include <WiFi.h>
#if defined(PP_CORE_IDF_MDNS)
#include <mdns.h>
#else
#include <ESPmDNS.h>
#endif
#include <esp_wifi.h>
#include "wifi_scan_state.h"

namespace pp {

// The Arduino/ESP-IDF STA configuration is the sole persistent credential
// store.  This manager keeps only non-secret runtime state and never reads or
// emits the STA password.
class ExternalWifiManager {
public:
  static constexpr const char* FactoryApSsid = "Plonk-and-Play";
  static constexpr const char* MdnsHost = "plonk-and-play.local";

  enum class StaState : uint8_t {
    Unconfigured,
    Disconnected,
    Connecting,
    Connected,
  };

  enum class StaFailure : uint8_t {
    None,
    NoSsidAvailable,
    ConnectFailed,
    ConnectionLost,
  };

  using ScanState = WifiScanState::State;

  static const char* staStateName(StaState state) {
    switch (state) {
      case StaState::Unconfigured: return "UNCONFIGURED";
      case StaState::Disconnected: return "DISCONNECTED";
      case StaState::Connecting: return "CONNECTING";
      case StaState::Connected: return "CONNECTED";
    }
    return "DISCONNECTED";
  }

  static const char* staFailureName(StaFailure failure) {
    switch (failure) {
      case StaFailure::None: return "NONE";
      case StaFailure::NoSsidAvailable: return "NO_SSID_AVAILABLE";
      case StaFailure::ConnectFailed: return "CONNECT_FAILED";
      case StaFailure::ConnectionLost: return "CONNECTION_LOST";
    }
    return "UNKNOWN";
  }

  static const char* scanStateName(ScanState state) {
    switch (state) {
      case ScanState::Idle: return "IDLE";
      case ScanState::Queued: return "QUEUED";
      case ScanState::Running: return "RUNNING";
      case ScanState::Complete: return "COMPLETE";
      case ScanState::Unavailable: return "UNAVAILABLE";
    }
    return "UNAVAILABLE";
  }

  struct Status {
    bool apStarted = false;
    bool staConfigured = false;
    bool staConnected = false;
    bool reconnectSuppressed = false;
    bool mdnsStarted = false;
    bool scanRunning = false;
    int16_t scanCount = -2;
    ScanState scanState = ScanState::Idle;
    uint32_t scanRequests = 0;
    uint32_t scanAccepted = 0;
    uint32_t scanCompleted = 0;
    uint32_t scanUnavailable = 0;
    int16_t scanLastResult = -2;
    uint8_t apClients = 0;
    int32_t staRssi = 0;
    uint32_t reconnectAttempts = 0;
    StaState staState = StaState::Unconfigured;
    StaFailure staFailure = StaFailure::None;
    String apIp;
    String staIp;
    String staSsid;
  };

  // Core and Taster are externally powered low-latency peers. Do not rely on
  // the ESP32 SDK's modem-sleep default for the station role.
  static bool applyLowLatencyStationPolicy(const char* boundary) {
    const esp_err_t setResult=esp_wifi_set_ps(WIFI_PS_NONE);
    wifi_ps_type_t actual{};
    const esp_err_t getResult=esp_wifi_get_ps(&actual);
    const bool ok=setResult==ESP_OK && getResult==ESP_OK && actual==WIFI_PS_NONE;
    Serial.printf("[WIFI] STA_POWER_SAVE policy=NONE boundary=%s set=%d get=%d actual=%d ok=%u\\n",
                  boundary ? boundary : "unknown",static_cast<int>(setResult),
                  static_cast<int>(getResult),static_cast<int>(actual),ok?1u:0u);
    return ok;
  }

  void begin() {
    accessPointOnly_ = false;
    WiFi.persistent(true);
    WiFi.mode(WIFI_AP_STA);
    (void)applyLowLatencyStationPolicy("initialization");
    installEventDiagnostics();
    apStarted_ = WiFi.softAP(FactoryApSsid);
    suppressed_ = false;
    stationConfigured_ = hasStoredStationConfiguration();
    staFailure_ = StaFailure::None;
    if (stationConfigured_) {
      staState_ = StaState::Connecting;
      WiFi.setAutoReconnect(true);
      (void)WiFi.begin();
      (void)applyLowLatencyStationPolicy("initial-rejoin");
      lastAttemptMs_ = millis();
    } else {
      staState_ = StaState::Unconfigured;
    }
    startMdns();
    Serial.printf("[WIFI] P&P AP %s ssid=%s ip=%s clients=%u\n",
                  apStarted_ ? "STARTED" : "FAILED", FactoryApSsid,
                  WiFi.softAPIP().toString().c_str(),
                  static_cast<unsigned>(WiFi.softAPgetStationNum()));
    if (stationConfigured_) {
      Serial.println("[WIFI] external STA remembered configuration detected");
    }
  }

  // A temporary Core bench must not inspect, reconnect to, replace or erase
  // remembered station credentials from the touchscreen host. It still uses
  // the same P&P access point and HTTP service, but is deliberately AP-only.
  void beginAccessPointOnly() {
    accessPointOnly_ = true;
    WiFi.persistent(false);
    WiFi.mode(WIFI_AP);
    installEventDiagnostics();
    apStarted_ = WiFi.softAP(FactoryApSsid);
    suppressed_ = false;
    stationConfigured_ = false;
    staFailure_ = StaFailure::None;
    staState_ = StaState::Unconfigured;
    scanDeferred_ = false;
    scanPauseReconnect_ = false;
    startMdns();
    Serial.printf("[WIFI] P&P AP %s ssid=%s ip=%s clients=%u (Core bench AP-only)\n",
                  apStarted_ ? "STARTED" : "FAILED", FactoryApSsid,
                  WiFi.softAPIP().toString().c_str(),
                  static_cast<unsigned>(WiFi.softAPgetStationNum()));
  }

  void tick() {
    const uint32_t now = millis();
    if (!apStarted_ && static_cast<uint32_t>(now - lastApAttemptMs_) >= 5000U) {
      lastApAttemptMs_ = now;
      apStarted_ = WiFi.softAP(FactoryApSsid);
      Serial.printf("[WIFI] P&P AP %s ssid=%s ip=%s clients=%u\n",
                    apStarted_ ? "STARTED" : "FAILED", FactoryApSsid,
                    WiFi.softAPIP().toString().c_str(),
                    static_cast<unsigned>(WiFi.softAPgetStationNum()));
    }
    if (apStarted_) startMdns();
    // This policy applies at the manager boundary, rather than relying on
    // Browser route selection. Direct manager calls must not re-enable STA
    // reconnect, credential use or scanning on the temporary Core host.
    if (accessPointOnly_) return;
    // A deferred request has not started a new driver scan yet.  Do not let
    // WiFi.scanComplete() report a stale result from the previous attempt.
    if (!scanDeferred_) refreshScanState();
    if (scan_.takeRequest()) prepareScan();
    refreshStaState();
    if (scanDeferred_ && static_cast<int32_t>(now - scanNotBeforeMs_) >= 0) {
      scanDeferred_ = false;
      beginScan();
    }
    if (scan_.busy()) return;
    if (!stationConfigured_ || suppressed_ || WiFi.status() == WL_CONNECTED) return;
    if (static_cast<uint32_t>(now - lastAttemptMs_) < 5000U) return;
    ++reconnectAttempts_;
    lastAttemptMs_ = now;
    staState_ = StaState::Connecting;
    staFailure_ = StaFailure::None;
    WiFi.setAutoReconnect(true);
    (void)WiFi.reconnect();
    (void)applyLowLatencyStationPolicy("tick-rejoin");
  }

  bool connect(const char* ssid, const char* password) {
    if (!stationOperationsAllowed()) return false;
    if (scan_.busy()) return false;
    if (!ssid || !*ssid || strlen(ssid) > 32 || !password || strlen(password) > 64) return false;
    WiFi.persistent(true);
    WiFi.mode(WIFI_AP_STA);
    (void)applyLowLatencyStationPolicy("configuration");
    WiFi.setAutoReconnect(true);
    suppressed_ = false;
    // WiFi.begin() starts an asynchronous association.  The driver may not
    // expose WiFi.SSID() until that work has progressed, so an accepted
    // configuration request must establish the runtime configured state from
    // the validated request itself.
    stationConfigured_ = true;
    staState_ = StaState::Connecting;
    staFailure_ = StaFailure::None;
    const wl_status_t result = WiFi.begin(ssid, password);
    Serial.printf("[WIFI] STA_BEGIN result=%d status=%d\n",
                  static_cast<int>(result), static_cast<int>(WiFi.status()));
    lastAttemptMs_ = millis();
    startMdns();
    (void)result;
    return stationConfigured_;
  }

  // Reconnect using only the driver's already-persisted STA configuration.
  // This path deliberately has no SSID/password parameters and never calls
  // WiFi.begin(), so it cannot overwrite the stored credentials.
  bool reconnect() {
    if (!stationOperationsAllowed()) return false;
    if (scan_.busy()) return false;
    if (!(WiFi.getMode() & WIFI_MODE_STA) || !stationConfigured_) return false;
    WiFi.setAutoReconnect(true);
    suppressed_ = false;
    staState_ = StaState::Connecting;
    staFailure_ = StaFailure::None;
    lastAttemptMs_ = millis();
    (void)WiFi.reconnect();
    (void)applyLowLatencyStationPolicy("explicit-reconnect");
    return true;
  }

  bool disconnect() {
    if (!stationOperationsAllowed()) return false;
    if (scan_.busy()) return false;
    if (!(WiFi.getMode() & WIFI_MODE_STA)) return false;
    WiFi.setAutoReconnect(false);
    const bool ok = WiFi.disconnect(false, false);
    if (ok) {
      suppressed_ = true;
      staState_ = StaState::Disconnected;
      staFailure_ = StaFailure::None;
    }
    return ok;
  }

  bool forget() {
    if (!stationOperationsAllowed()) return false;
    if (scan_.busy()) return false;
    if (!(WiFi.getMode() & WIFI_MODE_STA)) return false;
    WiFi.setAutoReconnect(false);
    const bool disconnected = WiFi.disconnect(false, true);
    if (!disconnected) return false;
    suppressed_ = true;
    stationConfigured_ = WiFi.SSID().length() != 0;
    staState_ = stationConfigured_ ? StaState::Disconnected : StaState::Unconfigured;
    staFailure_ = StaFailure::None;
    return !stationConfigured_;
  }

  bool startScan() {
    return stationOperationsAllowed() && scan_.request();
  }

private:
  void prepareScan() {
    const wl_status_t staStatus = WiFi.status();
    const bool staDriverBusy = stationConfigured_ && !suppressed_ &&
      (staStatus == WL_DISCONNECTED || staStatus == WL_IDLE_STATUS ||
       staStatus == WL_NO_SSID_AVAIL);
    if (staDriverBusy) {
      scanDeferred_ = true;
      scanPauseReconnect_ = true;
      WiFi.setAutoReconnect(false);
      (void)WiFi.disconnect(false, false);
      scanNotBeforeMs_ = millis() + 100U;
      Serial.printf("[WIFI] SCAN_DEFERRED reason=STA_DRIVER_BUSY status=%d\n",
                    static_cast<int>(staStatus));
      return;
    }
    beginScan();
  }

  void beginScan() {
    static_assert(WIFI_SCAN_RUNNING == WifiScanState::DriverRunning);
    static_assert(WIFI_SCAN_FAILED == WifiScanState::DriverFailed);
    // The loop owns all scan API calls. Discard the previous driver's buffer
    // before assigning any result to this request.
    WiFi.scanDelete();
    const int16_t result = WiFi.scanNetworks(true, true);
    if (result == WIFI_SCAN_RUNNING) {
      scan_.started(result);
      Serial.println("[WIFI] SCAN_ACCEPTED state=RUNNING result=-1");
      return;
    }
    publishScanResult(result);
  }

  void publishScanResult(int16_t result) {
    WifiScanState::Rows rows{};
    if (result >= 0) {
      for (size_t i = 0; i < rows.size() && i < static_cast<size_t>(result); ++i) {
        const auto index = static_cast<uint8_t>(i);
        const String ssid = WiFi.SSID(index);
        const size_t length = ssid.length();
        const size_t limit = sizeof(rows[i].ssid) - 1;
        memcpy(rows[i].ssid, ssid.c_str(), length < limit ? length : limit);
        rows[i].rssi = WiFi.RSSI(index);
        rows[i].secure = WiFi.encryptionType(index) != WIFI_AUTH_OPEN;
      }
      Serial.printf("[WIFI] SCAN_COMPLETE count=%d\n", static_cast<int>(result));
    } else {
      Serial.printf("[WIFI] SCAN_UNAVAILABLE result=%d\n", static_cast<int>(result));
    }
    WiFi.scanDelete();
    finishScan();
    scan_.finished(result, rows);
  }

  void finishScan() {
    scanDeferred_ = false;
    if (!scanPauseReconnect_) return;
    scanPauseReconnect_ = false;
    WiFi.setAutoReconnect(true);
    lastAttemptMs_ = millis();
  }

  void installEventDiagnostics() {
    if (eventHandlerRegistered_) return;
    WiFi.onEvent([this](WiFiEvent_t event, WiFiEventInfo_t info) {
      switch (event) {
        case ARDUINO_EVENT_WIFI_STA_START:
          Serial.println("[WIFI] STA_EVENT event=START");
          break;
        case ARDUINO_EVENT_WIFI_STA_CONNECTED:
          Serial.printf("[WIFI] STA_EVENT event=CONNECTED channel=%u authmode=%u\n",
                        static_cast<unsigned>(info.wifi_sta_connected.channel),
                        static_cast<unsigned>(info.wifi_sta_connected.authmode));
          break;
        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED: {
          const uint8_t reason = info.wifi_sta_disconnected.reason;
          Serial.printf("[WIFI] STA_EVENT event=DISCONNECTED reason=%u name=%s\n",
                        static_cast<unsigned>(reason),
                        WiFi.disconnectReasonName(static_cast<wifi_err_reason_t>(reason)));
          // A driver disconnect while an association is in progress is a
          // terminal attempt failure until the bounded reconnect tick starts
          // another attempt.  Preserve deliberate Disconnect/Forget state.
          if (!suppressed_) {
            if (staFailure_ == StaFailure::None) {
              staFailure_ = staState_ == StaState::Connecting
                ? StaFailure::ConnectFailed
                : StaFailure::ConnectionLost;
            }
            staState_ = StaState::Disconnected;
          }
          break;
        }
        case ARDUINO_EVENT_WIFI_STA_GOT_IP:
          Serial.printf("[WIFI] STA_EVENT event=GOT_IP ip=%u.%u.%u.%u\n",
                        static_cast<unsigned>(info.got_ip.ip_info.ip.addr & 0xffU),
                        static_cast<unsigned>((info.got_ip.ip_info.ip.addr >> 8U) & 0xffU),
                        static_cast<unsigned>((info.got_ip.ip_info.ip.addr >> 16U) & 0xffU),
                        static_cast<unsigned>((info.got_ip.ip_info.ip.addr >> 24U) & 0xffU));
          break;
        case ARDUINO_EVENT_WIFI_STA_LOST_IP:
          Serial.println("[WIFI] STA_EVENT event=LOST_IP");
          break;
        default:
          break;
      }
    });
    eventHandlerRegistered_ = true;
  }

public:

  void status(Status& value, WifiScanState::Rows* rows = nullptr) const {
    if (accessPointOnly_) {
      value = Status{};
      value.apStarted = apStarted_;
      value.mdnsStarted = mdnsStarted_;
      value.scanState = ScanState::Unavailable;
      if (rows) *rows = {};
      value.apClients = WiFi.softAPgetStationNum();
      value.apIp = WiFi.softAPIP().toString();
      return;
    }
    const bool connected = WiFi.status() == WL_CONNECTED;
    value.apStarted = apStarted_;
    value.staConfigured = stationConfigured_;
    value.staConnected = connected;
    value.reconnectSuppressed = suppressed_;
    value.mdnsStarted = mdnsStarted_;
    WifiScanState::Snapshot scan;
    scan_.read(scan);
    value.scanState = scan.state;
    value.scanCount = scan.count;
    value.scanRunning = scan.state == ScanState::Running;
    value.scanRequests = scan.requests;
    value.scanAccepted = scan.accepted;
    value.scanCompleted = scan.completed;
    value.scanUnavailable = scan.unavailable;
    value.scanLastResult = scan.lastResult;
    if (rows) *rows = scan.rows;
    value.apClients = WiFi.softAPgetStationNum();
    value.staRssi = value.staConnected ? WiFi.RSSI() : 0;
    value.reconnectAttempts = reconnectAttempts_;
    value.staState = connected ? StaState::Connected : staState_;
    value.staFailure = staFailure_;
    value.apIp = WiFi.softAPIP().toString();
    value.staIp = WiFi.localIP().toString();
    value.staSsid = stationConfigured_ ? WiFi.SSID() : String();
  }

private:
  bool stationOperationsAllowed() const { return !accessPointOnly_; }

  // WiFi.SSID() reports the currently associated AP only.  The driver-owned
  // configuration is the authoritative persistent store and is available
  // through esp_wifi_get_config before association has begun.
  static bool hasStoredStationConfiguration() {
    wifi_config_t config{};
    if (esp_wifi_get_config((wifi_interface_t)ESP_IF_WIFI_STA, &config) != ESP_OK) return false;
    return config.sta.ssid[0] != '\0';
  }

  void refreshStaState() {
    if (!stationConfigured_) {
      staState_ = StaState::Unconfigured;
      staFailure_ = StaFailure::None;
      return;
    }
    switch (WiFi.status()) {
      case WL_CONNECTED:
        staState_ = StaState::Connected;
        staFailure_ = StaFailure::None;
        break;
      case WL_NO_SSID_AVAIL:
        staState_ = StaState::Disconnected;
        staFailure_ = StaFailure::NoSsidAvailable;
        break;
      case WL_CONNECT_FAILED:
        staState_ = StaState::Disconnected;
        staFailure_ = StaFailure::ConnectFailed;
        break;
      case WL_CONNECTION_LOST:
        staState_ = StaState::Disconnected;
        staFailure_ = StaFailure::ConnectionLost;
        break;
      case WL_DISCONNECTED:
        staState_ = suppressed_ ? StaState::Disconnected :
                                 (staFailure_ == StaFailure::None ? StaState::Connecting : StaState::Disconnected);
        break;
      default:
        staState_ = StaState::Connecting;
        break;
    }
  }

  void refreshScanState() {
    if (!scan_.isRunning()) return;
    // Arduino reports -1 while running, and -2 on timeout or failure.
    const int16_t result = WiFi.scanComplete();
    if (result != WIFI_SCAN_RUNNING) publishScanResult(result);
  }

  WifiScanState scan_;
  bool scanDeferred_ = false;
  bool scanPauseReconnect_ = false;
  bool eventHandlerRegistered_ = false;
  uint32_t scanNotBeforeMs_ = 0;

  void startMdns() {
    if (mdnsStarted_ || (!apStarted_ && WiFi.status() != WL_CONNECTED)) return;
#if defined(PP_CORE_IDF_MDNS)
    if (mdns_init() != ESP_OK) return;
    if (mdns_hostname_set("plonk-and-play") != ESP_OK ||
        mdns_service_add(nullptr, "_http", "_tcp", 80, nullptr, 0) != ESP_OK) {
      mdns_free();
      return;
    }
    mdnsStarted_ = true;
    Serial.printf("[WIFI] mDNS STARTED host=%s\n", MdnsHost);
#else
    if (MDNS.begin("plonk-and-play")) {
      MDNS.addService("http", "tcp", 80);
      mdnsStarted_ = true;
      Serial.printf("[WIFI] mDNS STARTED host=%s\n", MdnsHost);
    }
#endif
  }

  bool apStarted_ = false;
  bool accessPointOnly_ = false;
  bool stationConfigured_ = false;
  bool suppressed_ = false;
  bool mdnsStarted_ = false;
  uint32_t lastApAttemptMs_ = 0;
  uint32_t lastAttemptMs_ = 0;
  uint32_t reconnectAttempts_ = 0;
  StaState staState_ = StaState::Unconfigured;
  StaFailure staFailure_ = StaFailure::None;
};

} // namespace pp

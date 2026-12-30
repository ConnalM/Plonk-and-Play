#pragma once
#include <WiFi.h>
#include <esp_netif.h>
#include <esp_timer.h>
#include <atomic>
#include "direct_display.h"

namespace pp::taster_link::direct {
inline std::atomic<uint32_t> generation{1};
inline bool watch(bool ap) {
  return WiFi.onEvent([ap](WiFiEvent_t event, WiFiEventInfo_t info) {
    if (ap ? (event==ARDUINO_EVENT_WIFI_AP_START || event==ARDUINO_EVENT_WIFI_AP_STOP)
           : (event==ARDUINO_EVENT_WIFI_STA_DISCONNECTED || event==ARDUINO_EVENT_WIFI_STA_GOT_IP ||
              event==ARDUINO_EVENT_WIFI_STA_LOST_IP || event==ARDUINO_EVENT_WIFI_STA_STOP))
      ++generation;
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
    const auto t=static_cast<unsigned long long>(esp_timer_get_time());
    if (ap) {
      switch (event) {
        case ARDUINO_EVENT_WIFI_AP_START:
          Serial.printf("[AUXWIFI] t_us=%llu iface=ap event=start\n",t);break;
        case ARDUINO_EVENT_WIFI_AP_STOP:
          Serial.printf("[AUXWIFI] t_us=%llu iface=ap event=stop\n",t);break;
        case ARDUINO_EVENT_WIFI_AP_STACONNECTED: {
          const auto& m=info.wifi_ap_staconnected.mac;
          Serial.printf("[AUXWIFI] t_us=%llu iface=ap event=station_connected mac=%02X:%02X:%02X:%02X:%02X:%02X aid=%u\n",
            t,m[0],m[1],m[2],m[3],m[4],m[5],static_cast<unsigned>(info.wifi_ap_staconnected.aid));break;
        }
        case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED: {
          const auto& m=info.wifi_ap_stadisconnected.mac;
          Serial.printf("[AUXWIFI] t_us=%llu iface=ap event=station_disconnected mac=%02X:%02X:%02X:%02X:%02X:%02X aid=%u reason=%u\n",
            t,m[0],m[1],m[2],m[3],m[4],m[5],static_cast<unsigned>(info.wifi_ap_stadisconnected.aid),
            static_cast<unsigned>(info.wifi_ap_stadisconnected.reason));break;
        }
        default: break;
      }
    } else {
      switch (event) {
        case ARDUINO_EVENT_WIFI_STA_CONNECTED: {
          const auto& b=info.wifi_sta_connected.bssid;
          Serial.printf("[AUXWIFI] t_us=%llu iface=sta event=connected bssid=%02X:%02X:%02X:%02X:%02X:%02X channel=%u\n",
            t,b[0],b[1],b[2],b[3],b[4],b[5],static_cast<unsigned>(info.wifi_sta_connected.channel));break;
        }
        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED: {
          const auto& b=info.wifi_sta_disconnected.bssid;
          Serial.printf("[AUXWIFI] t_us=%llu iface=sta event=disconnected bssid=%02X:%02X:%02X:%02X:%02X:%02X reason=%u\n",
            t,b[0],b[1],b[2],b[3],b[4],b[5],static_cast<unsigned>(info.wifi_sta_disconnected.reason));break;
        }
        case ARDUINO_EVENT_WIFI_STA_GOT_IP:
          Serial.printf("[AUXWIFI] t_us=%llu iface=sta event=got_ip\n",t);break;
        case ARDUINO_EVENT_WIFI_STA_LOST_IP:
          Serial.printf("[AUXWIFI] t_us=%llu iface=sta event=lost_ip\n",t);break;
        default: break;
      }
    }
#endif
  }) != 0;
}
inline sr::Network network(bool ap) {
  sr::Network n{};
  n.generation=generation.load();
  auto* iface=esp_netif_get_handle_from_ifkey(ap?"WIFI_AP_DEF":"WIFI_STA_DEF");
  esp_netif_ip_info_t ip{};
  if (!iface || !esp_netif_is_netif_up(iface) || esp_netif_get_ip_info(iface,&ip)!=ESP_OK ||
      esp_netif_get_netif_impl_name(iface,n.interfaceName.data())!=ESP_OK) return {};
  n.local=ip.ip.addr;
  n.core=ap?n.local:ip.gw.addr;
  n.ready=sr::usableAddress(n.local) && sr::usableAddress(n.core) &&
    (ap || (n.local!=n.core && ip.netmask.addr && !((n.local^n.core)&ip.netmask.addr))) &&
    n.generation==generation.load();
  return n;
}
}

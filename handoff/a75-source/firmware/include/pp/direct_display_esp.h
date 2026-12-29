#pragma once
#include <WiFi.h>
#include <esp_netif.h>
#include <atomic>
#include "direct_display.h"

namespace pp::taster_link::direct {
inline std::atomic<uint32_t> generation{1};
inline bool watch(bool ap) {
  return WiFi.onEvent([ap](WiFiEvent_t event, WiFiEventInfo_t) {
    if (ap ? (event==ARDUINO_EVENT_WIFI_AP_START || event==ARDUINO_EVENT_WIFI_AP_STOP)
           : (event==ARDUINO_EVENT_WIFI_STA_DISCONNECTED || event==ARDUINO_EVENT_WIFI_STA_GOT_IP ||
              event==ARDUINO_EVENT_WIFI_STA_LOST_IP || event==ARDUINO_EVENT_WIFI_STA_STOP))
      ++generation;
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

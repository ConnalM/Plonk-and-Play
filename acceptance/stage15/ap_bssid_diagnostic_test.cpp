#include "pp/ap_bssid_diagnostic.h"
#include <cassert>
#include <cstring>

int main() {
  unsigned calls = 0;
  char formatted[20]{};
  const auto readSuccess = [&calls](std::uint8_t* mac) {
    ++calls;
    const std::uint8_t bytes[] = {0x02, 0x00, 0x09, 0xAB, 0xCE, 0xFF};
    std::memcpy(mac, bytes, sizeof bytes);
    return true;
  };
  const auto readFailure = [&calls](std::uint8_t* mac) {
    ++calls;
    mac[0] = 0xFF;
    return false;
  };
  assert(std::strcmp(pp::apBssidJson(false, readSuccess, formatted), "null") == 0);
  assert(calls == 0);
  assert(std::strcmp(pp::apBssidJson(true, readSuccess, formatted), "\"02:00:09:AB:CE:FF\"") == 0);
  assert(calls == 1);
  assert(std::strcmp(pp::apBssidJson(true, readFailure, formatted), "null") == 0);
  assert(calls == 2);
  std::puts("AP BSSID diagnostic: AP-down, exact JSON formatting and driver failure PASS");
}

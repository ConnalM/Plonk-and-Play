#pragma once
#include <cstdint>
#include <cstdio>

namespace pp {
// A quoted 17-character MAC plus its terminating null byte.
template <typename ReadApMac>
const char* apBssidJson(bool apStarted, ReadApMac readApMac, char (&formatted)[20]) {
  std::uint8_t mac[6]{};
  if (!apStarted || !readApMac(mac)) return "null";
  std::snprintf(formatted, sizeof formatted, "\"%02X:%02X:%02X:%02X:%02X:%02X\"",
                unsigned(mac[0]), unsigned(mac[1]), unsigned(mac[2]),
                unsigned(mac[3]), unsigned(mac[4]), unsigned(mac[5]));
  return formatted;
}
}  // namespace pp

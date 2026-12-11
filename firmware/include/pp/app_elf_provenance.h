#pragma once

#include <stdint.h>

namespace pp {

inline bool encodeAppElfSha256(const uint8_t (&digest)[32], char (&output)[65]) {
  constexpr char Hex[] = "0123456789abcdef";
  bool hasDigest = false;
  for (unsigned index = 0; index < 32; ++index) {
    const uint8_t byte = digest[index];
    hasDigest |= byte != 0;
    output[2 * index] = Hex[byte >> 4];
    output[2 * index + 1] = Hex[byte & 0x0f];
  }
  output[64] = '\0';
  return hasDigest;
}

} // namespace pp

#pragma once

#include <cctype>
#include <cstdio>
#include <cstdint>
#include <cstring>

namespace pp::sd_slot_filename {

enum class Kind { Committed, Temporary };
inline constexpr size_t Capacity = sizeof("slot-4294967295.bin");

inline void format(char (&filename)[Capacity], unsigned slot, Kind kind) {
  // The Core uses FatFs without LFN. Replace the extension for staging so
  // catalogue slots such as slot-212.tmp still fit the FAT 8.3 name limit.
  std::snprintf(filename, sizeof(filename), "slot-%u.%s", slot,
                kind == Kind::Temporary ? "tmp" : "bin");
}

inline bool isTemporary(const char* name) {
  if (!name) return false;
  const char* leaf = std::strrchr(name, '/');
  if (leaf) name = leaf + 1;
  for (const char* prefix = "slot-"; *prefix; ++prefix, ++name) {
    if (std::tolower(static_cast<unsigned char>(*name)) != *prefix) return false;
  }
  const char* firstDigit = name;
  while (*name >= '0' && *name <= '9') ++name;
  if (name == firstDigit) return false;

  // Keep cleaning legacy LFN staging files on builds that may have them.
  char extension[sizeof(".bin.tmp")] = {};
  const size_t length = std::strlen(name);
  if (length >= sizeof(extension)) return false;
  for (size_t i = 0; i < length; ++i) {
    extension[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(name[i])));
  }
  return std::strcmp(extension, ".tmp") == 0 || std::strcmp(extension, ".bin.tmp") == 0;
}

}  // namespace pp::sd_slot_filename

namespace pp::sd_detail_filename {

inline constexpr char Directory[] = "/pp-p1/ppactive";
inline constexpr size_t Capacity = sizeof("FFFFFFFF.TFF");

inline void format(char (&name)[Capacity], uint32_t session, uint8_t entry, bool seal) {
  std::snprintf(name, sizeof(name), "%08lX.%c%02X",
                static_cast<unsigned long>(session), seal ? 'S' : 'T',
                static_cast<unsigned>(entry));
}

inline bool isTemporary(const char* path) {
  const char* leaf = std::strrchr(path, '/');
  if (leaf) path = leaf + 1;
  if (std::strlen(path) != Capacity - 1 || path[8] != '.') return false;
  const int kind = std::toupper(static_cast<unsigned char>(path[9]));
  if (kind != 'T' && kind != 'S') return false;
  for (size_t i = 0; i < Capacity - 1; ++i) {
    if (i != 8 && i != 9 && !std::isxdigit(static_cast<unsigned char>(path[i]))) return false;
  }
  return true;
}

}  // namespace pp::sd_detail_filename

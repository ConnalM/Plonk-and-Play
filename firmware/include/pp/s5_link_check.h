#pragma once
// Link-only profile. No allocated port, credentials, entropy qualification
// or commissioning authority. Both startup owners reject zero before I/O.
namespace pp::s5 {
constexpr unsigned short port = 0;
inline bool entropyReady() { return false; }

template<class Role>
void startUnavailable(Role& role) {
  nvs_sec_cfg_t unused{};
  role.begin(unused, false);
}
}

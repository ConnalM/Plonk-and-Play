#pragma once
#include "s5_link_check.h"
#include "taster_link_pairing_esp_store.h"
#include <nvs_sec_provider.h>
#include <mbedtls/platform_util.h>

#if CONFIG_NVS_ENCRYPTION || CONFIG_NVS_SEC_KEY_PROTECT_USING_HMAC
#error "S5 requires ordinary default NVS and explicit dedicated storage"
#endif

namespace pp::s5 {
class ProtectedStore {
 public:
  using Config = nvs_sec_cfg_t;
  bool read(unsigned root, Config& cfg) {
    if (attempted_) return false;
    attempted_ = true;
    if (root >= HMAC_KEY_MAX) return false;
    nvs_stats_t stats{};
    if (nvs_get_stats(NVS_DEFAULT_PART_NAME, &stats) != ESP_OK ||
        !taster_link::pairing::EspStore::availableForFirstMount()) return false;

    // IDF registration copies the descriptor into a global slot. Never
    // replace another provider. Keep the registered handle for boot lifetime.
    const auto* current = nvs_flash_get_default_security_scheme();
    if (!current || current->scheme_data || current->nvs_flash_read_cfg ||
        current->nvs_flash_key_gen) return false;
    nvs_sec_config_hmac_t spec{};
    spec.hmac_key_id = static_cast<hmac_key_id_t>(root);
    if (nvs_sec_provider_register_hmac(&spec, &scheme_) != ESP_OK || !scheme_)
      return false;
    return nvs_flash_read_security_cfg_v2(scheme_, &cfg) == ESP_OK;
  }
  void wipe(Config& cfg) { mbedtls_platform_zeroize(&cfg, sizeof cfg); }
 private:
  bool attempted_ = false;
  nvs_sec_scheme_t* scheme_ = nullptr;
};

template<class Role>
bool startLink(Role& role) {
  static ProtectedStore provider;
  return startProtected(role, provider, localBoot());
}
}

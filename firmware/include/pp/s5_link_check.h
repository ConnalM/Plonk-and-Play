#pragma once
#include <cstdint>

namespace pp::s5 {
// Immutable local boot inputs. Nothing from discovery, HTTP or a peer can
// qualify a board or select a hardware root.
struct BootFacts {
  uint16_t port = 0;
  unsigned root = ~0u;
  bool protectedRoot = false;
  bool exclusive = false;
  bool commissioned = false;
  bool qualified = false;
  bool idle = false;
};
const BootFacts& localBoot();
inline bool entropyReady() { return false; }

template<class Role, class Provider>
bool startProtected(Role& role, Provider& provider, const BootFacts& facts) {
  if (!facts.port || !facts.protectedRoot || !facts.exclusive ||
      !facts.commissioned || !facts.qualified || !facts.idle) return false;
  typename Provider::Config cfg{};
  const bool started = provider.read(facts.root, cfg) && role.begin(cfg, true);
  provider.wipe(cfg);
  return started;
}
}

#pragma once

#include "race_control.h"

namespace pp {

// Mount recovery is a bounded owner action. Consumer reconstruction runs
// under the same lease after the owner has mounted a previously absent card.
class SettledSdRecovery final {
public:
  template<class Owner, class Consumers>
  void tick(Owner& owner, SessionLifecycle lifecycle, Consumers recoverConsumers) {
    owner.setLifecycle(lifecycle);
    if (lifecycle != lifecycle_) {
      lifecycle_ = lifecycle;
      attempted_ = false;
    }
    if (!owner.recoveryAllowed() || owner.available() || attempted_) return;
    auto lease = owner.lock();
    if (!lease) return;
    attempted_ = true;
    recoverConsumers(owner.recover());
  }

private:
  SessionLifecycle lifecycle_ = SessionLifecycle::Faulted;
  bool attempted_ = false;
};

} // namespace pp

#pragma once

#include "race_control.h"

namespace pp {

// Mount recovery is a bounded owner action. Consumer reconstruction runs
// under the same lease after the owner has mounted a previously absent card.
class SettledSdRecovery final {
public:
  static constexpr Time RetryIntervalUs = 10'000'000;

  template<class Owner, class Consumers>
  void tick(Owner& owner, SessionLifecycle lifecycle, Time now, Consumers recoverConsumers) {
    owner.setLifecycle(lifecycle);
    if (lifecycle != lifecycle_) {
      lifecycle_ = lifecycle;
      retryAt_ = now;
    }
    if (!owner.recoveryAllowed() || owner.available() || now < retryAt_) return;
    auto lease = owner.lock();
    if (!lease) return;
    retryAt_ = now + RetryIntervalUs;
    recoverConsumers(owner.recover());
  }

private:
  SessionLifecycle lifecycle_ = SessionLifecycle::Faulted;
  Time retryAt_ = 0;
};

} // namespace pp

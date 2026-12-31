#pragma once
#include "direct_display.h"

namespace pp::taster_link::direct {

inline bool matchesAccessPoint(const Id& target,const Id& connected,bool ssidMatches,bool isOpen) {
  return validId(target) && target==connected && ssidMatches && isOpen;
}

// Reacquire a display session on the same associated interface. The Wi-Fi
// owner verifies the AP on every pass and decides when to resume discovery.
class Recovery {
public:
  static constexpr uint64_t RetrySpacingUs=500000;
  static constexpr uint64_t BudgetUs=5000000;
  static constexpr unsigned MaxAttempts=2;

  void begin(Client& client,const sr::Network& network,uint64_t now) {
    client.stop();
    original_=network;
    started_=now;
    failedAt_=now;
    attempts_=0;
  }

  // True means the caller should keep checking for a fresh snapshot on
  // this association. False hands control back to the discovery path.
  bool poll(Client& client,const sr::Network& network,uint64_t now) {
    if (!network.ready || !original_.same(network) || now<started_ || now-started_>=BudgetUs)
      return false;

    if (client.hasSocket()) {
      client.poll(network,now);
    } else {
      if (attempts_>=MaxAttempts) return false;
      if (now-failedAt_<RetrySpacingUs) return true;
      ++attempts_;
      client.retryNow(network,now);
    }
    if (client.hasSocket()) return true;
    failedAt_=now;
    return attempts_<MaxAttempts;
  }

private:
  sr::Network original_{};
  uint64_t started_=0,failedAt_=0;
  unsigned attempts_=0;
};

} // namespace pp::taster_link::direct

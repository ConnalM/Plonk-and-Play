#include <cassert>

#include "pp/settled_sd_recovery.h"

namespace {
struct Owner {
  struct Lease { bool held; explicit operator bool() const { return held; } };
  pp::SessionLifecycle lifecycle = pp::SessionLifecycle::Faulted;
  bool busy = false;
  bool mounted = false;
  bool mountSucceeds = false;
  unsigned attempts = 0;

  void setLifecycle(pp::SessionLifecycle value) { lifecycle = value; }
  bool recoveryAllowed() const {
    return lifecycle == pp::SessionLifecycle::Ready || lifecycle == pp::SessionLifecycle::Finished;
  }
  bool available() const { return mounted; }
  Lease lock() { return {!busy}; }
  bool recover() { ++attempts; return mounted = mountSucceeds; }
};
}

int main() {
  pp::SettledSdRecovery service;
  Owner owner;
  unsigned resolutions = 0;
  bool recovered = false;
  auto notify = [&](bool result) { ++resolutions; recovered = result; };
  service.tick(owner, pp::SessionLifecycle::Racing, notify);
  assert(owner.attempts == 0 && resolutions == 0);
  owner.busy = true;
  service.tick(owner, pp::SessionLifecycle::Ready, notify);
  assert(owner.attempts == 0 && resolutions == 0);
  owner.busy = false;
  service.tick(owner, pp::SessionLifecycle::Ready, notify);
  service.tick(owner, pp::SessionLifecycle::Ready, notify);
  assert(owner.attempts == 1 && resolutions == 1 && !recovered);
  owner.mountSucceeds = true;
  service.tick(owner, pp::SessionLifecycle::Finished, notify);
  service.tick(owner, pp::SessionLifecycle::Ready, notify);
  assert(owner.attempts == 2 && resolutions == 2 && recovered);
}

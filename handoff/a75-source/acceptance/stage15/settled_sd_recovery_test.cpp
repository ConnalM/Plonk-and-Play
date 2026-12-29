#include "pp/settled_sd_recovery.h"
#include <cassert>
#include <cstdio>

using namespace pp;

class FakeOwner {
 public:
  struct Lease { explicit operator bool() const { return true; } };
  void setLifecycle(SessionLifecycle value) { lifecycle=value; }
  bool recoveryAllowed() const { return allowed; }
  bool available() const { return mounted; }
  Lease lock() { ++locks; return Lease{}; }
  bool recover() {
    ++attempts;
    if (mountSucceeds) mounted=true;
    return mounted;
  }
  bool allowed=true;
  bool mounted=false;
  bool mountSucceeds=false;
  unsigned attempts=0,locks=0;
  SessionLifecycle lifecycle=SessionLifecycle::Faulted;
};

int main() {
  SettledSdRecovery recovery;
  FakeOwner owner;
  unsigned callbacks=0,successfulCallbacks=0;
  auto consume=[&](bool recovered){++callbacks;if(recovered)++successfulCallbacks;};

  recovery.tick(owner,SessionLifecycle::Ready,100,consume);
  assert(owner.attempts==1 && callbacks==1 && successfulCallbacks==0);
  recovery.tick(owner,SessionLifecycle::Ready,100+SettledSdRecovery::RetryIntervalUs-1,consume);
  assert(owner.attempts==1);
  owner.mountSucceeds=true;
  recovery.tick(owner,SessionLifecycle::Ready,100+SettledSdRecovery::RetryIntervalUs,consume);
  assert(owner.attempts==2 && callbacks==2 && successfulCallbacks==1 && owner.available());
  recovery.tick(owner,SessionLifecycle::Ready,100+2*SettledSdRecovery::RetryIntervalUs,consume);
  assert(owner.attempts==2); // A mounted card is not repeatedly reconstructed.

  owner.mounted=false;
  owner.mountSucceeds=false;
  recovery.tick(owner,SessionLifecycle::Starting,100+2*SettledSdRecovery::RetryIntervalUs+1,consume);
  assert(owner.attempts==3); // Lifecycle change permits one bounded immediate retry.
  assert(!owner.available());
  std::puts("settled_sd_recovery_test: PASS");
}

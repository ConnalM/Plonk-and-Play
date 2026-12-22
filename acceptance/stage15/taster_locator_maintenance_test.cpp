#include "pp/taster_locator_maintenance.h"
#include <cassert>
#include <string_view>

using namespace pp::locator_maintenance;

struct Store {
  Address value = ObsoleteCore;
  Read status = Read::Found;
  bool eraseOk = true;
  bool commitOk = true;
  bool deletionVisible = true;
  unsigned erases = 0;
  unsigned commits = 0;

  Read read(Address& out) {
    out = value;
    return status;
  }
  bool erase() {
    ++erases;
    return eraseOk;
  }
  bool commit() {
    ++commits;
    if (commitOk && deletionVisible) status = Read::Missing;
    return commitOk;
  }
};

int main() {
  Trigger trigger;
  for (char c : std::string_view("FORGET OBSOLETE CORE EXTRA\r\nFORGET OBSOLETE CORE"))
    assert(!trigger.accept(c));
  assert(trigger.accept('\r'));
  for (char c : std::string_view("\nFORGET OBSOLETE CORE\r")) assert(!trigger.accept(c));
  Trigger lf;
  for (char c : std::string_view(Command)) assert(!lf.accept(c));
  assert(lf.accept('\n'));

  Store store;
  assert(forgetObsoleteCore(store) == Result::Cleared);
  assert(forgetObsoleteCore(store) == Result::AlreadyAbsent);
  assert(store.erases == 1 && store.commits == 1);

  Store replacement;
  replacement.value[0] = 0x16;
  assert(forgetObsoleteCore(replacement) == Result::UnexpectedLocator);
  assert(replacement.erases == 0 && replacement.commits == 0);
  Store badRead;
  badRead.status = Read::Error;
  assert(forgetObsoleteCore(badRead) == Result::ReadFailed);
  assert(badRead.erases == 0 && badRead.commits == 0);
  Store badErase;
  badErase.eraseOk = false;
  assert(forgetObsoleteCore(badErase) == Result::EraseFailed);
  assert(badErase.erases == 1 && badErase.commits == 0);
  Store badCommit;
  badCommit.commitOk = false;
  assert(forgetObsoleteCore(badCommit) == Result::CommitFailed);
  assert(badCommit.erases == 1 && badCommit.commits == 1);
  Store badVerify;
  badVerify.deletionVisible = false;
  assert(forgetObsoleteCore(badVerify) == Result::VerifyFailed);
  assert(badVerify.erases == 1 && badVerify.commits == 1);
}

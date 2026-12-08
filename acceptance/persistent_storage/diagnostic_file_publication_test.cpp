#include <cassert>
#include <map>
#include <string>

#include "pp/diagnostic_file_publication.h"

struct Owner {
  std::map<std::string, int> files;
  std::string blockedRename;
  bool settled = true;
  int published = 0;
  bool restoredBackup = false;

  bool missing(const char* path) const { return files.count(path) == 0; }
  bool remove(const char* path) { return files.erase(path) == 1; }
  bool rename(const char* from, const char* to) {
    if (blockedRename == from || missing(from) || !missing(to)) return false;
    files[to] = files.at(from);
    files.erase(from);
    return true;
  }
  bool recoveryAllowed() const { return settled; }
  bool scan(const char* path, bool publish) {
    if (missing(path) || files.at(path) <= 0) return false;
    if (publish) published = files.at(path);
    return true;
  }
  bool compact() {
    return pp::diagnostic::publishCompaction(*this, "primary", "backup", "temp",
        [this](const char* path, bool publish) { return scan(path, publish); });
  }
  bool recover() {
    return pp::diagnostic::recoverPublication(*this, "primary", "backup", "damaged",
        [this](const char* path, bool publish) { return scan(path, publish); }, restoredBackup);
  }
};

int main() {
  Owner owner;
  owner.files = {{"primary", 256}, {"backup", 240}, {"temp", 255}};
  auto firstRenameFailure = owner;
  firstRenameFailure.blockedRename = "primary";
  assert(!firstRenameFailure.compact());
  assert(firstRenameFailure.recover() && firstRenameFailure.published == 256);

  auto secondRenameFailure = owner;
  secondRenameFailure.blockedRename = "temp";
  assert(!secondRenameFailure.compact());
  assert(secondRenameFailure.missing("primary"));
  secondRenameFailure.settled = false;
  assert(!secondRenameFailure.recover());
  secondRenameFailure.settled = true;
  assert(secondRenameFailure.recover() && secondRenameFailure.published == 256);

  assert(owner.compact() && owner.published == 255);
  assert(owner.files.at("backup") == 256);
  assert(owner.recover() && owner.published == 255 && !owner.restoredBackup);
  owner.files["primary"] = -1;
  assert(owner.recover() && owner.published == 256);
  assert(owner.restoredBackup && owner.files.at("damaged") == -1);

  Owner onlyTemp;
  onlyTemp.files["temp"] = 255;
  assert(!onlyTemp.recover() && onlyTemp.files.at("temp") == 255);
  Owner badTemp;
  badTemp.files = {{"primary", 256}, {"backup", 240}, {"temp", -1}};
  assert(!badTemp.compact());
  assert(badTemp.files.at("primary") == 256 && badTemp.files.at("backup") == 240);
}

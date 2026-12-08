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
  bool recoverManaged(bool migrationManaged) {
    return pp::diagnostic::recoverPublication(*this, "primary", "backup", "damaged",
        [this](const char* path, bool publish) { return scan(path, publish); },
        migrationManaged,
        [this](const char* path) { return !missing(path) && files.at(path) == 1; },
        restoredBackup);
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

  // After allocator-managed migration, a retained v1 backup cannot restore
  // because it cannot contain the exposed sequence high-water mark.
  Owner migratedLegacyBackup;
  migratedLegacyBackup.files["backup"] = 1; // v1
  assert(!migratedLegacyBackup.recoverManaged(true));
  assert(migratedLegacyBackup.files.at("backup") == 1);
  assert(!migratedLegacyBackup.restoredBackup);

  // A v2 backup remains recoverable under the same durable migration marker.
  Owner migratedV2Backup;
  migratedV2Backup.files["backup"] = 2; // v2
  assert(migratedV2Backup.recoverManaged(true));
  assert(migratedV2Backup.restoredBackup && migratedV2Backup.published == 2);

  // Before migration has been committed, a genuine legacy v1 backup remains
  // eligible for the existing legacy recovery path.
  Owner preMigrationLegacyBackup;
  preMigrationLegacyBackup.files["backup"] = 1;
  assert(preMigrationLegacyBackup.recoverManaged(false));
  assert(preMigrationLegacyBackup.restoredBackup &&
         preMigrationLegacyBackup.published == 1);
}

#pragma once

namespace pp::diagnostic {

// The caller holds the physical owner lease. Retain the previous committed
// file until a complete replacement has been verified and published.
template<class Owner, class Scan>
bool publishCompaction(Owner& owner, const char* primary, const char* backup,
                       const char* temporary, Scan scan) {
  return scan(temporary, false) && scan(primary, false) &&
         (owner.missing(backup) || owner.remove(backup)) &&
         owner.rename(primary, backup) && owner.rename(temporary, primary) &&
         scan(primary, true);
}

template<class Owner, class Scan>
bool recoverPublication(Owner& owner, const char* primary, const char* backup,
                        const char* damaged, Scan scan,
                        bool& restoredBackup) {
  restoredBackup = false;
  if (scan(primary, true))
    return true;
  if (!owner.recoveryAllowed() || !scan(backup, false))
    return false;
  if (!owner.missing(primary) &&
      (!owner.missing(damaged) || !owner.rename(primary, damaged)))
    return false;
  restoredBackup = owner.rename(backup, primary) && scan(primary, true);
  return restoredBackup;
}

// Once a legacy stream has been admitted to the durable allocator, an old v1
// backup is no longer a safe recovery source: it cannot carry the sequence
// high-water mark. The caller persists migrationManaged before publishing v2.
// A v2 backup remains eligible and is still checked by the normal scanner.
template<class Owner, class Scan, class IsLegacy>
bool recoverPublication(Owner& owner, const char* primary, const char* backup,
                        const char* damaged, Scan scan, bool migrationManaged,
                        IsLegacy isLegacy, bool& restoredBackup) {
  restoredBackup = false;
  if (scan(primary, true))
    return true;
  if (migrationManaged && !owner.missing(backup) && isLegacy(backup))
    return false;
  return recoverPublication(owner, primary, backup, damaged, scan, restoredBackup);
}

} // namespace pp::diagnostic

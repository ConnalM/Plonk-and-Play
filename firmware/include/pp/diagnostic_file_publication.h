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

} // namespace pp::diagnostic

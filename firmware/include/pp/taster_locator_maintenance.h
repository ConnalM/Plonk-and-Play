#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace pp::locator_maintenance {
using Address = std::array<std::uint8_t, 6>;
inline constexpr Address ObsoleteCore{0x14, 0xC1, 0x9F, 0x3A, 0x91, 0x51};
inline constexpr char Command[] = "FORGET OBSOLETE CORE";

class Trigger {
public:
  bool accept(char byte) {
    if (used_) return false;
    if (byte == '\r' || byte == '\n') {
      used_ = !invalid_ && count_ == sizeof(Command) - 1;
      count_ = 0;
      invalid_ = false;
      return used_;
    }
    if (count_ == sizeof(Command) - 1 || byte != Command[count_]) {
      invalid_ = true;
    } else {
      ++count_;
    }
    return false;
  }

private:
  std::size_t count_ = 0;
  bool invalid_ = false;
  bool used_ = false;
};

enum class Read { Found, Missing, Error };
enum class Result { Cleared, AlreadyAbsent, ReadFailed, UnexpectedLocator, EraseFailed, CommitFailed, VerifyFailed };

template <typename Store>
Result forgetObsoleteCore(Store& store) {
  Address current{};
  switch (store.read(current)) {
    case Read::Missing: return Result::AlreadyAbsent;
    case Read::Error: return Result::ReadFailed;
    case Read::Found: break;
  }
  if (current != ObsoleteCore) return Result::UnexpectedLocator;
  if (!store.erase()) return Result::EraseFailed;
  if (!store.commit()) return Result::CommitFailed;
  return store.read(current) == Read::Missing ? Result::Cleared : Result::VerifyFailed;
}
}  // namespace pp::locator_maintenance

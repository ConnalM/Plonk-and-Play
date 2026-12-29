#if defined(PP_S5_LINK_CHECK)
#include "pp/s5_link_check.h"
namespace pp::s5 {
const BootFacts& localBoot() {
  // No approved commissioning source or device root on this profile.
  static constexpr BootFacts denied{};
  return denied;
}
}
#endif

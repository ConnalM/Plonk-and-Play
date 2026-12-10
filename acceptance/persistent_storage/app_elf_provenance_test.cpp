#include <cassert>
#include <cstring>
#include "pp/app_elf_provenance.h"

int main() {
  uint8_t digest[32]{};
  char output[65]{};
  assert(!pp::encodeAppElfSha256(digest, output));
  for (unsigned i = 0; i < 32; ++i) digest[i] = static_cast<uint8_t>(i * 8 + 7);
  assert(pp::encodeAppElfSha256(digest, output));
  assert(std::strcmp(output,
      "070f171f272f373f474f575f676f777f878f979fa7afb7bfc7cfd7dfe7eff7ff") == 0);
}

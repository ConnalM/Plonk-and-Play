
#include <cassert>
#include <cstring>

#include "pp/signed_update_envelope.h"

namespace {
bool beginPayload(void* sink, size_t) {
  ++*static_cast<unsigned*>(sink);
  return true;
}
bool writePayload(void*, const uint8_t*, size_t) { return true; }

void checkTarget(const char* board, pp::SignedEnvelopeResult expected) {
  constexpr char product[] = "plonk-and-play";
  constexpr char build[] = "bench";
  uint8_t package[128]{};
  const size_t signatureSize = 1;
  const size_t headerSize = 52 + strlen(product) + strlen(board) + strlen(build) + signatureSize;
  memcpy(package, "PPU1", 4);
  package[4] = 1;
  package[5] = static_cast<uint8_t>(headerSize);
  package[7] = strlen(product);
  package[8] = strlen(board);
  package[9] = strlen(build);
  package[14] = 1;
  package[50] = signatureSize;
  memcpy(package + 52, product, strlen(product));
  memcpy(package + 52 + strlen(product), board, strlen(board));
  memcpy(package + 52 + strlen(product) + strlen(board), build, strlen(build));

  unsigned opens = 0;
  pp::SignedFirmwareEnvelopeVerifier verifier;
  assert(verifier.begin(headerSize + 1, product, "core-esp32s3-devkitc-1-n16r8") ==
         pp::SignedEnvelopeResult::Ok);
  assert(verifier.consume(package, headerSize + 1, &opens, beginPayload, writePayload) == expected);
  assert(opens == (expected == pp::SignedEnvelopeResult::Ok ? 1u : 0u));
}
}

int main() {
  checkTarget("esp32-8048s070", pp::SignedEnvelopeResult::BoardMismatch);
  checkTarget("core-esp32s3-devkitc-1-n16r8", pp::SignedEnvelopeResult::Ok);
}

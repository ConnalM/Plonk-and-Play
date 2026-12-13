#pragma once
#include <stddef.h>
#include <stdint.h>

namespace pp::diagnostic {

// Input already consumed the header and the verified oldest frame. Keep the
// original header in the first block. Publication still validates both files.
constexpr size_t RollBlockBytes = 4096;
constexpr uint32_t RollCopyBudgetMs = 500;

template<class Input, class Output, class Clock>
bool copyRetainedFrames(Input& input, Output& output, uint8_t* block,
                        size_t header, size_t remaining, Clock now) {
  if (!block || !header || header >= RollBlockBytes) return false;
  const uint32_t start = now();
  const auto late = [&] { return uint32_t(now() - start) >= RollCopyBudgetMs; };
  do {
    const size_t room = RollBlockBytes - header;
    const size_t take = remaining < room ? remaining : room;
    if (late() || (take && input.read(block + header, take) != take) ||
        late() || output.write(block, header + take) != header + take || late())
      return false;
    remaining -= take;
    header = 0;
  } while (remaining);
  return true;
}
} // namespace pp::diagnostic

#include <cassert>
#include <cstring>
#include "pp/mug_catalog.h"
#include "pp/sd_slot_filename.h"

int main() {
  using namespace pp::sd_slot_filename;
  char filename[Capacity]{};
  for (unsigned slot = 0; slot <= pp::MugCatalog::StagingSlot; ++slot) {
    format(filename, slot, Kind::Committed);
    const char* extension = std::strchr(filename, '.');
    assert(extension && extension - filename <= 8 && std::strcmp(extension, ".bin") == 0);
    assert(!isTemporary(filename));
    format(filename, slot, Kind::Temporary);
    extension = std::strchr(filename, '.');
    assert(extension && extension - filename <= 8 && std::strcmp(extension, ".tmp") == 0);
    assert(isTemporary(filename));
  }
  format(filename, pp::MugCatalog::CatalogSlotA, Kind::Committed);
  assert(std::strcmp(filename, "slot-210.bin") == 0);
  format(filename, pp::MugCatalog::CatalogSlotB, Kind::Committed);
  assert(std::strcmp(filename, "slot-211.bin") == 0);
  format(filename, pp::MugCatalog::StagingSlot, Kind::Temporary);
  assert(std::strcmp(filename, "slot-212.tmp") == 0);

  assert(isTemporary("/pp-p1/SLOT-212.TMP"));
  assert(isTemporary("/pp-p1/slot-212.bin.tmp"));
  assert(!isTemporary("old-slot-212.tmp"));
  assert(!isTemporary("slot-other.tmp"));
  assert(!isTemporary("slot-212.txt.tmp"));
  assert(!isTemporary("/pp-p1/slot-210.bin"));
  assert(!isTemporary(nullptr));
}

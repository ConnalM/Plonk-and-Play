#include <cassert>
#include <initializer_list>
#include "pp/diagnostic_sequence_reservation.h"

using namespace pp::diagnostic;

struct Store {
  BoundaryCopy copies[2]{};
  unsigned calls = 0;
  unsigned failAt = 0;
  bool ambiguous = false;
  bool removeBeforeFailure = false;

  BoundaryCopy read(unsigned index) const { return copies[index]; }
  bool publish(unsigned index, SequenceBoundary value) {
    ++calls;
    if (calls == failAt) {
      if (removeBeforeFailure)
        copies[index] = {BoundaryState::Missing, {}};
      else if (ambiguous)
        copies[index] = {BoundaryState::Valid, value};
      return false;
    }
    copies[index] = {BoundaryState::Valid, value};
    return true;
  }
};

int main() {
  // On-disk metadata codec is fixed-width, versioned and checksummed.
  uint8_t bytes[SequenceBoundaryCodec::Size]{};
  SequenceBoundary original{17, 70000}, decoded{};
  SequenceBoundaryCodec::encode(original, bytes);
  assert(SequenceBoundaryCodec::decode(bytes, sizeof(bytes), decoded));
  assert(decoded.generation == original.generation);
  assert(decoded.through == original.through);
  assert(!SequenceBoundaryCodec::decode(bytes, sizeof(bytes) - 1, decoded));
  bytes[9] ^= 0x40;
  assert(!SequenceBoundaryCodec::decode(bytes, sizeof(bytes), decoded));

  // First migration/virgin allocation starts strictly above observed history.
  Store store;
  DurableSequenceReservation first;
  assert(first.reserve(store, 42, true));
  assert(first.floor() == 42 && first.limit() == 42 + DurableSequenceReservation::Block);
  assert(!first.permits(42));
  assert(first.permits(43) && first.permits(first.limit()));
  assert(!first.permits(first.limit() + 1));
  const unsigned writesAfterReservation = store.calls;

  // Reboot skips the entire previous range, including unused values.
  DurableSequenceReservation reboot;
  assert(reboot.reserve(store, 43, false));
  assert(reboot.floor() == first.limit());
  assert(reboot.permits(first.limit() + 1));
  assert(!reboot.permits(44));

  // A restored older records file cannot pull the durable watermark backwards.
  DurableSequenceReservation restoredBackup;
  assert(restoredBackup.reserve(store, 40, false));
  assert(restoredBackup.floor() == reboot.limit());

  // The append-time allocator is pure RAM: checking exhaustion performs no I/O.
  const unsigned beforeExhaustionCheck = store.calls;
  assert(!restoredBackup.permits(restoredBackup.limit() + 1));
  assert(store.calls == beforeExhaustionCheck);
  assert(writesAfterReservation == 3); // two initial copies plus first reservation

  // Interrupt every initial metadata publication boundary, both before
  // and after the store may have committed the bytes.
  for (unsigned cut = 1; cut <= 3; ++cut) {
    for (bool ambiguousCommit : {false, true}) {
      Store initial;
      initial.failAt = cut;
      initial.ambiguous = ambiguousCommit;
      DurableSequenceReservation interrupted;
      assert(!interrupted.reserve(initial, 0, true));
      assert(!interrupted.ready());
      initial.failAt = 0;
      DurableSequenceReservation afterPowerLoss;
      const bool recovered = afterPowerLoss.reserve(initial, 0, true);
      if (cut == 1 && !ambiguousCommit) {
        assert(recovered); // no metadata reached durable storage
      } else if (cut == 2 && ambiguousCommit) {
        assert(recovered); // both baseline copies are identical; no range was exposed
      } else if (cut == 3 && !ambiguousCommit) {
        assert(recovered); // both baseline copies survived; next range was not committed
        assert(afterPowerLoss.floor() == 0);
      } else if (cut == 3 && ambiguousCommit) {
        assert(recovered);
        assert(afterPowerLoss.floor() == DurableSequenceReservation::Block);
      } else {
        assert(!recovered); // one-copy or uncertain initial state fails closed
      }
    }
  }

  // Failed publication without an observable commit can reuse only the
  // unexposed candidate range; all previously exposed values remain skipped.
  Store ordinaryFailure = store;
  ordinaryFailure.failAt = ordinaryFailure.calls + 1;
  DurableSequenceReservation failed;
  assert(!failed.reserve(ordinaryFailure, 42, false));
  assert(!failed.ready());
  ordinaryFailure.failAt = 0;
  DurableSequenceReservation retry;
  assert(retry.reserve(ordinaryFailure, 42, false));
  assert(retry.floor() == restoredBackup.limit());

  // Ambiguous publication may have committed. Reboot must skip that range too.
  Store ambiguousFailure = store;
  ambiguousFailure.failAt = ambiguousFailure.calls + 1;
  ambiguousFailure.ambiguous = true;
  DurableSequenceReservation ambiguous;
  assert(!ambiguous.reserve(ambiguousFailure, 42, false));
  ambiguousFailure.failAt = 0;
  DurableSequenceReservation afterAmbiguous;
  assert(afterAmbiguous.reserve(ambiguousFailure, 42, false));
  assert(afterAmbiguous.floor() == restoredBackup.limit() + DurableSequenceReservation::Block);

  // Removal/rename interruption leaves one copy; fail closed rather than
  // guessing whether the missing copy carried a later allocation.
  Store removed = store;
  removed.failAt = removed.calls + 1;
  removed.removeBeforeFailure = true;
  DurableSequenceReservation interruptedRename;
  assert(!interruptedRename.reserve(removed, 42, false));
  removed.failAt = 0;
  DurableSequenceReservation failClosed;
  assert(!failClosed.reserve(removed, 42, false));

  Store corrupt = store;
  corrupt.copies[0].state = BoundaryState::Invalid;
  DurableSequenceReservation invalidCopy;
  assert(!invalidCopy.reserve(corrupt, 42, false));
  Store missingPeer = store;
  missingPeer.copies[1].state = BoundaryState::Missing;
  DurableSequenceReservation missingCopy;
  assert(!missingCopy.reserve(missingPeer, 42, true));
  Store virgin;
  DurableSequenceReservation noLegacyApproval;
  assert(!noLegacyApproval.reserve(virgin, 42, false));

  // Never accept an observed record above the durable reservation.
  DurableSequenceReservation ahead;
  assert(!ahead.reserve(store, restoredBackup.limit() + 1, false));

  // Generation and watermark relationships must be exact and overflow-safe.
  Store gap = store;
  gap.copies[0].value.generation += 10;
  DurableSequenceReservation generationGap;
  assert(!generationGap.reserve(gap, 42, false));
  Store wrongStep = store;
  if (wrongStep.copies[0].value.generation > wrongStep.copies[1].value.generation)
    ++wrongStep.copies[0].value.through;
  else
    ++wrongStep.copies[1].value.through;
  DurableSequenceReservation invalidStep;
  assert(!invalidStep.reserve(wrongStep, 42, false));
  Store overflow;
  DurableSequenceReservation nearOverflow;
  assert(!nearOverflow.reserve(overflow, UINT64_MAX - 1, true));
}

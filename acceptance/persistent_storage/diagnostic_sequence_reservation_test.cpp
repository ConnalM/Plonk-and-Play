#include <cassert>
#include <vector>
#include "pp/diagnostic_sequence_reservation.h"
using namespace pp::diagnostic;
struct Store {
  BoundaryCopy copies[2]{};
  unsigned calls=0, failAt=0;
  bool ambiguous=false;
  BoundaryCopy read(unsigned i) const { return copies[i]; }
  bool publish(unsigned i, SequenceBoundary v) {
    ++calls;
    if (calls == failAt) {
      if (ambiguous) copies[i]={BoundaryState::Valid,v};
      return false;
    }
    copies[i]={BoundaryState::Valid,v};
    return true;
  }
};
int main() {
  Store s;
  DurableSequenceReservation a;
  assert(a.reserve(s,42,true));
  assert(a.floor()==42 && a.limit()==4138);
  assert(!a.permits(42) && a.permits(43) && a.permits(4138) && !a.permits(4139));
  DurableSequenceReservation b;
  assert(b.reserve(s,40,false)); // older restored record backup
  assert(b.floor()==4138 && b.permits(4139) && !b.permits(43));
  auto good=s;
  for(unsigned cut=1;cut<=3;++cut) {
    for(bool ambiguous : {false,true}) {
      Store virgin; virgin.failAt=cut; virgin.ambiguous=ambiguous;
      DurableSequenceReservation interrupted;
      assert(!interrupted.reserve(virgin,0,true));
      assert(!interrupted.ready() && !interrupted.permits(1));
      virgin.failAt=0;
      DurableSequenceReservation reboot;
      if (reboot.reserve(virgin,0,true)) assert(reboot.permits(reboot.floor()+1));
    }
  }
  for(bool ambiguous : {false,true}) {
    auto interrupted=good; interrupted.failAt=interrupted.calls+1; interrupted.ambiguous=ambiguous;
    DurableSequenceReservation c;
    assert(!c.reserve(interrupted,42,false));
    assert(!c.ready());
    interrupted.failAt=0;
    assert(c.reserve(interrupted,42,false));
    assert(c.floor()>=b.limit());
    if(ambiguous) assert(c.floor()==b.limit()+DurableSequenceReservation::Block);
  }
  auto bad=good; bad.copies[0].state=BoundaryState::Invalid;
  assert(!a.reserve(bad,42,false));
  bad=good; bad.copies[1].state=BoundaryState::Missing;
  assert(!a.reserve(bad,42,true));
  Store missing; assert(!a.reserve(missing,42,false));
  assert(!a.reserve(good,b.limit()+1,false));
  Store overflow; assert(!a.reserve(overflow,UINT64_MAX-1,true));
  auto gap=good; gap.copies[0].value.generation+=10;
  assert(!a.reserve(gap,42,false));
}

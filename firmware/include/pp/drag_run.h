#pragma once
#include "core.h"

namespace pp {
enum class DragTree { Sportsman, Pro };
enum class DragLight { Off, Amber1, Amber2, Amber3, AllAmber, Green, Red };

struct DragRun {
  Time treeStart=0, go=0, launch=0, finish=0;
  int64_t reactionUs=0;
  Time elapsedUs=0;
  bool red=false, sealed=false;
  DragTree tree=DragTree::Sportsman;

  DragLight light(Time now) const {
    if (!go || now<treeStart) return DragLight::Off;
    if (red) return DragLight::Red;
    if (now>=go) return DragLight::Green;
    if (tree==DragTree::Pro) return DragLight::AllAmber;
    const Time step=(go-treeStart)/3;
    const Time elapsed=now-treeStart;
    if (elapsed<step) return DragLight::Amber1;
    return elapsed<2*step ? DragLight::Amber2 : DragLight::Amber3;
  }

  bool crossing(const Message& event, InputIdentity start, InputIdentity end) {
    const Time at=event.relevantTime;
    if (!go || at<treeStart || finish) return false;
    if (!launch && event.input==start) {
      launch=at;
      red=at<go;
      reactionUs=red ? -int64_t(go-at) : int64_t(at-go);
    } else if (launch && at>launch && event.input==end) {
      finish=at;
      elapsedUs=finish-launch;
      return true;
    }
    return false;
  }
};
}

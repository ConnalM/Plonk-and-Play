#pragma once
#include "race_engine.h"

#ifdef PP_TIMED_STAGE_ENGINEERING
namespace pp {

// Host engineering bounds. The Director supplies a frozen roster and stage
// cards. Only settled results from the next slot advance the event.
class TimedStageEvent {
public:
  static constexpr unsigned MaxMugs=4, MaxStages=4, MaxAttempts=4;
  enum class Order { Round, Racer, MugFirst };
  enum class Dnf { Unset, Fixed, SlowestPlus, Exclude };
  struct Card {
    unsigned attempts=1;
    bool best=false, allowRetry=false;
    Dnf fallback=Dnf::Unset;
    Time fixed=0, extra=0;
  };
  struct Plan {
    unsigned mugs=0, stages=0;
    uint32_t roster[MaxMugs]{};
    Card cards[MaxStages]{};
    Order order=Order::Round;
  };
  struct Place {
    bool excluded=false;
    Time total=0, gap=0;
    unsigned rank=0;
  };
  enum class Status { Pending, Classified, ComparatorDecision, Overflow };
  struct Slot { uint32_t mug=0, stage=0, attempt=0; };

  explicit TimedStageEvent(const Plan& p): plan_(p) {
    if (!p.mugs || p.mugs>MaxMugs || !p.stages || p.stages>MaxStages ||
        p.order>Order::MugFirst) return;
    for (unsigned i=0;i<p.mugs;++i) {
      if (!p.roster[i]) return;
      for (unsigned j=0;j<i;++j) if (p.roster[i]==p.roster[j]) return;
    }
    for (unsigned i=0;i<p.stages;++i) {
      const auto& c=p.cards[i];
      if (!c.attempts || c.attempts>MaxAttempts || c.fallback==Dnf::Unset ||
          c.fallback>Dnf::Exclude || (c.fallback!=Dnf::Exclude && !c.fixed)) return;
    }
    valid_=true;
  }

  bool valid() const { return valid_; }
  bool complete() const { return valid_ && stage_==plan_.stages; }
  Slot next() const {
    if (!valid_ || complete()) return {};
    return {plan_.roster[mug_],stage_+1,attempt_+1};
  }

  // retry is an explicit Director decision. Discarded DNFs consume a
  // controller session, never an additional scoring slot.
  bool accept(const RaceEngineModule& engine, bool retry=false) {
    const auto& a=engine.stageAttempt();
    if (engine.faulted() || !engine.complete() || !engine.simulatedSession()) return false;
    const auto slot=next();
    if (!slot.mug || !a.sealed || a.session<=lastSession_ ||
        a.mug!=slot.mug || a.stage!=slot.stage || a.attempt!=slot.attempt ||
        (retry && (!a.dnf || !plan_.cards[stage_].allowRetry))) return false;
    lastSession_=a.session;
    if (retry) return true;
    runs_[stage_][mug_][attempt_]={a.raw,a.adjusted,a.dnf};
    advance();
    return true;
  }

  // Pass a one-based stage for its own table, or zero for the event.
  // Never compare partial totals across racers.
  Status classify(Place (&out)[MaxMugs], unsigned stage=0) const {
    for (auto& entry:out) entry={};
    if (!valid_ || stage>plan_.stages) return Status::Pending;
    if (!complete() && (!stage || plan_.order==Order::MugFirst || stage>stage_))
      return Status::Pending;
    Place scores[MaxMugs]{};
    for (unsigned s=stage ? stage-1 : 0;s<(stage ? stage : plan_.stages);++s) {
      const auto& c=plan_.cards[s];
      Time slowRaw=0, slowAdjusted=0;
      for (unsigned i=0;i<plan_.mugs;++i)
        for (unsigned j=0;j<c.attempts;++j) {
          const auto& r=runs_[s][i][j];
          if (r.dnf) continue;
          if (r.raw>slowRaw) slowRaw=r.raw;
          if (r.adjusted>slowAdjusted) slowAdjusted=r.adjusted;
        }
      for (unsigned i=0;i<plan_.mugs;++i) {
        Time subtotal=0;
        unsigned failures=0;
        for (unsigned j=0;j<c.attempts;++j) {
          const auto& r=runs_[s][i][j];
          if (r.dnf) { ++failures; continue; }
          if (c.best) {
            if (!subtotal || r.adjusted<subtotal) subtotal=r.adjusted;
          } else if (!add(subtotal,r.adjusted)) return Status::Overflow;
        }
        if (c.best) failures=subtotal ? 0 : 1;
        if (failures && c.fallback==Dnf::Exclude) scores[i].excluded=true;
        else if (failures) {
          Time substitute=c.fixed;
          if (c.fallback==Dnf::SlowestPlus && slowRaw) {
            // Frozen text does not specify raw vs adjusted comparator.
            if (slowRaw!=slowAdjusted) return Status::ComparatorDecision;
            substitute=slowRaw;
            if (!add(substitute,c.extra)) return Status::Overflow;
          }
          for (unsigned j=0;j<failures;++j)
            if (!add(subtotal,substitute)) return Status::Overflow;
        }
        if (!add(scores[i].total,subtotal)) return Status::Overflow;
      }
    }
    for (unsigned i=0;i<plan_.mugs;++i) {
      if (scores[i].excluded) { out[i].excluded=true; continue; }
      auto& row=out[i];
      row.total=scores[i].total;
      row.rank=1;
      Time leader=row.total;
      for (unsigned j=0;j<plan_.mugs;++j) {
        const auto& other=scores[j];
        if (other.excluded || other.total>=row.total) continue;
        ++row.rank;
        if (other.total<leader) leader=other.total;
      }
      row.gap=row.total-leader;
    }
    return Status::Classified;
  }

private:
  struct Run { Time raw=0, adjusted=0; bool dnf=false; };
  const Plan plan_;
  Run runs_[MaxStages][MaxMugs][MaxAttempts]{};
  unsigned mug_=0, stage_=0, attempt_=0;
  uint32_t lastSession_=0;
  bool valid_=false;

  static bool add(Time& total, Time amount) {
    if (amount>UINT64_MAX-total) return false;
    total+=amount;
    return true;
  }
  void advance() {
    if (plan_.order==Order::Round) {
      if (++mug_<plan_.mugs) return;
      mug_=0;
      if (++attempt_<plan_.cards[stage_].attempts) return;
      attempt_=0;
      ++stage_;
      return;
    }
    if (++attempt_<plan_.cards[stage_].attempts) return;
    attempt_=0;
    if (plan_.order==Order::MugFirst) {
      if (++stage_==plan_.stages && ++mug_<plan_.mugs) stage_=0;
    } else if (++mug_==plan_.mugs) {
      mug_=0;
      ++stage_;
    }
  }
};
} // namespace pp
#endif

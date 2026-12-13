#pragma once
#if defined(PP_TIMED_STAGE_ENGINEERING) && defined(PP_DRAG_ENGINEERING)
#include "persistent_storage.h"

namespace pp {
// Single settled attempt, independent of circuit classifications and PBs.
// Only the active mode's fields are on the wire. V1 implies Loop or Sportsman.
struct ArchivedRun {
  uint32_t session=0;
  RaceEntryDefinition entry{};
  SessionMode mode=SessionMode::None;
  uint32_t target=0;
  RaceEngineModule::StageAttempt loop{};
  DragRun drag{};
};

class RunHistoryCodec {
  using Wire=VersionedResultCodec;
  static constexpr uint32_t Magic=0x314e5552; // RUN1, little endian
  static constexpr uint16_t Version=1;

  static bool validLoop(const ArchivedRun& r) {
    const auto& a=r.loop;
    if(!a.sealed || a.warning || !a.stage || !a.attempt || a.session!=r.session ||
       a.mug!=r.entry.mugId || !r.target || r.target>StageSplitCapacity) return false;
    if(a.dnf) return !a.start && !a.finish && !a.raw && !a.splitCount && !a.penalty && !a.adjusted;
    if(!a.start || a.finish<=a.start || a.raw!=a.finish-a.start ||
       a.penalty>UINT64_MAX-a.raw || a.adjusted!=a.raw+a.penalty ||
       a.splitCount!=r.target) return false;
    Time remaining=a.raw;
    for(uint32_t i=0;i<a.splitCount;++i) {
      if(!a.splits[i] || a.splits[i]>remaining) return false;
      remaining-=a.splits[i];
    }
    return remaining==0;
  }

  static bool validDrag(const DragRun& d) {
    if(!d.sealed || d.tree!=DragTree::Sportsman || d.go<=d.treeStart ||
       d.launch<d.treeStart || !d.launch || d.finish<=d.launch ||
       d.elapsedUs!=d.finish-d.launch || d.red!=(d.launch<d.go)) return false;
    const auto magnitude=d.red?d.go-d.launch:d.launch-d.go;
    return magnitude<=INT64_MAX && d.reactionUs==(d.red?-int64_t(magnitude):int64_t(magnitude));
  }

public:
  static constexpr size_t MaxBytes=512;
  // Call only with the frozen START definition and its settled engine facts.
  // DragRun carries no session identity. The publisher must bind it at settlement.
  static bool encode(const SessionDefinition& def,const RaceEngineModule::StageAttempt* loop,
                     const DragRun* drag,uint8_t* bytes,size_t capacity,size_t& length) {
    length=0;
    if(!bytes || !def.officialRecordEligible() || def.simulatedSession() ||
       def.entryCount()!=1 || !def.sessionId() || !def.raceEntryId() || !def.mugId()) return false;
    const auto& e=def.entry(0);
    const size_t n=strnlen(e.mugName,sizeof e.mugName);
    if(e.lane!=1 || !n || n>MugNameMaxBytes) return false;
    Wire::Writer w(bytes,capacity);
    w.u32(Magic); w.u16(Version); w.u8(uint8_t(def.mode()));
    w.u32(def.sessionId()); w.u32(e.raceEntryId); w.u32(e.mugId); w.u8(e.lane);
    w.u16(uint16_t(n)); w.put(reinterpret_cast<const uint8_t*>(e.mugName),n);
    if(def.mode()==SessionMode::TimedStage && loop && !drag) {
      const auto& a=*loop;
      const auto& slot=def.stageSlot();
      if(slot.sanction>StageSanction::Dnf ||
         (slot.sanction==StageSanction::Penalty)!=(slot.penaltyUs!=0) ||
         (a.penalty && (!slot.penaltyUs || a.penalty%slot.penaltyUs))) return false;
      if(def.stageFinish()!=InputIdentity{} || a.stage!=def.stageSlot().stage ||
         a.attempt!=def.stageSlot().attempt || (a.dnf && def.stageSlot().sanction!=StageSanction::Dnf) ||
         !validLoop({def.sessionId(),e,def.mode(),def.lapTarget(),a,{}})) return false;
      w.u32(def.lapTarget()); w.u32(a.stage); w.u32(a.attempt); w.u8(a.dnf);
      w.u64(a.start); w.u64(a.finish); w.u64(a.raw); w.u64(a.penalty); w.u64(a.adjusted);
      w.u32(a.splitCount);
      for(uint32_t i=0;i<a.splitCount;++i) w.u64(a.splits[i]);
    } else if(def.mode()==SessionMode::Drag && drag && !loop) {
      const auto& d=*drag;
      if(def.lapTarget() || def.dragTree()!=d.tree || !validDrag(d)) return false;
      w.u64(d.treeStart); w.u64(d.go); w.u64(d.launch); w.u64(d.finish);
      w.u64(d.elapsedUs); w.u8(d.red); w.u64(uint64_t(d.red?-d.reactionUs:d.reactionUs));
    } else return false;
    if(!w.ok()) return false;
    w.u32(Wire::sum(bytes,w.position()));
    if(!w.ok() || w.position()>MaxBytes) return false;
    length=w.position();
    return true;
  }

  static bool decode(const uint8_t* bytes,size_t length,ArchivedRun& out) {
    out={};
    if(!bytes || length<4 || length>MaxBytes ||
       Wire::read32(bytes+length-4)!=Wire::sum(bytes,length-4)) return false;
    Wire::Reader r(bytes,length-4);
    ArchivedRun run{};
    auto& e=run.entry;
    uint32_t magic; uint16_t version,n; uint8_t mode,flag;
    if(!r.u32(magic) || magic!=Magic || !r.u16(version) || version!=Version ||
       !r.u8(mode) || !r.u32(run.session) || !run.session ||
       !r.u32(e.raceEntryId) || !e.raceEntryId || !r.u32(e.mugId) || !e.mugId ||
       !r.u8(e.lane) || e.lane!=1 || !r.u16(n) || !n || n>MugNameMaxBytes ||
       !r.take(reinterpret_cast<uint8_t*>(e.mugName),n) || memchr(e.mugName,0,n)) return false;
    run.mode=SessionMode(mode);
    if(run.mode==SessionMode::TimedStage) {
      auto& a=run.loop;
      a.session=run.session; a.mug=e.mugId; a.sealed=true;
      if(!r.u32(run.target) || !r.u32(a.stage) || !r.u32(a.attempt) ||
         !r.u8(flag) || flag>1 || !r.u64(a.start) || !r.u64(a.finish) ||
         !r.u64(a.raw) || !r.u64(a.penalty) || !r.u64(a.adjusted) ||
         !r.u32(a.splitCount) || a.splitCount>StageSplitCapacity) return false;
      a.dnf=flag;
      for(uint32_t i=0;i<a.splitCount;++i) if(!r.u64(a.splits[i])) return false;
      if(!validLoop(run)) return false;
    } else if(run.mode==SessionMode::Drag) {
      auto& d=run.drag;
      uint64_t magnitude;
      if(!r.u64(d.treeStart) || !r.u64(d.go) || !r.u64(d.launch) || !r.u64(d.finish) ||
         !r.u64(d.elapsedUs) || !r.u8(flag) || flag>1 || !r.u64(magnitude) || magnitude>INT64_MAX) return false;
      d.red=flag; d.sealed=true; d.tree=DragTree::Sportsman;
      d.reactionUs=d.red?-int64_t(magnitude):int64_t(magnitude);
      if(!validDrag(d)) return false;
    } else return false;
    if(r.position()!=length-4) return false;
    out=run;
    return true;
  }
};
} // namespace pp
#endif

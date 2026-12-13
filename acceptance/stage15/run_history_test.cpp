#define PP_TIMED_STAGE_ENGINEERING 1
#define PP_DRAG_ENGINEERING 1
#include "pp/run_history.h"
#include "writable_store.h"
#include <cassert>
#include <cstdio>

using namespace pp;
using Codec=RunHistoryCodec;

static void reseal(uint8_t* b,size_t n) {
  uint32_t hash=2166136261u;
  for(size_t i=0;i<n-4;++i) hash=(hash^b[i])*16777619u;
  for(unsigned i=0;i<4;++i) b[n-4+i]=uint8_t(hash>>(8*i));
}

void seedHistory(WritableStore& storage) {
  uint8_t bytes[Codec::MaxBytes]{};
  size_t length=0;
  uint32_t seq=0;
  ArchivedRun result{};
  ProposedRaceSetup setup{};
  setup.mode=SessionMode::TimedStage;
  setup.entries[0].mugId=42;
  setup.entries[0].startFinish={{90,1},1,InputRole::StartFinish};
  strcpy(setup.entries[0].mugName,"Ada");
  setup.lapTarget=2;
  setup.stageSlot={3,2,StageSanction::Penalty,5000000};
  // Construct frozen definitions directly. Actual START rejects physical modes today.
  assert(!valid(setup));
  SessionDefinition official(setup,11,7,true);
  RaceEngineModule::StageAttempt a{};
  a.session=11; a.mug=42; a.stage=3; a.attempt=2; a.sealed=true;
  a.start=1000000; a.finish=31000000; a.raw=30000000;
  a.penalty=5000000; a.adjusted=35000000;
  a.splitCount=2; a.splits[0]=14000000; a.splits[1]=16000000;
  {
    SlotHistoryStore slots(storage);
    SlotTrackRecordStore records(storage);
    assert(records.observe(1,9000000));
    VersionedHistoryStore circuit(slots);
    RaceEngineModule::CompletedRaceResult lap{};
    lap.sealed=lap.valid=true; lap.lapTarget=1; lap.finishTime=9000000;
    LapRecord record{1,1000000,9000000,8000000,9000000,true};
    lap.entryCount=1;
    auto& e=lap.entries[0];
    e.lane=e.rank=e.laps=e.classifiedLaps=e.recordCount=1;
    e.raceEntryId=9; e.mugId=10; e.completed=true; e.records=&record;
    strcpy(e.mugName,"Circuit racer");
    assert(circuit.append(reinterpret_cast<const uint8_t*>(&lap),sizeof lap,seq) && seq==1);
    const auto writes=storage.writes;
    auto loop=[&](const SessionDefinition& d){
      return Codec::encode(d,&a,nullptr,bytes,sizeof bytes,length) && slots.append(bytes,length,seq);
    };
    assert(!loop(SessionDefinition(setup,11,7,false)));
    setup.simulatedSession=true;
    assert(!loop(SessionDefinition(setup,11,7,true)));
    setup.simulatedSession=false;
    a.sealed=false; assert(!loop(official)); a.sealed=true;
    ++a.session; assert(!loop(official)); --a.session;
    ++a.splits[0]; assert(!loop(official)); --a.splits[0];
    ++a.penalty; ++a.adjusted; assert(!loop(official)); --a.penalty; --a.adjusted;
    ++a.adjusted; assert(!loop(official)); --a.adjusted;
    assert(!Codec::encode(official,&a,nullptr,bytes,8,length) && !length);
    assert(storage.writes==writes && loop(official) && seq==2);
    for(size_t i=0;i<length;++i) assert(!Codec::decode(bytes,i,result));
    bytes[0]^=1; assert(!Codec::decode(bytes,length,result)); bytes[0]^=1;
    for(size_t pos : {4u,6u,19u,20u}) {
      auto old=bytes[pos]; bytes[pos]=255; reseal(bytes,length);
      assert(!Codec::decode(bytes,length,result) && !result.session);
      bytes[pos]=old;
    }
    setup.stageSlot={3,2,StageSanction::Dnf,0};
    a={}; a.session=11; a.mug=42; a.stage=3; a.attempt=2; a.sealed=a.dnf=true;
    assert(loop(SessionDefinition(setup,11,7,true)) && seq==3);
    setup.mode=SessionMode::Drag; setup.lapTarget=0;
    DragRun d{};
    d.treeStart=1000000; d.go=4000000;
    d.launch=3920000; d.finish=10630000; d.elapsedUs=6710000;
    d.reactionUs=-80000; d.red=d.sealed=true;
    auto drag=[&](){
      return Codec::encode(SessionDefinition(setup,12,8,true),nullptr,&d,bytes,sizeof bytes,length)
             && slots.append(bytes,length,seq);
    };
    setup.simulatedSession=true; assert(!drag()); setup.simulatedSession=false;
    d.sealed=false; assert(!drag()); d.sealed=true;
    d.red=false; assert(!drag()); d.red=true;
    d.tree=DragTree::Pro; assert(!drag()); d.tree=DragTree::Sportsman;
    assert(drag() && seq==4);
    d.red=false; d.reactionUs=80000; d.launch=4080000; d.finish=d.launch+d.elapsedUs;
    assert(drag() && seq==5);
    bytes[length-5]^=1; reseal(bytes,length);
    assert(!Codec::decode(bytes,length,result));
  }
}
#ifndef PP_MIXED_BROWSER_TEST
int main() {
  WritableStore storage;
  seedHistory(storage);
  uint8_t bytes[Codec::MaxBytes]{};
  size_t length=0;
  uint32_t seq=0;
  ArchivedRun result{};
  SlotHistoryStore reopened(storage);
  auto read=[&](uint8_t i){
    assert(reopened.loadNewest(i,bytes,sizeof bytes,length,seq) && seq==5u-i);
    assert(Codec::decode(bytes,length,result));
  };
  assert(reopened.count()==5);
  read(0); assert(!result.drag.red && result.drag.reactionUs==80000);
  read(1); assert(result.drag.red && result.drag.reactionUs==-80000 && result.drag.elapsedUs==6710000);
  read(2); assert(result.loop.dnf && result.loop.sealed && !result.loop.splitCount);
  read(3); assert(result.loop.adjusted==35000000 && result.loop.penalty==5000000 &&
                  result.loop.splits[1]==16000000 && result.loop.stage==3 && result.loop.attempt==2 &&
                  result.entry.mugId==42 && !strcmp(result.entry.mugName,"Ada"));
  VersionedHistoryStore circuit(reopened);
  RaceEngineModule::CompletedRaceResult lap{};
  assert(circuit.loadNewest(4,reinterpret_cast<uint8_t*>(&lap),sizeof lap,length,seq));
  assert(seq==1 && lap.mode==SessionMode::LapRace && lap.finishTime==9000000);
  RaceEngineModule::clearResult(lap);
  SlotTrackRecordStore records(storage);
  assert(records.trackRecord()==9000000 && records.lanePb(1)==9000000);
  puts("Loop, Sportsman, rejection, restart and circuit compatibility PASS");
}
#endif

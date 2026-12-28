#include "pp/auxiliary_display_config_store.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace pp;
using namespace pp::taster_link::presentation;

class FakeStore final : public Store {
 public:
  bool available() const override { return present; }
  bool read(unsigned slot,uint8_t* out,size_t size) override {
    if (!present || slot>=slots.size() || !slots[slot].has || slots[slot].size!=size) return false;
    memcpy(out,slots[slot].bytes.data(),size); return true;
  }
  ReadResult readResult(unsigned slot,uint8_t* out,size_t size) override {
    if (!present) return ReadResult::Failed;
    if(slot>=slots.size()) return ReadResult::Failed;
    if(!slots[slot].has) return ReadResult::Missing;
    if(slots[slot].size!=size) return ReadResult::Readable;
    memcpy(out,slots[slot].bytes.data(),size); return ReadResult::Readable;
  }
  bool write(unsigned slot,const uint8_t* data,size_t size) override { return put(slot,data,size); }
  bool writeUnreferenced(unsigned slot,const uint8_t* data,size_t size) override { return put(slot,data,size); }
  bool writeMetadata(unsigned slot,const uint8_t* data,size_t size) override { return put(slot,data,size); }
  bool reclaim(unsigned slot) override { if(slot<slots.size()) slots[slot].has=false; return true; }
  bool present=true, failWrite=false;
 private:
  struct Slot { bool has=false; size_t size=0; std::array<uint8_t,AuxiliaryDisplayConfigStore::RecordBytes> bytes{}; };
  bool put(unsigned slot,const uint8_t* data,size_t size) {
    if(failWrite||!present||slot>=slots.size()||size>slots[slot].bytes.size()) return false;
    memcpy(slots[slot].bytes.data(),data,size);slots[slot].size=size;slots[slot].has=true;return true;
  }
 public:
  std::array<Slot,216> slots{};
};

static AuxiliaryConfig named(const char* name,uint16_t fields,uint8_t dwell=10) {
  auto c=factoryV21Config();
  std::snprintf(c.name,sizeof c.name,"%s",name);
  c.screens[0].fields=fields;c.screens[0].dwellSeconds=dwell;return c;
}

int main() {
  static FakeStore storage;
  AuxiliaryDisplayConfigStore configs(storage);
  assert(configs.load()==AuxiliaryDisplayConfigStore::LoadResult::FactoryMissing);
  assert(!strcmp(configs.snapshot().applied.name,"Factory default"));

  const auto clock=named("Clock only",ClockField,5);
  assert(configs.apply(clock));
  auto invalidName=clock;
  std::strcpy(invalidName.name,"bad\"name");
  assert(!configs.apply(invalidName));
  assert(configs.snapshot().applied.screens[0].fields==ClockField);
  assert(configs.snapshot().count==0); // Apply did not save or replace a profile.
  assert(configs.save(clock,true));
  assert(configs.snapshot().count==1);
  assert(configs.snapshot().applied.screens[0].fields==ClockField);

  auto standings=named("Standings",LaneField|RacerField|LapsField|PositionField,8);
  standings.cycle=true;standings.screenCount=2;
  standings.screens[1]={ClockField,2,4};
  assert(configs.save(standings,true));
  assert(configs.snapshot().count==2);
  assert(configs.select("Standings"));
  assert(configs.snapshot().applied.screens[0].fields==ClockField);
  assert(configs.select("Factory default"));
  assert(configs.snapshot().applied.screens[0].fields==ClockField);
  assert(configs.select("Standings"));
  assert(configs.apply(configs.snapshot().saved[1]));
  assert(configs.snapshot().applied.cycle && configs.snapshot().applied.screenCount==2);

  AuxiliaryDisplayConfigStore afterRestart(storage);
  assert(afterRestart.load()==AuxiliaryDisplayConfigStore::LoadResult::Loaded);
  assert(afterRestart.snapshot().count==2);
  assert(!strcmp(afterRestart.snapshot().selected,"Standings"));
  assert(afterRestart.snapshot().applied.cycle);
  assert(afterRestart.snapshot().applied.screens[1].fields==ClockField);

  assert(afterRestart.rename("Standings","Race view"));
  assert(!strcmp(afterRestart.snapshot().selected,"Race view"));
  assert(!strcmp(afterRestart.snapshot().applied.name,"Race view"));
  assert(afterRestart.erase("Race view"));
  assert(afterRestart.snapshot().count==1);
  assert(!strcmp(afterRestart.snapshot().selected,"Factory default"));
  assert(!strcmp(afterRestart.snapshot().applied.name,"Race view")); // Delete does not silently Apply defaults.

  assert(afterRestart.save(standings,true));
  const uint16_t beforeFailedApply=afterRestart.snapshot().applied.screens[0].fields;
  storage.failWrite=true;
  assert(!afterRestart.apply(clock));
  assert(afterRestart.snapshot().applied.screens[0].fields==beforeFailedApply);
  storage.failWrite=false;

  FakeStore maximumStorage;
  AuxiliaryDisplayConfigStore maximum(maximumStorage);
  assert(maximum.load()==AuxiliaryDisplayConfigStore::LoadResult::FactoryMissing);
  char profileName[24]{};
  for(unsigned i=0;i<AuxiliaryDisplayConfigStore::MaxSaved;++i) {
    std::snprintf(profileName,sizeof profileName,"Profile %02u",i);
    auto profile=named(profileName,static_cast<uint16_t>(ClockField|LaneField),static_cast<uint8_t>(5+i%10));
    assert(maximum.save(profile,true));
  }
  assert(maximum.snapshot().count==AuxiliaryDisplayConfigStore::MaxSaved);
  auto overflowProfile=named("One too many",ClockField);
  assert(!maximum.save(overflowProfile,true));
  AuxiliaryDisplayConfigStore maximumAfterRestart(maximumStorage);
  assert(maximumAfterRestart.load()==AuxiliaryDisplayConfigStore::LoadResult::Loaded);
  assert(maximumAfterRestart.snapshot().count==AuxiliaryDisplayConfigStore::MaxSaved);
  std::snprintf(profileName,sizeof profileName,"Profile %02u",AuxiliaryDisplayConfigStore::MaxSaved-1);
  assert(!strcmp(maximumAfterRestart.snapshot().selected,profileName));
  uint8_t summarizedCount=0; char summarizedApplied[24]{};
  maximumAfterRestart.summary(summarizedCount,summarizedApplied,sizeof summarizedApplied);
  assert(summarizedCount==AuxiliaryDisplayConfigStore::MaxSaved);
  assert(!strcmp(summarizedApplied,maximumAfterRestart.snapshot().applied.name));
  AuxiliaryDisplayConfigStore::State copied{};
  assert(maximumAfterRestart.copySnapshot(copied));
  assert(copied.count==AuxiliaryDisplayConfigStore::MaxSaved);
  assert(maximumAfterRestart.effectiveForMode(taster_link::wire::DisplayMode::None).screens[0].fields==copied.applied.screens[0].fields);

  FakeStore lateStorage;
  AuxiliaryDisplayConfigStore savedBeforeMount(lateStorage);
  assert(savedBeforeMount.load()==AuxiliaryDisplayConfigStore::LoadResult::FactoryMissing);
  assert(savedBeforeMount.save(clock,true));
  lateStorage.present=false;
  AuxiliaryDisplayConfigStore lateCard(lateStorage);
  assert(lateCard.load()==AuxiliaryDisplayConfigStore::LoadResult::FactoryNoCard);
  assert(!lateCard.save(clock,true));
  assert(lateCard.snapshot().applied.screens[0].fields==kFactoryV21Screen.fields);
  lateStorage.present=true;
  assert(lateCard.load()==AuxiliaryDisplayConfigStore::LoadResult::Loaded);
  assert(lateCard.snapshot().count==1);
  assert(!std::strcmp(lateCard.snapshot().selected,"Clock only"));
  assert(lateCard.snapshot().saved[0].screens[0].fields==ClockField);
  assert(lateCard.snapshot().applied.screens[0].fields==kFactoryV21Screen.fields);

  std::puts("auxiliary_display_config_store_test: PASS");
}

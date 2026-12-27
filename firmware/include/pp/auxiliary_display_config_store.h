#pragma once

#include "core.h"
#include "taster_graphical_presentation.h"
#include <cstdint>
#include <cctype>
#include <cstring>
#include <mutex>
#include <memory>
#include <new>

namespace pp::taster_link::presentation {

// Core-owned persistence for the single SMUG-controlled auxiliary display.
// The factory profile is code-owned and is deliberately not stored, so it is
// always available when the SD card is absent or has no valid configuration.
class AuxiliaryDisplayConfigStore {
 public:
  static constexpr unsigned SlotA = 213;
  static constexpr unsigned SlotB = 214;
  static constexpr unsigned StagingSlot = 215;
  static constexpr uint8_t MaxSaved = 32;
  static constexpr size_t HeaderBytes = 37;
  static constexpr size_t ConfigBytes = 24 + 1 + 1 + 1 + 8 * 4;
  static constexpr size_t EntryBytes = ConfigBytes;
  static constexpr size_t RecordBytes = HeaderBytes + ConfigBytes +
                                        MaxSaved * EntryBytes + 4;

  struct State {
    uint8_t count = 0;
    char selected[24] = "Factory default";
    AuxiliaryConfig applied = factoryV21Config();
    AuxiliaryConfig saved[MaxSaved]{};
  };

  enum class LoadResult : uint8_t { FactoryNoCard, FactoryMissing, Loaded, Invalid, IoError };

  explicit AuxiliaryDisplayConfigStore(Store& store) : store_(store) {}

  LoadResult load() {
    std::lock_guard<std::mutex> writerLock(writerMutex_);
    {
      std::lock_guard<std::mutex> stateLock(stateMutex_);
      resetState(state_);
      loaded_=false; generation_=0; activeSlot_=SlotB;
    }
    if (!store_.available()) return LoadResult::FactoryNoCard;

    // These records are larger than the Core's 8 KB loopTask stack budget.
    // Keep the scratch buffers on the heap and fail closed if allocation fails.
    std::unique_ptr<uint8_t[]> bytes(new(std::nothrow) uint8_t[RecordBytes]{});
    std::unique_ptr<State> candidate(new(std::nothrow) State{});
    if (!bytes || !candidate) return LoadResult::IoError;

    uint32_t generation=0; bool found=false, invalid=false;
    const auto a=read(SlotA,bytes.get(),*candidate,generation);
    if(a==Store::ReadResult::Readable) { std::lock_guard<std::mutex> stateLock(stateMutex_); state_=*candidate; generation_=generation; activeSlot_=SlotA; found=true; }
    else if(a==Store::ReadResult::Failed) invalid=true;
    else if(a==Store::ReadResult::Busy) return LoadResult::IoError;
    const auto b=read(SlotB,bytes.get(),*candidate,generation);
    if(b==Store::ReadResult::Readable) {
      std::lock_guard<std::mutex> stateLock(stateMutex_);
      if(!found || generation>generation_) { state_=*candidate; generation_=generation; activeSlot_=SlotB; found=true; }
    } else if(b==Store::ReadResult::Failed) invalid=true;
    else if(b==Store::ReadResult::Busy) return LoadResult::IoError;
    if(found) { std::lock_guard<std::mutex> stateLock(stateMutex_); loaded_=true; return LoadResult::Loaded; }
    if(invalid) return LoadResult::Invalid;
    return LoadResult::FactoryMissing;
  }

  State snapshot() const { std::lock_guard<std::mutex> stateLock(stateMutex_); return state_; }
  void summary(uint8_t& savedCount, char* appliedName, size_t capacity) const {
    std::lock_guard<std::mutex> stateLock(stateMutex_);
    savedCount=state_.count;
    if (appliedName && capacity) {
      const size_t length=strnlen(state_.applied.name,sizeof(state_.applied.name));
      const size_t copied=length<capacity-1?length:capacity-1;
      memcpy(appliedName,state_.applied.name,copied);
      appliedName[copied]='\0';
    }
  }
  bool copySnapshot(State& out) const {
    std::lock_guard<std::mutex> stateLock(stateMutex_);
    out=state_;
    return true;
  }
  bool loaded() const { std::lock_guard<std::mutex> stateLock(stateMutex_); return loaded_; }
  uint32_t generation() const { std::lock_guard<std::mutex> stateLock(stateMutex_); return generation_; }
  AuxiliaryConfig effectiveForMode(wire::DisplayMode mode) const {
    std::lock_guard<std::mutex> stateLock(stateMutex_);
    if(mode!=wire::DisplayMode::None)
      for(uint8_t i=0;i<state_.count;++i)
        if(state_.saved[i].association==mode) return state_.saved[i];
    return state_.applied;
  }

  bool apply(const AuxiliaryConfig& config) {
    if (!validAuxiliaryConfig(config) || !validName(config.name)) return false;
    std::lock_guard<std::mutex> writerLock(writerMutex_);
    auto candidate=makeCandidate(); if(!candidate) return false;
    candidate->applied=config;
    return commit(*candidate);
  }

  bool save(const AuxiliaryConfig& config, bool saveAs) {
    if (!validAuxiliaryConfig(config) || !validAssociation(config.association)) return false;
    std::lock_guard<std::mutex> writerLock(writerMutex_);
    auto candidate=makeCandidate(); if(!candidate) return false;
    int index=find(*candidate,config.name);
    if(saveAs&&(index>=0||factoryName(config.name))) return false;
    if(!saveAs&&(factoryName(config.name)||index<0)) return false;
    if(saveAs) {
      if(candidate->count>=MaxSaved) return false;
      index=candidate->count++;
    }
    if(config.association!=wire::DisplayMode::None) {
      for(uint8_t i=0;i<candidate->count;++i)
        if(i!=index&&candidate->saved[i].association==config.association)
          candidate->saved[i].association=wire::DisplayMode::None;
    }
    candidate->saved[index]=config;
    copyName(candidate->selected,config.name);
    return commit(*candidate);
  }

  bool select(const char* name) {
    if(!name) return false;
    std::lock_guard<std::mutex> writerLock(writerMutex_);
    auto candidate=makeCandidate(); if(!candidate) return false;
    if(!strcmp(name,"Factory default")) {
      // Selection loads the factory profile into the editor. Applying remains
      // an explicit, separate operation just as it is for saved profiles.
      copyName(candidate->selected,name);
    } else {
      const int index=find(*candidate,name); if(index<0) return false;
      copyName(candidate->selected,candidate->saved[index].name);
    }
    return commit(*candidate);
  }

  bool rename(const char* oldName,const char* newName) {
    if(!oldName||!validName(newName)||factoryName(oldName)||factoryName(newName)) return false;
    std::lock_guard<std::mutex> writerLock(writerMutex_);
    auto candidate=makeCandidate(); if(!candidate) return false;
    const int index=find(*candidate,oldName);
    if(index<0||find(*candidate,newName)>=0) return false;
    copyName(candidate->saved[index].name,newName);
    if(!strcmp(candidate->selected,oldName)) copyName(candidate->selected,newName);
    if(!strcmp(candidate->applied.name,oldName)) copyName(candidate->applied.name,newName);
    return commit(*candidate);
  }

  bool erase(const char* name) {
    if(!name||factoryName(name)) return false;
    std::lock_guard<std::mutex> writerLock(writerMutex_);
    auto candidate=makeCandidate(); if(!candidate) return false;
    const int index=find(*candidate,name);
    if(index<0) return false;
    for(uint8_t i=static_cast<uint8_t>(index);i+1<candidate->count;++i)
      candidate->saved[i]=candidate->saved[i+1];
    candidate->saved[--candidate->count]=AuxiliaryConfig{};
    if(!strcmp(candidate->selected,name)) copyName(candidate->selected,"Factory default");
    return commit(*candidate);
  }

  bool restoreFactory() {
    std::lock_guard<std::mutex> writerLock(writerMutex_);
    auto candidate=makeCandidate(); if(!candidate) return false;
    copyName(candidate->selected,"Factory default");
    candidate->applied=factoryV21Config();
    return commit(*candidate);
  }

  static bool validName(const char* name) {
    if (!name || !*name) return false;
    size_t n=0;
    for (; name[n]; ++n) {
      const unsigned char c=static_cast<unsigned char>(name[n]);
      if (n >= 23 || c < 0x20 || c == 0x7f || c == '"' || c == '\\') return false;
    }
    return n > 0;
  }
  static bool factoryName(const char* name) {
    constexpr char factory[]="Factory default";
    if(!name) return false;
    size_t i=0;
    for(;factory[i]&&name[i];++i) {
      const auto a=static_cast<unsigned char>(name[i]);
      const auto b=static_cast<unsigned char>(factory[i]);
      if(tolower(a)!=tolower(b)) return false;
    }
    return factory[i]=='\0'&&name[i]=='\0';
  }
  static bool sameName(const char* a,const char* b) {
    if(!a||!b) return false;
    while(*a&&*b) if(tolower(static_cast<unsigned char>(*a++))!=tolower(static_cast<unsigned char>(*b++))) return false;
    return *a=='\0'&&*b=='\0';
  }

  static bool validAssociation(wire::DisplayMode mode) {
#if defined(PP_TIMED_STAGE_ENGINEERING) && defined(PP_DRAG_ENGINEERING)
    return static_cast<uint8_t>(mode)<=static_cast<uint8_t>(wire::DisplayMode::Drag);
#else
    return static_cast<uint8_t>(mode)<=static_cast<uint8_t>(wire::DisplayMode::Timed);
#endif
  }

 private:
  static constexpr uint32_t Magic=0x31435841u; // AXC1
  static constexpr uint16_t Version=1;
  static void copyName(char* to, const char* from) {
    memset(to,0,24); if (from) strncpy(to,from,23);
  }
  static void resetState(State& state) {
    state.count=0;
    copyName(state.selected,"Factory default");
    state.applied=factoryV21Config();
    const AuxiliaryConfig empty{};
    for(auto& config:state.saved) config=empty;
  }
  std::unique_ptr<State> makeCandidate() const {
    std::unique_ptr<State> candidate(new(std::nothrow) State{});
    if(candidate) (void)copySnapshot(*candidate);
    return candidate;
  }
  static int find(const State& s,const char* name) {
    for (uint8_t i=0;i<s.count;++i) if (sameName(s.saved[i].name,name)) return i;
    return -1;
  }
  static uint32_t checksum(const uint8_t* p,size_t n) {
    uint32_t h=2166136261u; while(n--) h=(h^*p++)*16777619u; return h;
  }
  static void put16(uint8_t*& p,uint16_t v) { *p++=uint8_t(v); *p++=uint8_t(v>>8); }
  static uint16_t get16(const uint8_t*& p) { uint16_t v=*p++; v|=uint16_t(*p++)<<8; return v; }
  static void putConfig(uint8_t*& p,const AuxiliaryConfig& c) {
    memcpy(p,c.name,24); p+=24; *p++=static_cast<uint8_t>(c.association);
    *p++=c.cycle?1:0; *p++=c.screenCount;
    for(uint8_t i=0;i<8;++i) {
      const auto& s=c.screens[i]; put16(p,s.fields); *p++=s.lanesPerPage; *p++=s.dwellSeconds;
    }
  }
  static bool getConfig(const uint8_t*& p,AuxiliaryConfig& c) {
    memcpy(c.name,p,24); p+=24; c.association=static_cast<wire::DisplayMode>(*p++);
    const uint8_t cycle=*p++; if(cycle>1) return false; c.cycle=cycle!=0; c.screenCount=*p++;
    for(uint8_t i=0;i<8;++i) { c.screens[i].fields=get16(p); c.screens[i].lanesPerPage=*p++; c.screens[i].dwellSeconds=*p++; }
    if (!validAuxiliaryConfig(c) || !validAssociation(c.association)) return false;
    return true;
  }
  static bool encode(const State& s,uint32_t generation,uint8_t* out) {
    if (!out || s.count>MaxSaved || !validAuxiliaryConfig(s.applied) ||
        !validName(s.applied.name) || !validAssociation(s.applied.association) ||
        !validName(s.selected)) return false;
    memset(out,0,RecordBytes); uint8_t* p=out;
    const uint32_t magic=Magic; memcpy(p,&magic,4); p+=4; put16(p,Version); put16(p,static_cast<uint16_t>(RecordBytes));
    memcpy(p,&generation,4); p+=4; *p++=s.count; memcpy(p,s.selected,24); p+=24;
    putConfig(p,s.applied);
    for(uint8_t i=0;i<MaxSaved;++i) {
      if(i<s.count) {
        if(!validAuxiliaryConfig(s.saved[i]) || !validAssociation(s.saved[i].association) || !validName(s.saved[i].name) || factoryName(s.saved[i].name)) return false;
        putConfig(p,s.saved[i]);
      } else {
        memset(p,0,ConfigBytes); p+=ConfigBytes;
      }
    }
    const uint32_t sum=checksum(out,RecordBytes-4); memcpy(p,&sum,4); p+=4;
    return static_cast<size_t>(p-out)==RecordBytes;
  }
  static bool decode(const uint8_t* in,State& s,uint32_t& generation) {
    if (!in) return false;
    uint32_t magic=0,stored=0;
    memcpy(&magic,in,4);
    if(magic!=Magic) return false;
    const uint8_t* p=in+4; const uint16_t version=get16(p), bytes=get16(p);
    if(version!=Version || bytes!=RecordBytes) return false;
    memcpy(&generation,p,4); p+=4; s.count=*p++; if(s.count>MaxSaved) return false;
    memcpy(s.selected,p,24); p+=24;
    if(!memchr(s.selected,0,24) || !validName(s.selected) || !getConfig(p,s.applied)) return false;
    for(uint8_t i=0;i<MaxSaved;++i) {
      if(i<s.count) {
        if(!getConfig(p,s.saved[i])) return false;
        if(factoryName(s.saved[i].name)) return false;
        for(uint8_t j=0;j<i;++j) if(sameName(s.saved[j].name,s.saved[i].name)) return false;
      } else {
        for(size_t j=0;j<ConfigBytes;++j) if(p[j]) return false;
        p+=ConfigBytes;
      }
    }
    memcpy(&stored,in+RecordBytes-4,4);
    if(stored!=checksum(in,RecordBytes-4)) return false;
    if(strcmp(s.selected,"Factory default") && find(s,s.selected)<0) return false;
    return true;
  }
  Store::ReadResult read(unsigned slot,uint8_t* bytes,State& state,uint32_t& generation) {
    const auto result=store_.readResult(slot,bytes,RecordBytes);
    if(result!=Store::ReadResult::Readable) return result;
    return decode(bytes,state,generation)?Store::ReadResult::Readable:Store::ReadResult::Failed;
  }
  bool commit(const State& candidate) {
    if(!store_.available()) return false;
    std::unique_ptr<uint8_t[]> bytes(new(std::nothrow) uint8_t[RecordBytes]{});
    std::unique_ptr<uint8_t[]> verify(new(std::nothrow) uint8_t[RecordBytes]{});
    if(!bytes||!verify) return false;
    const uint32_t next=generation_+1;
    if(!encode(candidate,next,bytes.get()) || !store_.writeUnreferenced(StagingSlot,bytes.get(),RecordBytes) ||
       store_.read(StagingSlot,verify.get(),RecordBytes)!=true || memcmp(bytes.get(),verify.get(),RecordBytes)) return false;
    const unsigned target=activeSlot_==SlotA?SlotB:SlotA;
    if(!store_.writeMetadata(target,bytes.get(),RecordBytes) || !store_.read(target,verify.get(),RecordBytes) || memcmp(bytes.get(),verify.get(),RecordBytes)) return false;
    { std::lock_guard<std::mutex> stateLock(stateMutex_); state_=candidate; generation_=next; activeSlot_=target; loaded_=true; }
    (void)store_.reclaim(StagingSlot); return true;
  }
  Store& store_;
  mutable std::mutex stateMutex_;
  std::mutex writerMutex_;
  State state_{};
  uint32_t generation_=0;
  unsigned activeSlot_=SlotB;
  bool loaded_=false;
};

} // namespace pp::taster_link::presentation

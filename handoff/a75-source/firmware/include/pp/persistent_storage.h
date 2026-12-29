#pragma once

#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "race_engine.h"

namespace pp {

// Stable wire/storage schema. This is deliberately independent of C++ object
// layout and remains separate from CompletedRaceResult::formatVersion.
class VersionedResultCodec {
  friend class RunHistoryCodec; // Share bounded wire primitives only.
  // Keep both directions on the same wire contract until a new schema
  // can represent stage and drag results without losing their scoring data.
  static constexpr bool supportedMode(uint8_t mode) {
    return mode>=static_cast<uint8_t>(SessionMode::LapRace) &&
           mode<=static_cast<uint8_t>(SessionMode::Endurance);
  }
public:
  static constexpr uint32_t Magic = 0x50534631u; // PSF1
  static constexpr uint16_t Version = 4;
  static constexpr uint16_t LegacyVersion = 3;
  // Workspace for one encoded race.  It scales with the current authoritative
  // result object; it is not a History-retention or sporting limit.
  // Development workspace only.  It bounds one encoded race transaction,
  // while the product SD stream will remove this RAM workspace in the later
  // storage phase; it is not a race or History capacity.
  static constexpr size_t MaxBytes = 64u * 1024u;

  static bool encode(const RaceEngineModule::CompletedRaceResult& value,
                     uint8_t* out, size_t capacity, size_t& length,
                     const DetailSource* source=nullptr) {
    length=0;
    if(!supportedMode(static_cast<uint8_t>(value.mode)))return false;
    Writer w(out, capacity);
    w.u32(Magic); w.u16(Version); w.u16(0); size_t lengthOffset=w.position(); w.u32(0);
    w.u16(value.formatVersion);
    uint8_t flags=0;
    if(value.sealed) flags|=1u;
    if(value.valid) flags|=2u;
    if(value.deadHeat) flags|=4u;
    if(value.fastestLapTied) flags|=8u;
    if(value.overtime) flags|=16u;
    w.u8(flags); w.u8(static_cast<uint8_t>(value.mode)); w.u8(static_cast<uint8_t>(value.behaviour)); w.u8(value.entryCount);
    w.u16(value.durationMinutes); w.u16(0); w.u32(value.lapTarget);
    w.u64(value.winningTime); w.u64(value.finishTime); w.u64(value.expiryTime); w.u64(value.durationUs);
    w.u64(value.fastestLap); w.u32(value.fastestEntryId); w.u32(0);
    if(value.entryCount>RaceEngineModule::MaxEntries) return false;
    for(uint8_t i=0;i<value.entryCount;++i) {
      const auto&e=value.entries[i];
      w.u32(e.raceEntryId); w.u32(e.mugId); w.u32(e.laps); w.u32(e.classifiedLaps); w.u32(e.rank);
      w.u32(e.lapsBehind); w.u32(e.lapPenalty); w.u8(e.lane);
      const bool detailOk=source?source->detailComplete():e.detailComplete;
      const uint32_t recordCount=source?source->detailRecordCount(i):e.recordCount;
      uint8_t entryFlags=(e.tied?1u:0u)|(e.completed?2u:0u)|(detailOk?4u:0u); w.u8(entryFlags); w.u32(recordCount);
      size_t nameLength = 0; while (nameLength < MugNameMaxBytes && e.mugName[nameLength]) ++nameLength;
      w.u16(static_cast<uint16_t>(nameLength));
      w.put(reinterpret_cast<const uint8_t*>(e.mugName), MugNameMaxBytes);
      w.u64(e.completionTime); w.u64(e.bestLap);
      for(uint32_t j=0;j<recordCount;++j) {
        RaceEngineModule::LapRecord streamed{};
        const bool readable=source?source->readDetail(i,j,streamed):(j<e.recordCount);
        if(!readable)return false;
        const auto&lap=source?streamed:e.records[j];
        w.u32(lap.lapNumber); w.u64(lap.startTime); w.u64(lap.finishTime); w.u64(lap.lapTime); w.u64(lap.racingFinishTime); w.u8(lap.valid?1u:0u); w.u8(0); w.u16(0);
      }
    }
    if(!w.ok()) return false;
    const size_t totalWithoutChecksum=w.position()+4;
    if(totalWithoutChecksum>capacity) return false;
    w.u32(0); if(!w.ok()) return false;
    const uint32_t total=static_cast<uint32_t>(totalWithoutChecksum);
    out[lengthOffset]=uint8_t(total); out[lengthOffset+1]=uint8_t(total>>8); out[lengthOffset+2]=uint8_t(total>>16); out[lengthOffset+3]=uint8_t(total>>24);
    const uint32_t checksum=sum(out,totalWithoutChecksum-4);
    out[totalWithoutChecksum-4]=uint8_t(checksum); out[totalWithoutChecksum-3]=uint8_t(checksum>>8); out[totalWithoutChecksum-2]=uint8_t(checksum>>16); out[totalWithoutChecksum-1]=uint8_t(checksum>>24);
    length=totalWithoutChecksum; return true;
  }

  static bool decode(const uint8_t* bytes, size_t length, RaceEngineModule::CompletedRaceResult& out) {
    if(!bytes||length<32)return false;
    const uint32_t expected=sum(bytes,length-4);
    const uint32_t supplied=read32(bytes+length-4);
    if(expected!=supplied)return false;
    Reader r(bytes,length-4); uint32_t magic=0,total=0;uint16_t version=0,reserved=0;
    if(!r.u32(magic)||!r.u16(version)||!r.u16(reserved)||!r.u32(total)||magic!=Magic||(version!=Version&&version!=LegacyVersion&&version!=2)||total!=length)return false;
    uint16_t resultVersion=0;uint8_t flags=0,mode=0,behaviour=0,count=0;uint16_t duration=0,unused=0;uint32_t lapTarget=0;
    if(!r.u16(resultVersion)||!r.u8(flags)||!r.u8(mode)||!r.u8(behaviour)||!r.u8(count)||!r.u16(duration)||!r.u16(unused)||!r.u32(lapTarget)||count>RaceEngineModule::MaxEntries)return false;
    const bool legacyResult=(version==2&&resultVersion==2);
    if(resultVersion!=RaceEngineModule::ResultFormatVersion&&!legacyResult)return false;
    RaceEngineModule::clearResult(out);out.formatVersion=RaceEngineModule::ResultFormatVersion;out.sealed=flags&1u;out.valid=flags&2u;out.deadHeat=flags&4u;out.fastestLapTied=flags&8u;out.overtime=flags&16u;
    if(!supportedMode(mode)||behaviour>static_cast<uint8_t>(LapFinishBehaviour::CompleteCurrentLap))return false;
    out.mode=static_cast<SessionMode>(mode);out.behaviour=static_cast<LapFinishBehaviour>(behaviour);out.entryCount=count;out.durationMinutes=duration;out.lapTarget=lapTarget;
    uint32_t unused32=0;if(!r.u64(out.winningTime)||!r.u64(out.finishTime)||!r.u64(out.expiryTime)||!r.u64(out.durationUs)||!r.u64(out.fastestLap)||!r.u32(out.fastestEntryId)||!r.u32(unused32))return false;
    for(uint8_t i=0;i<count;++i){auto&e=out.entries[i];uint8_t entryFlags=0,lane=0,legacyCount=0;uint32_t recordCount=0;if(!r.u32(e.raceEntryId)||!r.u32(e.mugId)||!r.u32(e.laps)||!r.u32(e.classifiedLaps)||!r.u32(e.rank)||!r.u32(e.lapsBehind)||!r.u32(e.lapPenalty)||!r.u8(lane)||!r.u8(entryFlags))return false;if(version==2){uint8_t pad=0;if(!r.u8(legacyCount)||!r.u8(pad))return false;recordCount=legacyCount;}else if(!r.u32(recordCount))return false;if(version==Version){uint16_t nameLength=0;if(!r.u16(nameLength)||nameLength>MugNameMaxBytes||!r.take(reinterpret_cast<uint8_t*>(e.mugName),MugNameMaxBytes))return false;e.mugName[nameLength]='\0';}else{copyMugName(e.mugName,nullptr,e.mugId);}if(!r.u64(e.completionTime)||!r.u64(e.bestLap))return false;e.lane=lane;e.tied=entryFlags&1u;e.completed=entryFlags&2u;e.detailComplete=version==2?true:((entryFlags&4u)!=0);e.recordCount=0;if(!e.detail.prepare(recordCount,PP_REHYDRATED_DETAIL_BUDGET_BYTES))return false;for(uint32_t j=0;j<recordCount;++j){RaceEngineModule::LapRecord lap{};uint8_t valid=0;uint8_t pad8=0;uint16_t pad16=0;if(!r.u32(lap.lapNumber)||!r.u64(lap.startTime)||!r.u64(lap.finishTime)||!r.u64(lap.lapTime)||!r.u64(lap.racingFinishTime)||!r.u8(valid)||!r.u8(pad8)||!r.u16(pad16))return false;lap.valid=valid!=0;if(!e.detail.append(lap))return false;}if(e.detail.recordCount!=recordCount)return false;e.records=e.detail.records;e.recordCount=e.detail.recordCount;}
    return r.position()==length-4;
  }

private:
  struct Writer { uint8_t*data;size_t cap,pos=0;bool good=true;Writer(uint8_t*d,size_t c):data(d),cap(c){}void put(const uint8_t*p,size_t n){if(!good||pos+n>cap){good=false;return;}memcpy(data+pos,p,n);pos+=n;}void u8(uint8_t v){put(&v,1);}void u16(uint16_t v){uint8_t p[2]={uint8_t(v),uint8_t(v>>8)};put(p,2);}void u32(uint32_t v){uint8_t p[4]={uint8_t(v),uint8_t(v>>8),uint8_t(v>>16),uint8_t(v>>24)};put(p,4);}void u64(uint64_t v){uint8_t p[8];for(unsigned i=0;i<8;++i)p[i]=uint8_t(v>>(i*8));put(p,8);}bool ok()const{return good;}size_t position()const{return pos;}};
  struct Reader {const uint8_t*data;size_t cap,pos=0;bool good=true;Reader(const uint8_t*d,size_t c):data(d),cap(c){}bool take(uint8_t*p,size_t n){if(!good||pos+n>cap){good=false;return false;}memcpy(p,data+pos,n);pos+=n;return true;}bool u8(uint8_t&v){return take(&v,1);}bool u16(uint16_t&v){uint8_t p[2];if(!take(p,2))return false;v=uint16_t(p[0])|(uint16_t(p[1])<<8);return true;}bool u32(uint32_t&v){uint8_t p[4];if(!take(p,4))return false;v=uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);return true;}bool u64(uint64_t&v){uint8_t p[8];if(!take(p,8))return false;v=0;for(unsigned i=0;i<8;++i)v|=uint64_t(p[i])<<(i*8);return true;}size_t position()const{return pos;}};
  static uint32_t read32(const uint8_t*p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
  static uint32_t sum(const uint8_t*p,size_t n){uint32_t h=2166136261u;while(n--)h=(h^*p++)*16777619u;return h;}
};

// Decorates any transactional HistoryStore with the stable serialized result
// format.  The backend owns durable capacity; this wrapper only bounds one
// encoded race workspace.
class VersionedHistoryStore final : public HistoryStore {
public:
  explicit VersionedHistoryStore(HistoryStore& backend):backend_(backend){}
#ifdef PP_RUN_HISTORY_READER
  bool readRunPayload(uint32_t wanted,uint8_t* bytes,size_t capacity,size_t& length) override {
    uint32_t stored=0;
    length=0;
    return wanted && backend_.loadSequence(wanted,bytes,capacity,length,stored) &&
           stored==wanted && length<=capacity;
  }
#endif
  bool append(const uint8_t*bytes,size_t length,uint32_t&sequence) override {
    sequence=0;
    if(!bytes||length!=sizeof(RaceEngineModule::CompletedRaceResult))return false;
    auto* encoded=static_cast<uint8_t*>(malloc(VersionedResultCodec::MaxBytes));if(!encoded)return false;size_t encodedLength=0;
    const bool encodedOk=VersionedResultCodec::encode(*reinterpret_cast<const RaceEngineModule::CompletedRaceResult*>(bytes),encoded,VersionedResultCodec::MaxBytes,encodedLength);
    const bool ok=encodedOk&&backend_.append(encoded,encodedLength,sequence);free(encoded);return ok;
  }
  bool appendDetailed(const void* value,size_t length,const DetailSource& source,uint32_t&sequence) override {
    sequence=0;
    if(!value||length!=sizeof(RaceEngineModule::CompletedRaceResult)){historyCommitTrace("append_detailed", "input", length);return false;}
    size_t required=2048;for(uint8_t i=0;i<source.detailEntryCount();++i){const size_t count=source.detailRecordCount(i);if(count> (SIZE_MAX-required-162u)/40u){historyCommitTrace("append_detailed", "size_overflow", i, count);return false;}required+=162u+count*40u;}auto* encoded=static_cast<uint8_t*>(malloc(required));if(!encoded){historyCommitTrace("append_detailed", "encode_workspace", required);return false;}size_t encodedLength=0;
    const bool encodedOk=VersionedResultCodec::encode(*reinterpret_cast<const RaceEngineModule::CompletedRaceResult*>(value),encoded,required,encodedLength,&source);
    if(!encodedOk){free(encoded);historyCommitTrace("append_detailed", "encode", required, encodedLength);return false;}
    const bool ok=backend_.append(encoded,encodedLength,sequence);historyCommitTrace("append_detailed", "backend", encodedLength, sequence, ok);free(encoded);return ok;
  }
  bool loadNewest(uint8_t index,uint8_t*bytes,size_t capacity,size_t&length,uint32_t&sequence) override {
    length=0;
    sequence=0;
    if(!bytes||capacity<sizeof(RaceEngineModule::CompletedRaceResult))return false;
    const size_t encodedCapacity=backend_.payloadSize(index)>VersionedResultCodec::MaxBytes?backend_.payloadSize(index):VersionedResultCodec::MaxBytes;
    auto* encoded=static_cast<uint8_t*>(malloc(encodedCapacity));
    if(!encoded){free(encoded);return false;}
    size_t encodedLength=0;
    uint32_t storedSequence=0;
    const bool loaded=backend_.loadNewest(index,encoded,encodedCapacity,encodedLength,storedSequence);
    const bool decodedOk=loaded&&VersionedResultCodec::decode(encoded,encodedLength,*reinterpret_cast<RaceEngineModule::CompletedRaceResult*>(bytes));
    if(decodedOk){
      length=sizeof(RaceEngineModule::CompletedRaceResult);
      sequence=storedSequence;
    }
    free(encoded);
    return decodedOk;
  }
  uint8_t count() override{return backend_.count();}
  bool snapshotIndex(IndexSnapshot& out) override { return backend_.snapshotIndex(out); }
  bool loadSequence(uint32_t wanted,uint8_t* bytes,size_t capacity,size_t& length,uint32_t& sequence) override {
    length=0; sequence=0; if(!bytes||capacity<sizeof(RaceEngineModule::CompletedRaceResult))return false;
    const size_t encodedCapacity=backend_.maximumPayloadBytes()>VersionedResultCodec::MaxBytes?backend_.maximumPayloadBytes():VersionedResultCodec::MaxBytes;
    auto* encoded=static_cast<uint8_t*>(malloc(encodedCapacity));
    if(!encoded){free(encoded);return false;}
    size_t encodedLength=0; uint32_t storedSequence=0;
    const bool loaded=backend_.loadSequence(wanted,encoded,encodedCapacity,encodedLength,storedSequence);
    const bool decodedOk=loaded&&storedSequence==wanted&&VersionedResultCodec::decode(encoded,encodedLength,*reinterpret_cast<RaceEngineModule::CompletedRaceResult*>(bytes));
    if(decodedOk){length=sizeof(RaceEngineModule::CompletedRaceResult);sequence=storedSequence;}
    free(encoded); return decodedOk;
  }
  bool clear() override{return backend_.clear();}
  StoreHealth health() const override { return backend_.health(); }
private: HistoryStore&backend_;
};

// Versioned Track Record persistence for the development backend. It retains
// the existing lane-based product API without making PP_MAX_ENTRIES a MUG
// database limit.
class VersionedTrackRecordStore final : public TrackRecordStore {
public:
  static constexpr uint32_t Magic=0x50535231u;
  static constexpr uint32_t LegacyVersion=1;
  static constexpr uint32_t Version=2;
  static constexpr unsigned Slot=7;
  // Slot 209 is outside History payload slots (8..207) and both alternating
  // History metadata slots (6 and 208). It is the dedicated Track Record
  // successor copy; legacy slot 7 remains readable and is never migrated
  // destructively.
  static constexpr unsigned AlternateSlot=209;
  enum class Publication { Immediate, Deferred };
  explicit VersionedTrackRecordStore(Store& store, Publication publication = Publication::Immediate)
      : store_(store), publication_(publication) {}

  bool reconstruct() {
    OperationGuard guard(operationBusy_);
    return guard && ensure();
  }

  bool observe(uint8_t lane,Time lap) override {
    if (lane < 1 || lane > PP_MAX_ENTRIES || !lap) return false;
    if (publication_ == Publication::Deferred) {
      // The Core reconstructs at startup. Only the controller loop observes
      // and drains pending improvements. An eligible lap performs no SD I/O.
      if (!scanned_ || !metadataWritable_ || writeFault_ || !store_.available()) return false;
      if (!pending_) pendingData_ = data_;
      if (improve(pendingData_, lane, lap)) pending_ = true;
      return true;
    }
    OperationGuard guard(operationBusy_);
    if (!guard || !ensure() || !metadataWritable_) return false;
    Data candidate = data_;
    return !improve(candidate, lane, lap) || publish(candidate);
  }

  bool hasPending() const { return pending_; }

  bool flushPending() {
    if (!pending_) return true;
    OperationGuard guard(operationBusy_);
    if (!guard) return true;
    pending_ = false;
    if (store_.available() && publish(pendingData_)) return true;
    writeFault_ = true;
    return false;
  }

  bool snapshot(Snapshot& out) override {
    OperationGuard guard(operationBusy_);
    if (!guard || (publication_ == Publication::Deferred && !scanned_) || !ensure()) return false;
    for (uint8_t i = 0; i < PP_MAX_ENTRIES; ++i) out.lanePb[i] = data_.pb[i];
    out.trackRecord = data_.track;
    out.era = data_.era;
    return true;
  }
  Time lanePb(uint8_t lane) override {
    Snapshot value{};
    return lane >= 1 && lane <= PP_MAX_ENTRIES && snapshot(value) ? value.lanePb[lane-1] : 0;
  }
  Time trackRecord() override { Snapshot value{}; return snapshot(value) ? value.trackRecord : 0; }
  uint32_t era() override { Snapshot value{}; return snapshot(value) ? value.era : 0; }
  bool clearLane(uint8_t lane) override {
    OperationGuard guard(operationBusy_);
    if (!guard || lane < 1 || lane > PP_MAX_ENTRIES || !canClear()) return false;
    Data candidate = data_;
    candidate.pb[lane - 1] = 0;
    recompute(candidate);
    ++candidate.era;
    return publish(candidate);
  }
  bool clearTrack() override {
    OperationGuard guard(operationBusy_);
    if (!guard || !canClear()) return false;
    Data candidate = data_;
    candidate.track = 0;
    candidate.trackLane = 0;
    ++candidate.era;
    return publish(candidate);
  }
  bool clearAll() override {
    OperationGuard guard(operationBusy_);
    if (!guard || !canClear()) return false;
    Data candidate{};
    candidate.era = data_.era + 1;
    return publish(candidate);
  }
private:
  struct Data{uint32_t era=1;Time pb[PP_MAX_ENTRIES]{};Time track=0;uint8_t trackLane=0;};
  class OperationGuard final {
  public:
    explicit OperationGuard(std::atomic_flag& flag)
        : flag_(flag), held_(!flag_.test_and_set(std::memory_order_acquire)) {}
    ~OperationGuard() { if (held_) flag_.clear(std::memory_order_release); }
    explicit operator bool() const { return held_; }
  private:
    std::atomic_flag& flag_;
    bool held_;
  };
  enum class Copy { Missing, Valid, Corrupt, Unavailable, Busy };
  Store& store_;
  const Publication publication_;
  Data data_{};
  Data pendingData_{};
  uint32_t generation_ = 0;
  unsigned activeSlot_ = Slot;
  bool scanned_ = false;
  bool metadataReadable_ = false;
  bool metadataWritable_ = false;
  bool pending_ = false;
  bool writeFault_ = false;
  std::atomic_flag operationBusy_ = ATOMIC_FLAG_INIT;

  bool canClear() {
    return ensure() && metadataWritable_ && !pending_ && !writeFault_ && data_.era < UINT32_MAX;
  }

  static bool improve(Data& candidate, uint8_t lane, Time lap) {
    bool changed = false;
    if (!candidate.pb[lane - 1] || lap < candidate.pb[lane - 1]) {
      candidate.pb[lane - 1] = lap;
      changed = true;
    }
    if (!candidate.track || lap < candidate.track) {
      candidate.track = lap;
      candidate.trackLane = lane;
      changed = true;
    }
    return changed;
  }
  static uint32_t sum(const uint8_t*p,size_t n){uint32_t h=2166136261u;while(n--)h=(h^*p++)*16777619u;return h;}
  static constexpr size_t LegacyEncodedBytes=4+4+4+PP_MAX_ENTRIES*8+8+1+4;
  static constexpr size_t EncodedBytes=4+4+4+4+PP_MAX_ENTRIES*8+8+1+4;
  static bool decode(const uint8_t*bytes,size_t size,uint32_t&generation,Data&out){
    if(!bytes||size<LegacyEncodedBytes)return false;
    size_t p=0;auto u32=[&](uint32_t&v){if(p+4>size)return false;v=uint32_t(bytes[p])|(uint32_t(bytes[p+1])<<8)|(uint32_t(bytes[p+2])<<16)|(uint32_t(bytes[p+3])<<24);p+=4;return true;};auto u64=[&](uint64_t&v){if(p+8>size)return false;v=0;for(unsigned i=0;i<8;++i)v|=uint64_t(bytes[p+i])<<(i*8);p+=8;return true;};
    uint32_t magic=0,version=0,checksum=0; if(!u32(magic)||!u32(version)||magic!=Magic)return false;
    generation=1;
    if(version==Version){if(size!=EncodedBytes||!u32(generation)||!u32(out.era))return false;}
    else if(version==LegacyVersion){if(size!=LegacyEncodedBytes||!u32(out.era))return false;}
    else return false;
    for(uint8_t i=0;i<PP_MAX_ENTRIES;++i)if(!u64(out.pb[i]))return false;
    if(!u64(out.track)||p>=size)return false;
    out.trackLane=bytes[p++];
    if(!u32(checksum))return false;
    if(checksum!=sum(bytes,size-4)||out.era==0||generation==0)return false;
    return true;
  }
  static void encode(const Data&value,uint32_t generation,uint8_t*bytes){
    size_t p=0;auto put32=[&](uint32_t v){bytes[p++]=uint8_t(v);bytes[p++]=uint8_t(v>>8);bytes[p++]=uint8_t(v>>16);bytes[p++]=uint8_t(v>>24);};auto put64=[&](uint64_t v){for(unsigned i=0;i<8;++i)bytes[p++]=uint8_t(v>>(i*8));};put32(Magic);put32(Version);put32(generation);put32(value.era);for(uint8_t i=0;i<PP_MAX_ENTRIES;++i)put64(value.pb[i]);put64(value.track);bytes[p++]=value.trackLane;put32(sum(bytes,EncodedBytes-4));
  }
  Copy readCopy(unsigned slot,uint32_t&generation,Data&out){
    using Read = Store::ReadResult;
    uint8_t bytes[EncodedBytes]{};
    const auto current = store_.readResult(slot, bytes, sizeof(bytes));
    if (current == Read::Busy) return Copy::Busy;
    if (current == Read::Failed) return Copy::Unavailable;
    if (current == Read::Readable && decode(bytes, sizeof(bytes), generation, out)) return Copy::Valid;
    auto legacyStatus = Read::Missing;
    if (slot == Slot) {
      uint8_t legacy[LegacyEncodedBytes]{};
      legacyStatus = store_.readResult(slot, legacy, sizeof(legacy));
      if (legacyStatus == Read::Busy) return Copy::Busy;
      if (legacyStatus == Read::Failed) return Copy::Unavailable;
      if (legacyStatus == Read::Readable && decode(legacy, sizeof(legacy), generation, out)) return Copy::Valid;
    }
    return current == Read::Missing && legacyStatus == Read::Missing ? Copy::Missing : Copy::Corrupt;
  }
  bool ensure() {
    if (!store_.available()) return false;
    if (scanned_) return metadataReadable_;
    Data primary{},alternate{};uint32_t primaryGeneration=0,alternateGeneration=0;
    const auto primaryStatus = readCopy(Slot, primaryGeneration, primary);
    const auto alternateStatus = readCopy(AlternateSlot, alternateGeneration, alternate);
    if (primaryStatus == Copy::Busy || alternateStatus == Copy::Busy) return false;
    const bool primaryValid = primaryStatus == Copy::Valid;
    const bool alternateValid = alternateStatus == Copy::Valid;
    if(primaryValid&&(!alternateValid||primaryGeneration>=alternateGeneration)){data_=primary;generation_=primaryGeneration;activeSlot_=Slot;}
    else if(alternateValid){data_=alternate;generation_=alternateGeneration;activeSlot_=AlternateSlot;}
    metadataReadable_ = primaryValid || alternateValid ||
        (primaryStatus == Copy::Missing && alternateStatus == Copy::Missing);
    metadataWritable_ = metadataReadable_ &&
        primaryStatus != Copy::Unavailable && alternateStatus != Copy::Unavailable;
    scanned_ = true;
    return metadataReadable_;
  }
  bool publish(const Data&candidate){
    if(generation_==0xffffffffu)return false;
    const uint32_t nextGeneration=generation_+1;
    const unsigned target=activeSlot_==Slot?AlternateSlot:Slot;
    uint8_t bytes[EncodedBytes]{};encode(candidate,nextGeneration,bytes);
    if(!store_.writeTrackRecord(target,bytes,sizeof(bytes)))return false;
    uint8_t verified[EncodedBytes]{};Data decoded{};uint32_t verifiedGeneration=0;
    if(!store_.read(target,verified,sizeof(verified))||!decode(verified,sizeof(verified),verifiedGeneration,decoded)||verifiedGeneration!=nextGeneration)return false;
    data_=candidate;generation_=nextGeneration;activeSlot_=target;return true;
  }
  static void recompute(Data&value){value.track=0;value.trackLane=0;for(uint8_t i=0;i<PP_MAX_ENTRIES;++i)if(value.pb[i]&&(!value.track||value.pb[i]<value.track)){value.track=value.pb[i];value.trackLane=i+1;}}
};

}

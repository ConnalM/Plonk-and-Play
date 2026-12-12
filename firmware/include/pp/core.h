#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

#ifndef PP_MAX_ENTRIES
#define PP_MAX_ENTRIES 8
#endif
static_assert(PP_MAX_ENTRIES > 0 && PP_MAX_ENTRIES <= 255, "PP_MAX_ENTRIES must fit entry counts");

namespace pp {
using Time = uint64_t; // Monotonic microseconds in this controller boot's domain.
// Frozen racer names are bounded by the saved-MUG catalog contract.  The
// common boundary keeps Session Definition and result/history records
// independent of the catalog implementation while preserving the same UTF-8
// byte capacity at every persistence boundary.
static constexpr size_t MugNameMaxBytes = 160;
inline void copyMugName(char* destination, const char* source, uint32_t id) {
  if (!destination) return;
  if (source && source[0]) {
    strncpy(destination, source, MugNameMaxBytes);
    destination[MugNameMaxBytes] = '\0';
    return;
  }
  snprintf(destination, MugNameMaxBytes + 1, "MUG %lu", static_cast<unsigned long>(id));
}
struct LapRecord { uint32_t lapNumber=0; Time startTime=0,finishTime=0,lapTime=0,racingFinishTime=0; bool valid=false; };
class DetailSource {
public:
  virtual ~DetailSource() = default;
  virtual uint8_t detailEntryCount() const = 0;
  // Results are published in sporting order, while a streamed detail source
  // retains the session entry order.  Sources which can identify entries
  // should override this so presentation can select the matching stream
  // without assuming either ordering.
  virtual uint32_t detailEntryId(uint8_t entry) const { (void)entry; return 0; }
  virtual uint32_t detailRecordCount(uint8_t entry) const = 0;
  virtual bool readDetail(uint8_t entry,uint32_t index,LapRecord& out) const = 0;
  virtual bool detailComplete() const = 0;
};
enum class Role : uint8_t { Lifecycle, Memory, Input, RaceControl, RaceEngine, Output, Presentation, Diagnostics };
constexpr uint16_t mask(Role r) { return uint16_t(1u << unsigned(r)); }
enum class SessionMode : uint8_t { None=0, LapRace=1, OpenPractice=2, Endurance=3
#ifdef PP_TIMED_STAGE_ENGINEERING
  , TimedStage=4
#endif
#ifdef PP_DRAG_ENGINEERING
  , Drag=5
#endif
};
// Numeric values through DiagnosticProbe are the accepted Stage 7 compatibility baseline.
// Stage 14C appends EnduranceExpired; earlier values remain stable.
enum class Type : uint8_t { LoadConfiguration=0, ConfigurationLoaded=1, InputEvent=2, GoScheduled=3, LapCompleted=4, CompetitionComplete=5, NoticeboardChanged=6, DiagnosticProbe=7, StartRequest=8, RequestResult=9, RaceIntegrityFault=10, SessionOperationRequest=11, SessionOperation=12, InputSettlement=13, PauseSettled=14, Paused=15, RestartScheduled=16, Resumed=17, FinishSettlement=18, FinishSettled=19, FalseStart=20, HistoryStored=21, StorageFault=22, EnduranceExpired=23, SetupRequest=24, Count=25 };
enum class ClientContext : uint8_t { Spectator, RaceDirectorSmug, StandaloneTaster };
enum class RequestResult : uint8_t { Accepted, Rejected };
enum class RequestRejection : uint8_t { None, PermissionDenied, LifecycleNotStartable, InvalidRaceSetup, RequiredCapabilityUnavailable, SessionDefinitionUnavailable, LifecycleNotPausable, LifecycleNotRestartable, PauseSettlementPending, LifecycleNotRaceAgain, ConfirmationRequired, LifecycleNotAbandonable, StorageUnavailable, LifecycleNotResumable, LifecycleNotEndable, ProposalRevisionConflict, LifecycleNotPracticeAgain };
enum class RaceIntegrityReason : uint8_t { None, InputEventDeliveryOverrun };
// These are request values, not Message Type values.  They are deliberately
// appended so the established Stage 11/12 operation values retain meaning.
enum class SessionOperation : uint8_t { Pause, HonourRestart, GridRestart, RaceAgain, RestartRace, EndRace, ClearHistory, ClearLane1Records, ClearLane2Records, ClearTrackRecord, ClearAllRecords, Resume, EndSession, SkipFinishDisplay, PracticeAgain };
enum class SetupChange : uint8_t { Replace = 1 };
enum class RestartMethod : uint8_t { None, Honour, Grid };
struct InputIdentity {
  uint32_t device;
  uint16_t capability;
  constexpr InputIdentity(uint32_t deviceValue=0, uint16_t capabilityValue=0):device(deviceValue),capability(capabilityValue) {}
  constexpr bool operator==(const InputIdentity& other) const { return device==other.device && capability==other.capability; }
  constexpr bool operator!=(const InputIdentity& other) const { return !(*this==other); }
};
struct Configuration {
  uint16_t lanes = 2;
  uint32_t laps = 10;
  uint16_t durationMinutes = 10;
  uint32_t optionalFeatures = 0;
  bool soundIfAvailable = true;
  bool powerIfAvailable = true;
  // Only Lap Race is implemented as proposed data, not executable race logic.
  uint8_t mode = 1;
  // The remembered two-lane racer selection belongs to the same working
  // configuration record as ordinary race settings.  These are stable MUG
  // identities, not lane or detector identities.
  uint32_t lane1MugId = 1;
  uint32_t lane2MugId = 2;
};
inline bool valid(const Configuration& c) {
  // The shared record retains positive lap targets from legacy and Browser
  // settings. The Taster bounds only its own explicit distance adjustments.
  return c.lanes > 0 && c.lanes <= PP_MAX_ENTRIES && c.laps > 0 &&
         (c.mode != static_cast<uint8_t>(SessionMode::Endurance) ||
          (c.durationMinutes > 0 && c.durationMinutes <= 999)) &&
         c.mode >= static_cast<uint8_t>(SessionMode::LapRace) &&
         c.mode <= static_cast<uint8_t>(SessionMode::Endurance) &&
         c.optionalFeatures == 0 && c.lane1MugId != 0 &&
         (c.lanes < 2 || (c.lane2MugId != 0 && c.lane1MugId != c.lane2MugId));
}
enum class LoadStatus : uint8_t { Remembered, DefaultsMissing, DefaultsInvalid, DefaultsStorageError };
struct Message {
  Type type = Type::DiagnosticProbe;
  uint16_t source = 0; // Set by bus, never trusted from a caller.
#ifdef PP_TIMED_STAGE_ENGINEERING
  Time countdownAt = 0;
#endif
#ifdef PP_DRAG_ENGINEERING
  Time treeStart=0;
#endif
  Time relevantTime = 0;
  uint32_t correlation = 0;
  uint64_t controlOwner = 0;
  uint32_t eventId = 0;
  uint32_t raceEntryId = 0;
  Time lapTime = 0;
  InputIdentity input{};
  // Pending Track Setup assignment request.  These fields are carried by the
  // existing Presentation -> Race Control SetupRequest; they do not alter
  // detector event semantics or create a second configuration authority.
  InputIdentity setupLane1{};
  InputIdentity setupLane2{};
  uint8_t setupAssignmentMask = 0;
  uint32_t setupLane1MugId = 0;
  uint32_t setupLane2MugId = 0;
  uint8_t setupRacerAssignmentMask = 0;
  Configuration configuration{};
  LoadStatus loadStatus = LoadStatus::DefaultsMissing;
  uint32_t probe = 0;
  ClientContext clientContext = ClientContext::Spectator;
  RequestResult requestResult = RequestResult::Rejected;
  RequestRejection rejection = RequestRejection::None;
  RaceIntegrityReason integrityReason = RaceIntegrityReason::None;
  SessionOperation operation = SessionOperation::Pause;
  SessionMode sessionMode = SessionMode::LapRace;
  RestartMethod restartMethod = RestartMethod::None;
  union { uint32_t historySequence = 0; uint32_t proposalRevision; };
  union { uint32_t lapNumber = 0; uint32_t setupLapTarget; };
  union { uint16_t durationMinutes = 0; uint16_t setupDurationMinutes; };
  union { uint8_t finishPolicy = 0; uint8_t setupFinishPolicy; };
};
// Coherent Browser authority stamp for the optional remote Taster.
// A zero generation means unavailable/exhausted, never a permission.
struct StandaloneAuthorityStamp { uint64_t generation=0; bool allowed=false; };
class StartAuthority {
public:
  virtual bool authorizesStart(uint64_t owner) const = 0;
  virtual bool hasController() const = 0;
  // Older/local fixtures need not implement the remote capability. Fail closed.
  virtual StandaloneAuthorityStamp standaloneStamp() const { return {}; }
  // Atomic linearisation of remote execution against committed lease changes.
  // No network, storage or race processing may run under the authority lock.
  virtual bool claimStandalone(uint64_t) const { return false; }
  virtual ~StartAuthority() = default;
};
enum class Delivery { Delivered, Forbidden, Invalid, NoSubscribers, Full };
class Bus {
public:
  static constexpr size_t Participants = 12;
#if defined(PP_STAGE14A_ACCEPTANCE) || defined(PP_STAGE14B_ACCEPTANCE)
  // The deterministic four-entry acceptance image has a reduced queue depth
  // solely to keep its diagnostic fixture within the ESP32 DRAM budget.  The
  // production/default bus contract remains Depth=16.
  static constexpr size_t Depth = 4;
#else
  static constexpr size_t Depth = 16;
#endif
  struct Endpoint { uint16_t id; Endpoint(uint16_t value=0):id(value) {} };
  Endpoint attach(Role role) {
    if (count_ == Participants) return {};
    slots_[count_].role = role;
    return {uint16_t(++count_)};
  }
  bool subscribe(Endpoint e, Type t) {
    auto* s = slot(e);
    if (!s || unsigned(t) >= unsigned(Type::Count) || !(consumers(t) & mask(s->role))) return false;
    s->subscriptions |= uint32_t(1u << unsigned(t)); return true;
  }
  bool unsubscribe(Endpoint e, Type t) {
    auto* s = slot(e);
    if (!s || unsigned(t) >= unsigned(Type::Count) || !(consumers(t) & mask(s->role))) return false;
    s->subscriptions &= uint32_t(~(1u << unsigned(t))); return true;
  }
  Delivery publish(Endpoint e, Message m) {
    auto* sender = slot(e);
    if (!sender || unsigned(m.type) >= unsigned(Type::Count)) return Delivery::Invalid;
    if (!(publishers(m.type) & mask(sender->role))) return Delivery::Forbidden;
    if ((m.type == Type::LoadConfiguration || m.type == Type::ConfigurationLoaded || m.type == Type::StartRequest || m.type == Type::RequestResult || m.type == Type::SessionOperationRequest) && m.correlation == 0) return Delivery::Invalid;
    size_t recipients = 0;
    for (size_t i=0;i<count_;++i) if (interested(slots_[i], m.type)) {
      ++recipients;
      // These current presentation deliveries are individually best-effort:
      // Noticeboard change may be superseded, and presentation Facts can be
      // lost without changing authoritative operation. Future Presentation
      // message types remain reliable unless their contract says otherwise.
      if (slots_[i].size == Depth && !((slots_[i].role == Role::Presentation && presentationBestEffort(m.type)) || (slots_[i].role == Role::Diagnostics && m.type == Type::InputEvent) || (m.type == Type::RaceIntegrityFault && slots_[i].role == Role::RaceEngine))) return Delivery::Full;
    }
    if (!recipients) return Delivery::NoSubscribers;
    m.source = e.id;
    // Atomic fan-out: explicit failure, never a partially delivered publication.
    for (size_t i=0;i<count_;++i) if (interested(slots_[i], m.type)) {
      auto& s=slots_[i]; if(s.size==Depth&&((s.role==Role::Presentation&&presentationBestEffort(m.type))||(s.role==Role::Diagnostics&&m.type==Type::InputEvent)))continue;
      if(s.size==Depth&&m.type==Type::RaceIntegrityFault&&s.role==Role::RaceEngine){s.head=0;s.size=0;}
      s.queue[(s.head+s.size)%Depth]=m; ++s.size;
    }
    return Delivery::Delivered;
  }
  bool receive(Endpoint e, Message& out) {
    auto* s=slot(e); if (!s || !s->size) return false;
    out=s->queue[s->head]; s->head=(s->head+1)%Depth; --s->size; return true;
  }
  size_t queued(Endpoint e) const { const auto* s=slot(e); return s?s->size:0; }
private:
  struct Slot { Role role=Role::Diagnostics; uint32_t subscriptions=0; Message queue[Depth]{}; size_t head=0,size=0; };
  Slot slots_[Participants]{}; size_t count_=0;
  Slot* slot(Endpoint e) { return e.id && e.id<=count_ ? &slots_[e.id-1] : nullptr; }
  const Slot* slot(Endpoint e) const { return e.id && e.id<=count_ ? &slots_[e.id-1] : nullptr; }
  static bool interested(const Slot& s, Type t) { return s.subscriptions & (1u << unsigned(t)); }
  static bool presentationBestEffort(Type t) {
    switch(t) {
      case Type::GoScheduled:
      case Type::LapCompleted:
      case Type::CompetitionComplete:
      case Type::NoticeboardChanged: return true;
      default: return false;
    }
  }
  static uint16_t publishers(Type t) {
    switch(t) {
      case Type::LoadConfiguration: return mask(Role::Lifecycle);
      case Type::ConfigurationLoaded: return mask(Role::Memory);
      case Type::InputEvent: return mask(Role::Input);
      case Type::StartRequest: return mask(Role::Presentation);
      case Type::RequestResult: return mask(Role::RaceControl);
      case Type::RaceIntegrityFault: return mask(Role::Input);
      case Type::SessionOperationRequest: return mask(Role::Presentation);
      case Type::SessionOperation: return mask(Role::RaceControl);
      case Type::InputSettlement: return mask(Role::Input);
      case Type::PauseSettled: return mask(Role::RaceEngine);
      case Type::FinishSettlement: return mask(Role::RaceEngine);
      case Type::FinishSettled: return mask(Role::Input);
      case Type::Paused: case Type::RestartScheduled: case Type::Resumed: return mask(Role::RaceControl);
      case Type::GoScheduled: return mask(Role::RaceControl);
      case Type::LapCompleted: return mask(Role::RaceEngine);
      case Type::CompetitionComplete: return mask(Role::RaceEngine);
      case Type::NoticeboardChanged: return mask(Role::RaceControl)|mask(Role::RaceEngine);
      case Type::DiagnosticProbe: return mask(Role::Diagnostics);
      case Type::FalseStart: return mask(Role::RaceEngine);
      case Type::HistoryStored: case Type::StorageFault: return mask(Role::RaceEngine);
      case Type::EnduranceExpired: return mask(Role::RaceControl);
      case Type::SetupRequest: return mask(Role::Presentation);
      default: return 0;
    }
  }
  static uint16_t consumers(Type t) {
    switch(t) {
      case Type::LoadConfiguration: return mask(Role::Memory);
      case Type::ConfigurationLoaded: return mask(Role::Lifecycle);
      case Type::InputEvent: return mask(Role::RaceEngine)|mask(Role::Diagnostics);
      case Type::StartRequest: return mask(Role::RaceControl)|mask(Role::Diagnostics);
      case Type::RequestResult: return mask(Role::Presentation)|mask(Role::Diagnostics);
      case Type::RaceIntegrityFault: return mask(Role::RaceControl)|mask(Role::RaceEngine)|mask(Role::Diagnostics);
      case Type::SessionOperationRequest: return mask(Role::RaceControl)|mask(Role::Diagnostics);
      case Type::SetupRequest: return mask(Role::RaceControl)|mask(Role::Diagnostics);
      case Type::SessionOperation: return mask(Role::RaceEngine)|mask(Role::Input)|mask(Role::Diagnostics);
      case Type::InputSettlement: return mask(Role::RaceEngine)|mask(Role::Diagnostics);
      case Type::FinishSettlement: return mask(Role::Input)|mask(Role::Diagnostics);
      case Type::FinishSettled: return mask(Role::RaceEngine)|mask(Role::Diagnostics);
      case Type::PauseSettled: return mask(Role::RaceControl)|mask(Role::Diagnostics);
      case Type::Paused: case Type::RestartScheduled: case Type::Resumed: return mask(Role::Presentation)|mask(Role::Diagnostics);
      case Type::GoScheduled: return mask(Role::RaceEngine)|mask(Role::Presentation)|mask(Role::Diagnostics);
      case Type::LapCompleted: return mask(Role::Presentation)|mask(Role::Diagnostics);
      case Type::CompetitionComplete: return mask(Role::RaceControl)|mask(Role::Presentation)|mask(Role::Diagnostics);
      case Type::NoticeboardChanged: return mask(Role::Presentation)|mask(Role::Diagnostics);
      case Type::DiagnosticProbe: return mask(Role::Diagnostics);
      case Type::FalseStart: return mask(Role::RaceControl)|mask(Role::Presentation)|mask(Role::Diagnostics);
      case Type::HistoryStored: case Type::StorageFault: return mask(Role::RaceControl)|mask(Role::Presentation)|mask(Role::Diagnostics);
      case Type::EnduranceExpired: return mask(Role::RaceEngine)|mask(Role::RaceControl)|mask(Role::Presentation)|mask(Role::Diagnostics);
      default: return 0;
    }
  }
};

// Storage technology remains behind Memory. False read means absent or invalid;
// available() distinguishes a failed storage service from first commissioning.
// The optional capacity/health seam is deliberately advisory: it never becomes
// race authority and existing backends retain their old behaviour by default.
enum class StoreHealth : uint8_t { Unknown, Healthy, Low, Insufficient, Unavailable, Corrupt, Unsupported };
class Store {
public:
  enum class ReadResult : uint8_t { Missing, Readable, Failed, Busy };
  virtual bool available() const = 0;
  virtual bool read(unsigned slot, uint8_t* data, size_t size) = 0;
  // A legacy Store may only expose the historical boolean read contract. Its
  // false result remains a missing/invalid record for compatibility; the
  // production SD backend overrides this seam so an I/O failure cannot be
  // mistaken for a first-use empty namespace.
  virtual ReadResult readResult(unsigned slot, uint8_t* data, size_t size) {
    return read(slot, data, size) ? ReadResult::Readable : ReadResult::Missing;
  }
  virtual bool write(unsigned slot, const uint8_t* data, size_t size) = 0;
  // Payload transactions may explicitly replace a slot that the caller has
  // proven is absent from committed metadata. Metadata writes continue to use
  // write(), which never removes an existing target before publication.
  virtual bool writeUnreferenced(unsigned slot, const uint8_t* data, size_t size) {
    return write(slot, data, size);
  }
  // Metadata publication has its own replacement boundary.  Backends that
  // support transactional alternating metadata slots override this method;
  // the default preserves source compatibility for simple stores.
  virtual bool writeMetadata(unsigned slot, const uint8_t* data, size_t size) {
    return write(slot, data, size);
  }
  // Track Record publication has its own A/B boundary.  A backend may
  // replace only the inactive copy after the candidate has been staged and
  // verified; generic Store::write() semantics remain non-replacing.
  virtual bool writeTrackRecord(unsigned slot, const uint8_t* data, size_t size) {
    return write(slot, data, size);
  }
  // Destructive settings erase. Backends opt in explicitly; legacy/fake
  // stores remain source-compatible and report unsupported by default.
  virtual bool clear() { return false; }
  virtual StoreHealth health() const { return available() ? StoreHealth::Healthy : StoreHealth::Unavailable; }
  virtual uint64_t totalBytes() const { return 0; }
  virtual uint64_t freeBytes() const { return 0; }
  // Backends may conservatively reject a transaction before creating its
  // temporary object. The default keeps legacy/fake stores source-compatible.
  virtual bool canWrite(size_t bytes) const { (void)bytes; return available(); }
  // Reclamation is post-commit housekeeping. A backend that has no physical
  // object to remove can accept it as a no-op.
  virtual bool reclaim(unsigned slot) { (void)slot; return true; }
  virtual ~Store() = default;
};
class RacerSelectionPersistence {
public:
  virtual ~RacerSelectionPersistence() = default;
  virtual bool save(uint32_t lane1MugId, uint32_t lane2MugId) = 0;
  virtual bool saveRaceSettings(SessionMode mode, uint32_t laps,
                                uint16_t durationMinutes) {
    (void)mode; (void)laps; (void)durationMinutes; return true;
  }
};
class Memory : public RacerSelectionPersistence {
public:
  static constexpr size_t RecordSize=36;
  static constexpr size_t LegacyRecordSize=32;
  // Slot 5 is an unreferenced staging object.  Slots 0 and 1 remain the only
  // remembered configuration namespace considered by load().
  static constexpr unsigned StagingSlot=5;
  explicit Memory(Store& s):store_(s) {}
  LoadStatus load(Configuration& c) {
    c=Configuration{};
    if (!store_.available()) return LoadStatus::DefaultsStorageError;
    uint8_t a[RecordSize]{},b[RecordSize]{};
    Configuration ca,cb; uint32_t ga=0,gb=0;
    auto readSlot = [this](unsigned slot, uint8_t* current,
                           Configuration& decoded, uint32_t& generation,
                           bool& present) {
      present = store_.read(slot, current, RecordSize);
      if (present && decode(current, decoded, generation)) return true;
      uint8_t legacy[LegacyRecordSize]{};
      const bool legacyPresent = store_.read(slot, legacy, LegacyRecordSize);
      present = present || legacyPresent;
      if (legacyPresent &&
          decode(legacy, decoded, generation)) return true;
      return false;
    };
    bool presentA=false,presentB=false;
    const bool va=readSlot(0,a,ca,ga,presentA), vb=readSlot(1,b,cb,gb,presentB);
    if (!va&&!vb) { current_=c; loaded_=true; return presentA||presentB ? LoadStatus::DefaultsInvalid : LoadStatus::DefaultsMissing; }
    const bool useB=vb&&(!va || gb>ga);
    c=useB?cb:ca; generation_=useB?gb:ga; active_=useB?1:0; current_=c; loaded_=true;
    return LoadStatus::Remembered;
  }
  bool save(const Configuration& c) {
    if (!store_.available() || !valid(c) || generation_==UINT32_MAX) return false;
    uint8_t bytes[RecordSize]{}; encode(c,generation_+1,bytes);
    const unsigned target=1-active_;
    // Stage outside the remembered A/B namespace.  A failed write, read-back
    // or cleanup can therefore never make a rejected racer selection win
    // reconstruction after restart.
    if (!store_.writeUnreferenced(StagingSlot,bytes,sizeof(bytes))) return false;
    uint8_t verify[RecordSize]{};
    if (!store_.read(StagingSlot,verify,sizeof(verify)) || memcmp(bytes,verify,sizeof(bytes))) {
      (void)store_.reclaim(StagingSlot);
      return false;
    }
    // This is the sole remembered-configuration publication boundary.  Store
    // metadata semantics preserve the previous authoritative A/B state when
    // publication reports failure.
    if (!store_.writeMetadata(target,bytes,sizeof(bytes))) {
      (void)store_.reclaim(StagingSlot);
      return false;
    }
    // Cleanup is post-publication housekeeping; load() never considers the
    // staging object authoritative, even if reclamation fails.
    (void)store_.reclaim(StagingSlot);
    active_=target; ++generation_; current_=c; loaded_=true; return true;
  }
  bool save(uint32_t lane1MugId, uint32_t lane2MugId) override {
    if (!loaded_) { Configuration ignored{}; const LoadStatus status=load(ignored); if (status==LoadStatus::DefaultsStorageError) return false; }
    Configuration candidate=current_;
    candidate.lane1MugId=lane1MugId; candidate.lane2MugId=lane2MugId;
    return save(candidate);
  }
  bool saveRaceSettings(SessionMode mode, uint32_t laps,
                        uint16_t durationMinutes) override {
    if (!loaded_) { Configuration ignored{}; const LoadStatus status=load(ignored); if (status==LoadStatus::DefaultsStorageError) return false; }
    Configuration candidate=current_;
    candidate.mode=static_cast<uint8_t>(mode);
    candidate.laps=laps ? laps : (candidate.laps ? candidate.laps : 10);
    if (mode == SessionMode::Endurance || durationMinutes) candidate.durationMinutes=durationMinutes;
    return save(candidate);
  }
  bool resetToDefaults() { return save(Configuration{}); }
  bool erase() { return store_.available() && store_.clear(); }
  static void encode(const Configuration& c,uint32_t generation,uint8_t* p) {
    memset(p,0,RecordSize); put(p,0x33505043); put(p+4,generation);
    p[8]=static_cast<uint8_t>(c.lanes); put(p+9,c.lane1MugId); put(p+13,c.laps);
    put(p+17,c.optionalFeatures); p[21]=c.soundIfAvailable; p[22]=c.powerIfAvailable;
    p[23]=c.mode; put(p+24,c.lane2MugId); put(p+28,c.durationMinutes);
    put(p+32,checksum(p,32));
  }
private:
  Store& store_; uint32_t generation_=0; unsigned active_=1; Configuration current_{}; bool loaded_=false;
  static void put(uint8_t* p,uint32_t v) { for(unsigned i=0;i<4;++i)p[i]=uint8_t(v>>(8*i)); }
  static uint32_t get(const uint8_t* p) { uint32_t v=0;for(unsigned i=0;i<4;++i)v|=uint32_t(p[i])<<(8*i);return v; }
  static uint32_t checksum(const uint8_t* p,size_t n) { uint32_t h=2166136261u;while(n--)h=(h^*p++)*16777619u;return h; }
  static bool decode(const uint8_t* p,Configuration& c,uint32_t& generation) {
    const uint32_t magic=get(p);
    if (magic==0x33505043) {
      if (get(p+32)!=checksum(p,32)) return false;
      if (p[21]>1 || p[22]>1) return false;
      c.lanes=p[8]; c.lane1MugId=get(p+9); c.laps=get(p+13); c.optionalFeatures=get(p+17);
      c.soundIfAvailable=p[21]; c.powerIfAvailable=p[22]; c.mode=p[23];
      c.lane2MugId=get(p+24); c.durationMinutes=static_cast<uint16_t>(get(p+28));
    } else {
      if((magic!=0x31505043 && magic!=0x32505043) || get(p+28)!=checksum(p,28)) return false;
      c.durationMinutes=10;
      if(magic==0x31505043) {
        if(p[20]>1 || p[21]>1) return false;
        c.lanes=static_cast<uint16_t>(get(p+8)); c.laps=get(p+12); c.optionalFeatures=get(p+16);
        c.soundIfAvailable=p[20]; c.powerIfAvailable=p[21]; c.mode=p[22];
        c.lane1MugId=1; c.lane2MugId=2;
      } else {
        if(p[21]>1 || p[22]>1) return false;
        c.lanes=p[8]; c.lane1MugId=get(p+9); c.laps=get(p+13); c.optionalFeatures=get(p+17);
        c.soundIfAvailable=p[21]; c.powerIfAvailable=p[22]; c.mode=p[23]; c.lane2MugId=get(p+24);
      }
    }
    generation=get(p+4);
    return generation>0&&valid(c);
  }
};

// The simulated detector is one Input Device within the Input Module. Its native
// source state, filtering and re-arm state stay here: they never become bus data.
class SimulatedDetector {
public:
  static constexpr Time DetectionStableUs = 20000;
  static constexpr Time ClearStableUs = 20000;
  SimulatedDetector()=default;
  explicit SimulatedDetector(InputIdentity identity):identity_(identity) {}
  void setIdentity(InputIdentity identity){identity_=identity;sourceActive_=false;armed_=true;stableSince_=0;}
  // Returns a clean trigger only after the source has been stable long enough.
  // The returned time is when recognition became true, rather than later polling.
  bool sample(bool active, Time sampleTime, Time& triggerTime) {
    if (active != sourceActive_) { sourceActive_=active; stableSince_=sampleTime; }
    if (armed_) {
      if (sourceActive_ && sampleTime-stableSince_>=DetectionStableUs) {
        armed_=false; triggerTime=stableSince_+DetectionStableUs; return true;
      }
    } else if (!sourceActive_ && sampleTime-stableSince_>=ClearStableUs) {
      armed_=true;
    }
    return false;
  }
#ifdef PP_DRAG_ENGINEERING
  bool stableBlocked() const { return !armed_; }
  bool confirmedClear(Time now) const {
    return armed_ && !sourceActive_ && now>=stableSince_ && now-stableSince_>=ClearStableUs;
  }
#endif
  InputIdentity identity() const { return identity_; }
private:
  InputIdentity identity_;
  bool sourceActive_=false;
  bool armed_=true;
  Time stableSince_=0;
};

// Detector availability/health is authoritative at the Input Module boundary.
// The configured identity is stable: a newly observed identity is reported as
// a replacement candidate and is never silently adopted or assigned a lane.
enum class DetectorAvailability : uint8_t { Missing, Available };
enum class DetectorHealth : uint8_t { Unknown, Healthy, Fault, ReplacementRequired };
struct DetectorStatus {
  InputIdentity identity{};
  InputIdentity observedIdentity{};
  DetectorAvailability availability=DetectorAvailability::Missing;
  DetectorHealth health=DetectorHealth::Unknown;
  bool replacementRequired=false;
  bool healthy() const { return availability==DetectorAvailability::Available && health==DetectorHealth::Healthy && !replacementRequired; }
};

// Source-specific detector work sits behind this boundary.  A physical
// provider can replace the deterministic provider without changing Input
// Module publication, event identity/timestamp or downstream consumers.
class DetectorProvider {
public:
  virtual ~DetectorProvider() = default;
  virtual uint8_t detectorCount() const = 0;
  virtual bool sample(uint8_t index, Time sampleTime, Time& triggerTime) = 0;
#ifdef PP_DRAG_ENGINEERING
  enum class Staging { Approach, RollBack, Ready };
  virtual Staging staging() const { return Staging::Approach; }
  virtual bool stagedClear() const { return false; }
  virtual void resetStaging() {}
#endif
  virtual DetectorStatus status(uint8_t index) const = 0;
  // Test/simulation providers may expose a source stimulus seam. Physical
  // providers leave it as a no-op; it is never part of the event contract.
  virtual void setTestSource(uint8_t index, bool active) { (void)index; (void)active; }
};

// Deterministic two-lane provider used by development and host acceptance.
// It deliberately models health transitions without assigning racing roles.
class SimulatedDetectorProvider final : public DetectorProvider {
public:
  static constexpr size_t MaxDetectors=PP_MAX_ENTRIES;
  SimulatedDetectorProvider() {
    for (uint8_t i=0;i<MaxDetectors;++i) {
      const InputIdentity id=InputModuleIdentity(i);
      detectors_[i].setIdentity(id);
      statuses_[i].identity=id;
      statuses_[i].observedIdentity=id;
      statuses_[i].availability=DetectorAvailability::Available;
      statuses_[i].health=DetectorHealth::Healthy;
    }
  }
  uint8_t detectorCount() const override { return static_cast<uint8_t>(MaxDetectors); }
  bool sample(uint8_t index, Time sampleTime, Time& triggerTime) override {
    if (index>=MaxDetectors || !statuses_[index].healthy()) return false;
    const bool triggered=detectors_[index].sample(sources_[index],sampleTime,triggerTime);
#ifdef PP_DRAG_ENGINEERING
    if (index==0) {
      lastSample_=sampleTime;
      if (triggered) staged_=true;
    }
#endif
    return triggered;
  }
#ifdef PP_DRAG_ENGINEERING
  Staging staging() const override {
    if (!staged_ || !statuses_[0].healthy()) return Staging::Approach;
    return detectors_[0].stableBlocked() ? Staging::RollBack : Staging::Ready;
  }
  // Never start while an edge is waiting for debounce. Only stable
  // transitions change the displayed staging state.
  bool stagedClear() const override {
    return staging()==Staging::Ready && !sources_[0] && detectors_[0].confirmedClear(lastSample_);
  }
  void resetStaging() override { staged_=false; }
#endif
  DetectorStatus status(uint8_t index) const override {
    return index<MaxDetectors ? statuses_[index] : DetectorStatus{};
  }
  void setTestSource(uint8_t index, bool active) override { if (index<MaxDetectors) sources_[index]=active; }
  void setAvailable(uint8_t index, bool available) {
    if (index>=MaxDetectors) return;
    auto& s=statuses_[index];
#ifdef PP_DRAG_ENGINEERING
    if (!available && index==0) resetStaging();
#endif
    s.availability=available?DetectorAvailability::Available:DetectorAvailability::Missing;
    if (!available) { s.health=DetectorHealth::Unknown; return; }
    refreshHealth(index);
  }
  void setFault(uint8_t index, bool fault) {
    if (index>=MaxDetectors) return;
#ifdef PP_DRAG_ENGINEERING
    if (fault && index==0) resetStaging();
#endif
    faults_[index]=fault;
    refreshHealth(index);
  }
  void markReplacement(uint8_t index, InputIdentity replacement) {
    if (index>=MaxDetectors) return;
    auto& s=statuses_[index];
    s.observedIdentity=replacement;
    s.replacementRequired=replacement!=s.identity;
    s.availability=DetectorAvailability::Available;
    refreshHealth(index);
  }
private:
  static constexpr InputIdentity InputModuleIdentity(uint8_t index) { return InputIdentity(0x50500001u,uint16_t(index+1)); }
  void refreshHealth(uint8_t index) {
    auto& s=statuses_[index];
    if (s.replacementRequired) s.health=DetectorHealth::ReplacementRequired;
    else if (s.availability!=DetectorAvailability::Available) s.health=DetectorHealth::Unknown;
    else s.health=faults_[index]?DetectorHealth::Fault:DetectorHealth::Healthy;
  }
#ifdef PP_DRAG_ENGINEERING
  Time lastSample_=0;
  bool staged_=false;
#endif
  SimulatedDetector detectors_[MaxDetectors]{};
  bool sources_[MaxDetectors]{};
  bool faults_[MaxDetectors]{};
  DetectorStatus statuses_[MaxDetectors]{};
};

class InputModule {
public:
  static constexpr size_t ProtectedDepth=8;
  static constexpr size_t MaxDetectors=PP_MAX_ENTRIES;
  static constexpr InputIdentity simulatedDetectorIdentity(uint16_t index=0){return InputIdentity(0x50500001u,uint16_t(index+1));}
  static constexpr InputIdentity simulatedDetectorBIdentity(){return simulatedDetectorIdentity(1);}
  InputModule(Bus& bus,Bus::Endpoint endpoint,DetectorProvider& provider):endpoint(endpoint),bus_(bus),provider_(&provider){}
  Bus::Endpoint endpoint;
  void setSimulatedSource(bool active){setSimulatedSource(0,active);} void setSimulatedSourceB(bool active){setSimulatedSource(1,active);}
  void setSimulatedSource(uint8_t which,bool active){if(which<MaxDetectors)provider_->setTestSource(which,active);}
  void tick(Time now){drainOperations();for(uint8_t i=0;i<provider_->detectorCount()&&i<MaxDetectors;++i)sampleDetector(i,now);flush();settleIfReady();finishSettleIfReady();}
  void sampleSource(bool active,Time at){sampleSource(0,active,at);}
  void sampleSourceB(bool active,Time at){sampleSource(1,active,at);}
  void sampleSource(uint8_t which,bool active,Time at){if(which>=MaxDetectors)return;provider_->setTestSource(which,active);sampleDetector(which,at);}
  size_t detectorCount() const { return provider_->detectorCount(); }
  DetectorStatus detectorStatus(uint8_t index) const { return provider_->status(index); }
  void flush(){if(faulted_)return;while(size_){Delivery d=bus_.publish(endpoint,backlog_[head_]);lastDelivery_=d;if(d==Delivery::Delivered){head_=(head_+1)%ProtectedDepth;--size_;continue;}if(d==Delivery::Full)return;fault(Time{});return;}}
  void settleIfReady(){if(!settlementPending_||size_||settlementPublished_)return;Message s{};s.type=Type::InputSettlement;s.relevantTime=settlementAt_;Delivery d=bus_.publish(endpoint,s);lastDelivery_=d;if(d==Delivery::Delivered)settlementPublished_=true;else if(d!=Delivery::Full)fault(settlementAt_);}
  void sessionOperation(const Message&m){if(m.operation==SessionOperation::Pause){settlementPending_=true;settlementAt_=m.relevantTime;settlementPublished_=false;settleIfReady();}else if(m.operation==SessionOperation::HonourRestart||m.operation==SessionOperation::GridRestart){settlementPending_=false;settlementPublished_=false;settlementAt_=0;}}
  void drainOperations(){Message m;while(bus_.receive(endpoint,m)){if(m.type==Type::SessionOperation)sessionOperation(m);else if(m.type==Type::FinishSettlement){if(!finishSettlementPending_||m.relevantTime!=finishSettlementAt_)finishSettlementPublished_=false;finishSettlementPending_=true;finishSettlementAt_=m.relevantTime;}}} void finishSettleIfReady(){if(!finishSettlementPending_||size_||finishSettlementPublished_||faulted_)return;Message s{};s.type=Type::FinishSettled;s.relevantTime=finishSettlementAt_;if(bus_.publish(endpoint,s)==Delivery::Delivered){finishSettlementPublished_=true;finishSettlementPending_=false;}}
  uint32_t cleanTriggers()const{return cleanTriggers_;}Delivery lastDelivery()const{return lastDelivery_;}size_t protectedBacklogDepth()const{return size_;}size_t maximumProtectedBacklogDepth()const{return maxDepth_;}bool faulted()const{return faulted_;}
private:
  void sampleDetector(uint8_t which,Time at){if(which>=MaxDetectors)return;Time trigger=0;if(!provider_->sample(which,at,trigger))return;const DetectorStatus state=provider_->status(which);if(!state.healthy())return;++cleanTriggers_;Message e{};e.type=Type::InputEvent;e.input=state.identity;e.relevantTime=trigger;e.eventId=++nextEventId_;enqueue(e);flush();}
  void enqueue(const Message&e){if(faulted_)return;if(size_==ProtectedDepth){fault(e.relevantTime);return;}backlog_[(head_+size_)%ProtectedDepth]=e;++size_;if(size_>maxDepth_)maxDepth_=size_;}
  void fault(Time at){if(faulted_)return;faulted_=true;Message f{};f.type=Type::RaceIntegrityFault;f.relevantTime=at;f.integrityReason=RaceIntegrityReason::InputEventDeliveryOverrun;bus_.publish(endpoint,f);}
  Bus& bus_;DetectorProvider* provider_;Message backlog_[ProtectedDepth]{};size_t head_=0,size_=0,maxDepth_=0;uint32_t cleanTriggers_=0,nextEventId_=0;Delivery lastDelivery_=Delivery::NoSubscribers;bool faulted_=false;bool settlementPending_=false,settlementPublished_=false;Time settlementAt_=0;bool finishSettlementPending_=false,finishSettlementPublished_=false;Time finishSettlementAt_=0;
};
struct OutputModule { Bus::Endpoint endpoint; };
struct Presentation { Bus::Endpoint endpoint; };

class MemoryModule {
public:
  MemoryModule(Bus& bus,Bus::Endpoint endpoint,Memory& memory):bus_(bus),endpoint_(endpoint),memory_(memory) {}
  void tick() {
    if (pending_) { if(bus_.publish(endpoint_,response_)==Delivery::Delivered)pending_=false;return; }
    Message request;
    if(!bus_.receive(endpoint_,request))return;
    response_={}; response_.type=Type::ConfigurationLoaded;response_.correlation=request.correlation;
    response_.loadStatus=memory_.load(response_.configuration);
    pending_=true;
  }
private:
  Bus& bus_; Bus::Endpoint endpoint_; Memory& memory_; Message response_{}; bool pending_=false;
};
} // namespace pp

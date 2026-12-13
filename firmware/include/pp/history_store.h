#pragma once
#include "core.h"
#include <atomic>
#include <new>
#include <stdlib.h>
#ifdef ARDUINO
#include <Arduino.h>
#endif

namespace pp {

#if defined(PP_PSF28_ACCEPTANCE) && defined(ARDUINO)
// PSF.28 is a disposable hardware-acceptance fixture.  It is intentionally
// absent from normal production builds and only delays the already-verified
// payload transaction before metadata publication.
#ifndef PP_PSF28_WINDOW_MS
#define PP_PSF28_WINDOW_MS 15000UL
#endif
#endif

inline void historyCommitTrace(const char* operation, const char* stage,
                               size_t valueA=0, size_t valueB=0, bool ok=false) {
#ifdef ARDUINO
  if (ok) return;
  Serial.printf("[P8-P1] history_commit operation=%s stage=%s a=%lu b=%lu ok=%u\n",
                operation, stage, static_cast<unsigned long>(valueA),
                static_cast<unsigned long>(valueB), ok ? 1u : 0u);
#else
  (void)operation; (void)stage; (void)valueA; (void)valueB; (void)ok;
#endif
}

#if defined(PP_TIMED_STAGE_ENGINEERING) && defined(PP_DRAG_ENGINEERING) && !defined(ESP_PLATFORM) && !defined(ARDUINO)
#define PP_HOST_RUN_READER 1
#endif

class HistoryStore {
public:
  // V1 product retention.  Payload size is deliberately not a sporting or
  // product limit; the backend accepts the complete encoded race that the
  // available storage can commit.
  static constexpr uint8_t Capacity = 100;
  struct Entry { uint32_t sequence=0; uint32_t bytes=0; uint8_t slot=0; };
  virtual ~HistoryStore() = default;
#ifdef PP_HOST_RUN_READER
  // Only versioned stores expose encoded payloads to the read-only host adapter.
  virtual bool readRunPayload(uint32_t, uint8_t*, size_t, size_t&) { return false; }
#endif
  virtual bool append(const uint8_t* bytes, size_t length, uint32_t& sequence) = 0;
  virtual bool appendDetailed(const void*, size_t, const DetailSource&, uint32_t& sequence) { sequence=0; return false; }
  virtual bool loadNewest(uint8_t index, uint8_t* bytes, size_t capacity, size_t& length, uint32_t& sequence) = 0;
  virtual uint8_t count() = 0;
  struct IndexSnapshot {
    uint32_t sequences[Capacity]{};
    uint8_t count = 0;
  };
  virtual bool snapshotIndex(IndexSnapshot&) { return false; }
  virtual size_t payloadSize(uint8_t) { return 0; }
  virtual size_t maximumPayloadBytes() { return 0; }
  virtual bool loadSequence(uint32_t wanted, uint8_t* bytes, size_t capacity, size_t& length, uint32_t& sequence) {
    if (!wanted) return false;
    const uint8_t total = count();
    for (uint8_t i = 0; i < total; ++i) {
      size_t candidateLength = 0; uint32_t candidateSequence = 0;
      if (loadNewest(i, bytes, capacity, candidateLength, candidateSequence) && candidateSequence == wanted) {
        length = candidateLength; sequence = candidateSequence; return true;
      }
    }
    length = 0; sequence = 0; return false;
  }
  virtual bool clear() = 0;
  // Logical History health is intentionally separate from the physical SD
  // owner. Backends without a more specific integrity state report Unknown.
  virtual StoreHealth health() const { return StoreHealth::Unknown; }
};

// Transactional per-race HistoryStore.  Metadata is bounded while each race
// remains an independently committed payload, so History enumeration does not
// require loading all retained detail into RAM.
class SlotHistoryStore final : public HistoryStore {
public:
  explicit SlotHistoryStore(Store& store):store_(store){}
  ~SlotHistoryStore() override { delete reconstructionWorkspace_; delete commitWorkspace_; }

  bool reconstruct() {
    OperationGuard guard(operationBusy_);
    return guard && ensure();
  }

  bool append(const uint8_t* bytes, size_t length, uint32_t& sequence) override {
    OperationGuard guard(operationBusy_);
    if (!guard) { sequence = 0; historyCommitTrace("slot_append", "busy"); return false; }
    sequence = 0;
    if (!bytes || length == 0 || length > UINT32_MAX) { historyCommitTrace("slot_append", "input", length); return false; }
    if (!ensure() || !metadataWritable_) { historyCommitTrace("slot_append", "reconstruct"); return false; }
    if (meta_.generation == UINT32_MAX || meta_.nextSequence == UINT32_MAX) return false;
    // Leave room for the independently committed metadata candidate. This is
    // advisory for legacy backends and becomes a real free-space guard on SD.
    if (!store_.canWrite(length + EncodedMetadataBytes)) { historyCommitTrace("slot_append", "capacity", length, EncodedMetadataBytes); return false; }
    // Never overwrite a slot referenced by committed metadata. The spare half
    // of the bounded slot set is the staging area for a new transaction.
    const uint8_t slot = freeSlot();
    if (slot == InvalidSlot) { historyCommitTrace("slot_append", "slot"); return false; }
    // Acquire the bounded commit workspace before writing the payload.  A
    // workspace allocation failure therefore leaves no newly written,
    // unreferenced payload behind and cannot publish an uncommitted result.
    CommitWorkspace* workspace = ensureCommitWorkspace();
    if (!workspace) { historyCommitTrace("slot_append", "workspace"); return false; }
    uint8_t* verify = static_cast<uint8_t*>(malloc(length));
    if (!verify) { historyCommitTrace("slot_append", "payload_workspace", length); return false; }
    // The selected slot is absent from committed metadata. Its physical file
    // may nevertheless be an orphan from an older/failed transaction. Use the
    // explicit payload replacement boundary; metadata writes must retain the
    // ordinary non-overwriting Store::write() semantics.
#if defined(PP_PSF28_ACCEPTANCE) && defined(ARDUINO)
    psf28PersistenceBegin(slot, length);
#endif
    const bool payloadWritten = store_.writeUnreferenced(DataSlot + slot, bytes, length);
    const bool payloadVerified = payloadWritten && store_.read(DataSlot + slot, verify, length) &&
                                 memcmp(bytes, verify, length) == 0;
    free(verify);
    if (!payloadVerified) { historyCommitTrace("slot_append", "payload_verify", length, payloadWritten ? 1u : 0u); return false; }

#if defined(PP_PSF28_ACCEPTANCE) && defined(ARDUINO)
    psf28PowerCutWindow(slot, length);
#endif

    MetadataState& candidate = workspace->candidate;
    candidate = meta_;
    uint8_t evictedSlot = InvalidSlot;
    if (candidate.count == Capacity) {
      evictedSlot = candidate.entries[0].slot;
      for (uint8_t i = 1; i < candidate.count; ++i) candidate.entries[i - 1] = candidate.entries[i];
      --candidate.count;
    }
    sequence = ++candidate.nextSequence;
    Entry& entry = candidate.entries[candidate.count++];
    entry.sequence = sequence; entry.bytes = static_cast<uint32_t>(length); entry.slot = slot;
    candidate.generation = meta_.generation + 1;
    if (!publishMetadata(candidate)) { historyCommitTrace("slot_append", "metadata_publish", candidate.generation, sequence); (void)store_.reclaim(DataSlot + slot); sequence = 0; return false; }
    // The new metadata is authoritative before this cleanup runs. A failed
    // cleanup is harmless to logical History and is reported by the backend;
    // the fixed slot set still bounds physical growth.
    if (evictedSlot != InvalidSlot) (void)store_.reclaim(DataSlot + evictedSlot);
    return true;
  }

  bool loadNewest(uint8_t index, uint8_t* bytes, size_t capacity, size_t& length, uint32_t& sequence) override {
    OperationGuard guard(operationBusy_);
    if (!guard) { length = 0; sequence = 0; return false; }
    length = 0; sequence = 0;
    if (!bytes || !ensure() || index >= meta_.count) return false;
    const Entry& entry = meta_.entries[meta_.count - 1 - index];
    if (!entry.bytes || entry.bytes > capacity || entry.slot >= PhysicalSlots) return false;
    if (!store_.read(DataSlot + entry.slot, bytes, entry.bytes)) return false;
    length = entry.bytes; sequence = entry.sequence; return true;
  }

  bool snapshotIndex(IndexSnapshot& out) override {
    OperationGuard guard(operationBusy_);
    if (!guard || !ensure()) return false;
    out.count = meta_.count;
    for (uint8_t i = 0; i < meta_.count; ++i) {
      out.sequences[i] = meta_.entries[meta_.count - 1 - i].sequence;
    }
    return true;
  }

  bool loadSequence(uint32_t wanted, uint8_t* bytes, size_t capacity,
                    size_t& length, uint32_t& sequence) override {
    OperationGuard guard(operationBusy_);
    length = 0;
    sequence = 0;
    if (!guard || !wanted || !bytes || !ensure()) return false;
    for (uint8_t i = 0; i < meta_.count; ++i) {
      const auto& entry = meta_.entries[i];
      if (entry.sequence != wanted) continue;
      if (!entry.bytes || entry.bytes > capacity || entry.slot >= PhysicalSlots ||
          !store_.read(DataSlot + entry.slot, bytes, entry.bytes)) return false;
      length = entry.bytes;
      sequence = entry.sequence;
      return true;
    }
    return false;
  }

  uint8_t count() override { OperationGuard guard(operationBusy_); return guard && ensure() ? meta_.count : 0; }
  StoreHealth health() const override {
    if (!store_.available()) return StoreHealth::Unavailable;
    const auto namespaceHealth = metadataHealth_.load();
    return namespaceHealth == StoreHealth::Unknown ? store_.health() : namespaceHealth;
  }
  size_t payloadSize(uint8_t index) override { OperationGuard guard(operationBusy_); return guard && ensure()&&index<meta_.count ? meta_.entries[meta_.count-1-index].bytes : 0; }
  size_t maximumPayloadBytes() override { OperationGuard guard(operationBusy_); if(!guard||!ensure())return 0;size_t max=0;for(uint8_t i=0;i<meta_.count;++i)if(meta_.entries[i].bytes>max)max=meta_.entries[i].bytes;return max; }

  bool clear() override {
    OperationGuard guard(operationBusy_);
    if (!guard) return false;
    if (!ensure() || !metadataWritable_ || meta_.generation == UINT32_MAX) return false;
    CommitWorkspace* workspace = ensureCommitWorkspace();
    if (!workspace) return false;
    MetadataState& empty = workspace->candidate;
    empty = MetadataState{};
    empty.generation = meta_.generation + 1;
    empty.nextSequence = meta_.nextSequence;
    return publishMetadata(empty);
  }

private:
  static constexpr unsigned MetaSlotA = 6;
  // Keep the legacy metadata slot and development payload slots readable while
  // moving the second metadata copy beyond the 200 production data slots.
  static constexpr unsigned MetaSlotB = 208;
  static constexpr unsigned DataSlot = 8;
  static constexpr uint8_t PhysicalSlots = static_cast<uint8_t>(Capacity * 2);
  static constexpr uint8_t InvalidSlot = 0xff;
  static constexpr uint32_t Magic = 0x54524831u; // TRH1
  static constexpr uint16_t Version = 1;
  // header (20) + 100 entries (sequence u32, bytes u32, slot u8) + checksum.
  static constexpr size_t EncodedMetadataBytes = 924;
  static constexpr size_t LegacyMetadataBytes = 48;
  static constexpr uint8_t LegacyCapacity = 4;

  struct MetadataState { uint32_t generation=0, nextSequence=0; uint8_t count=0; Entry entries[Capacity]{}; };
  struct ReconstructionWorkspace {
    uint8_t a[EncodedMetadataBytes]{};
    uint8_t b[EncodedMetadataBytes]{};
    MetadataState va{};
    MetadataState vb{};
    uint8_t legacy[LegacyMetadataBytes]{};
  };
  struct CommitWorkspace {
    uint8_t bytes[EncodedMetadataBytes]{};
    uint8_t verify[EncodedMetadataBytes]{};
    MetadataState candidate{};
    MetadataState checked{};
  };
  class OperationGuard final {
  public:
    explicit OperationGuard(std::atomic_flag& flag):flag_(flag),held_(!flag_.test_and_set(std::memory_order_acquire)){}
    ~OperationGuard(){if(held_)flag_.clear(std::memory_order_release);}
    explicit operator bool() const { return held_; }
  private:
    std::atomic_flag& flag_;
    bool held_ = false;
  };

  Store& store_;
  MetadataState meta_{};
  unsigned activeMetaSlot_ = MetaSlotA;
  bool scanned_ = false;
  bool metadataReadable_ = false;
  bool metadataWritable_ = false;
  std::atomic<StoreHealth> metadataHealth_{StoreHealth::Unknown};
  ReconstructionWorkspace* reconstructionWorkspace_ = nullptr;
  CommitWorkspace* commitWorkspace_ = nullptr;
  mutable std::atomic_flag operationBusy_ = ATOMIC_FLAG_INIT;

#if defined(PP_PSF28_ACCEPTANCE) && defined(ARDUINO)
  bool psf28WindowConsumed_ = false;

  void psf28PersistenceBegin(uint8_t slot, size_t length) {
    if (psf28WindowConsumed_) return;
    Serial.printf("[PSF28] PSF28_PERSISTENCE_BEGIN kind=history_payload slot=%u bytes=%lu\n",
                  static_cast<unsigned>(slot), static_cast<unsigned long>(length));
  }

  void psf28PowerCutWindow(uint8_t slot, size_t length) {
    if (psf28WindowConsumed_) return;
    psf28WindowConsumed_ = true;
    Serial.printf("[PSF28] PSF28_POWER_CUT_WINDOW old_committed_state_preserved slot=%u bytes=%lu window_ms=%lu\n",
                  static_cast<unsigned>(slot), static_cast<unsigned long>(length),
                  static_cast<unsigned long>(PP_PSF28_WINDOW_MS));
    Serial.flush();
    const uint32_t started = millis();
    while (static_cast<uint32_t>(millis() - started) < PP_PSF28_WINDOW_MS) {
      delay(10);
    }
    Serial.printf("[PSF28] PSF28_POWER_CUT_WINDOW_EXPIRED slot=%u\n",
                  static_cast<unsigned>(slot));
  }
#endif

  static uint32_t checksum(const uint8_t* p, size_t n) { uint32_t h=2166136261u; while(n--) h=(h^*p++)*16777619u; return h; }
  static uint32_t get32(const uint8_t* p) { return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24); }
  static uint16_t get16(const uint8_t* p) { return uint16_t(p[0])|(uint16_t(p[1])<<8); }
  static void put32(uint8_t* p,uint32_t v) { for(unsigned i=0;i<4;++i)p[i]=uint8_t(v>>(8*i)); }
  static void put16(uint8_t* p,uint16_t v) { p[0]=uint8_t(v);p[1]=uint8_t(v>>8); }
  static bool valid(const MetadataState& value) {
    if(value.count>Capacity)return false;
    for(uint8_t i=0;i<value.count;++i)if(!value.entries[i].sequence||!value.entries[i].bytes||value.entries[i].slot>=PhysicalSlots)return false;
    return true;
  }
  static void encode(const MetadataState& value,uint8_t* out) {
    memset(out,0,EncodedMetadataBytes);put32(out,Magic);put16(out+4,Version);put32(out+8,value.generation);put32(out+12,value.nextSequence);out[16]=value.count;
    size_t p=20;for(uint8_t i=0;i<Capacity;++i){put32(out+p,value.entries[i].sequence);p+=4;put32(out+p,value.entries[i].bytes);p+=4;out[p++]=value.entries[i].slot;}put32(out+p,checksum(out,p));
  }
  static bool decode(const uint8_t* bytes,MetadataState& value) {
    if(!bytes||get32(bytes)!=Magic||get16(bytes+4)!=Version||get32(bytes+EncodedMetadataBytes-4)!=checksum(bytes,EncodedMetadataBytes-4))return false;
    value=MetadataState{};value.generation=get32(bytes+8);value.nextSequence=get32(bytes+12);value.count=bytes[16];size_t p=20;
    for(uint8_t i=0;i<Capacity;++i){value.entries[i].sequence=get32(bytes+p);p+=4;value.entries[i].bytes=get32(bytes+p);p+=4;value.entries[i].slot=bytes[p++];}
    return value.generation!=0&&valid(value);
  }
  static bool decodeLegacy(const uint8_t* bytes,MetadataState& value) {
    if(!bytes||get32(bytes)!=0x50504831u||get32(bytes+44)!=checksum(bytes,44)||bytes[8]>LegacyCapacity)return false;
    value=MetadataState{};value.generation=1;value.nextSequence=get32(bytes+4);value.count=bytes[8];size_t p=12;
    for(uint8_t i=0;i<value.count;++i){value.entries[i].sequence=get32(bytes+p);p+=8;value.entries[i].bytes=get16(bytes+p-4);value.entries[i].slot=bytes[p-2];}
    return valid(value);
  }
  bool ensure() {
    if (!store_.available()) return false;
    if (scanned_) return metadataReadable_;
    if (!reconstructionWorkspace_) {
      reconstructionWorkspace_ = new (std::nothrow) ReconstructionWorkspace();
      if (!reconstructionWorkspace_) {
        metadataHealth_ = StoreHealth::Unavailable;
        return false;
      }
    }
    ReconstructionWorkspace& workspace = *reconstructionWorkspace_;
    using Read = Store::ReadResult;
    const auto readA = store_.readResult(MetaSlotA, workspace.a, sizeof(workspace.a));
    const auto readB = store_.readResult(MetaSlotB, workspace.b, sizeof(workspace.b));
    if (readA == Read::Busy || readB == Read::Busy) return false;
    bool validA = readA == Read::Readable && decode(workspace.a, workspace.va);
    const bool validB = readB == Read::Readable && decode(workspace.b, workspace.vb);
    auto legacy = Read::Missing;
    if (!validA && readA != Read::Failed && !validB) {
      legacy = store_.readResult(MetaSlotA, workspace.legacy, sizeof(workspace.legacy));
      if (legacy == Read::Busy) return false;
      validA = legacy == Read::Readable && decodeLegacy(workspace.legacy, workspace.va);
    }

    const bool unobservable = readA == Read::Failed || readB == Read::Failed || legacy == Read::Failed;
    const bool empty = readA == Read::Missing && readB == Read::Missing && legacy == Read::Missing;
    if (validB && (!validA || workspace.vb.generation > workspace.va.generation)) {
      meta_ = workspace.vb;
      activeMetaSlot_ = MetaSlotB;
    } else if (validA) {
      meta_ = workspace.va;
      activeMetaSlot_ = MetaSlotA;
    }
    // An unreadable slot could hold a newer authoritative index. Serve any
    // verified older copy read-only and preserve both slots and their payloads.
    metadataReadable_ = validA || validB || empty;
    metadataWritable_ = metadataReadable_ && !unobservable;
    metadataHealth_ = unobservable ? StoreHealth::Unavailable
        : metadataReadable_ ? StoreHealth::Unknown : StoreHealth::Corrupt;
    scanned_ = true;
    return metadataReadable_;
  }
  CommitWorkspace* ensureCommitWorkspace() {
    if (!commitWorkspace_) commitWorkspace_ = new (std::nothrow) CommitWorkspace();
    return commitWorkspace_;
  }
  uint8_t freeSlot()const {for(uint8_t slot=0;slot<PhysicalSlots;++slot){bool used=false;for(uint8_t i=0;i<meta_.count;++i)if(meta_.entries[i].slot==slot){used=true;break;}if(!used)return slot;}return InvalidSlot;}
  bool publishMetadata(const MetadataState& candidate) {
    if (!valid(candidate)) { historyCommitTrace("metadata_publish", "candidate", candidate.generation, candidate.count); return false; }
    CommitWorkspace* workspace = ensureCommitWorkspace();
    if (!workspace) { historyCommitTrace("metadata_publish", "workspace"); return false; }
    encode(candidate,workspace->bytes);
    const unsigned target=activeMetaSlot_==MetaSlotA?MetaSlotB:MetaSlotA;
    if (!store_.canWrite(EncodedMetadataBytes)) { historyCommitTrace("metadata_publish", "capacity", EncodedMetadataBytes); return false; }
    if (!store_.writeMetadata(target,workspace->bytes,sizeof(workspace->bytes))) { historyCommitTrace("metadata_publish", "write", target); return false; }
    const bool readBack = store_.read(target,workspace->verify,sizeof(workspace->verify));
    const bool decoded = readBack && decode(workspace->verify,workspace->checked);
    const bool generation = decoded && workspace->checked.generation == candidate.generation;
    if(!generation){ historyCommitTrace("metadata_publish", "verify", readBack ? 1u : 0u, decoded ? workspace->checked.generation : 0u); return false; }
    meta_=candidate;activeMetaSlot_=target;return true;
  }
};

}

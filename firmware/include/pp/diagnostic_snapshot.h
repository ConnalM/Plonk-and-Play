#pragma once

#include <atomic>
#include <cstring>

#include "diagnostic_export.h"

namespace pp::diagnostic {

// One bounded buffer. Only the controller loop builds it, and only while
// settled. A network reader pins the immutable buffer without an SD lease.
class DiagnosticSnapshot final {
public:
  static constexpr size_t Capacity = 256;
  struct Entry {
    RecordEnvelope envelope{};
    size_t bytes = 0;
    uint8_t payload[DiagnosticExport::MaxPayloadBytes]{};
  };

  void bind(Entry* buffer) { entries_ = buffer; }
  bool available() const { return entries_ != nullptr; }
  void requestRefresh() { refresh_.store(true); }

  bool acquire() {
    auto expected = State::Ready;
    return state_.compare_exchange_strong(expected, State::Reading);
  }
  void release() { state_.store(State::Ready); }

  // The caller invokes this at a paced, settled boundary. No pass reads more
  // than one frame. A lifecycle or revision change closes the prepared
  // prefix and makes incomplete evidence explicit rather than retrying.
  void tick(const DiagnosticRecorder& recorder, bool settled) {
    if (!available()) return;
    auto state = state_.load();
    if (state != State::Building) {
      if (!settled || !refresh_.load() || state == State::Reading ||
          !state_.compare_exchange_strong(state, State::Building))
        return;
      refresh_.store(false);
      count_ = cursor_ = 0;
      revision_ = recorder.revision();
      const size_t retained = recorder.count();
      target_ = retained < Capacity ? retained : Capacity;
      incomplete_ = retained > Capacity;
      normal_ = {};
      development_ = {};
      storage_ = {};
      (void)recorder.status(normal_);
      (void)recorder.developmentStatus(development_);
      (void)recorder.storageStatus(storage_);
    }

    if (count_ < target_) {
      if (!settled || recorder.revision() != revision_) {
        incomplete_ = true;
      } else {
        auto& entry = entries_[count_];
        if (recorder.readSequential(count_, cursor_, entry.envelope, entry.payload,
                                    sizeof(entry.payload), entry.bytes) &&
            entry.bytes <= sizeof(entry.payload) && recorder.revision() == revision_) {
          if (++count_ < target_) return;
        } else {
          incomplete_ = true;
        }
      }
    }
    state_.store(State::Ready);
  }

  size_t count() const { return count_; }
  uint64_t revision() const { return revision_; }
  bool incomplete() const { return incomplete_; }
  bool status(SessionStatus& status) const {
    status = normal_;
    status.evidenceIncomplete |= incomplete_;
    return status.controllerEpoch.valid();
  }
  const SessionStatus& development() const { return development_; }
  const StorageStatus& storage() const { return storage_; }

  bool read(size_t index, RecordEnvelope& envelope, uint8_t* payload,
            size_t capacity, size_t& length) const {
    length = 0;
    if (index >= count_) return false;
    const auto& entry = entries_[index];
    if (entry.bytes > capacity || (entry.bytes && !payload)) return false;
    if (entry.bytes) memcpy(payload, entry.payload, entry.bytes);
    envelope = entry.envelope;
    length = entry.bytes;
    return true;
  }

private:
  enum class State : uint8_t { Empty, Building, Ready, Reading };
  std::atomic<State> state_{State::Empty};
  std::atomic<bool> refresh_{true};
  Entry* entries_ = nullptr;
  size_t count_ = 0;
  size_t target_ = 0;
  size_t cursor_ = 0;
  uint64_t revision_ = 0;
  bool incomplete_ = false;
  SessionStatus normal_{};
  SessionStatus development_{};
  StorageStatus storage_{};
};

} // namespace pp::diagnostic

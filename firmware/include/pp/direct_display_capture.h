#pragma once
#include "taster_link_wire.h"
#include <array>
#include <atomic>
#include <cstdint>

namespace pp::taster_link::direct {

// One producer (the AUX owner) and one consumer (the serial drain).
// A front record remains immutable until the drain has released it.
template<class Record,unsigned Capacity>
class CaptureQueue {
public:
  Record* reserve() {
    const auto next=head_.load(std::memory_order_relaxed);
    if (next-tail_.load(std::memory_order_acquire)>=Capacity) {
      ++dropped_;
      return nullptr;
    }
    return &records_[next%Capacity];
  }
  void publish() { head_.fetch_add(1,std::memory_order_release); }
  const Record* front() const {
    const auto next=tail_.load(std::memory_order_relaxed);
    return next==head_.load(std::memory_order_acquire)?nullptr:&records_[next%Capacity];
  }
  void release() { tail_.fetch_add(1,std::memory_order_release); }
  unsigned dropped() const { return dropped_.load(std::memory_order_relaxed); }
private:
  std::array<Record,Capacity> records_{};
  std::atomic<unsigned> head_{0},tail_{0},dropped_{0};
};

struct CaptureAdmission {
  uint64_t startUs=0, readyUs=0, endUs=0;
  uint32_t stationIp=0;
  uint16_t stationPort=0;
};

struct ClientExchangeTrace {
  uint64_t seq=0, startUs=0, writtenUs=0, firstReadUs=0, lastReadUs=0, readCompleteUs=0;
  uint64_t lastWriteWaitUs=0, lastReadWaitUs=0, maxPollGapUs=0;
  uint16_t requestBytes=0, responseBytes=0, expectedResponseBytes=0;
};
struct ClientTimeoutTrace {
  Session session{};
  uint64_t atUs=0, lastPollGapUs=0, lastRenderAtUs=0, lastRenderUs=0;
  int peekBytes=0, peekError=0;
  int8_t apRssi=0, powerSave=-1;
  bool peeked=false;
  ClientExchangeTrace current{}, previous{};
  CaptureAdmission lastFailedAdmission{};
};

struct CoreExchangeTrace {
  uint64_t seq=0, firstRequestUs=0, requestCompleteUs=0, responseStagedUs=0;
  uint64_t firstSendCallUs=0, firstSendProgressUs=0, lastSendProgressUs=0, sendCompleteUs=0;
  uint64_t lastRequestWaitUs=0, lastSendWaitUs=0, maxPollGapUs=0;
  uint16_t requestBytes=0, responseBytes=0, expectedResponseBytes=0;
};
enum class CoreFailure { NetworkChange=1, Deadline, Closed, SocketError, Rejected, Busy, SetupError, AcceptError };
struct CoreFailureTrace {
  Session session{};
  uint64_t atUs=0, admittedUs=0;
  CoreFailure reason=CoreFailure::Closed;
  bool sending=false;
  int socketError=0;
  int8_t powerSave=-1;
  CoreExchangeTrace current{}, previous{}, older{};
  CaptureAdmission preSession{};
};

constexpr unsigned TasterCaptureLimit=6;
constexpr unsigned CoreEstablishedCaptureLimit=18;
constexpr unsigned CoreIdleCloseCaptureLimit=12;
constexpr unsigned CoreAdmissionCaptureLimit=6;
static_assert(sizeof(ClientTimeoutTrace)<=256 && sizeof(CoreFailureTrace)<=384,
              "Keep AUX diagnostic records small enough for fixed storage");

} // namespace pp::taster_link::direct

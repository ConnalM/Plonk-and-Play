#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <mutex>

namespace pp {

// HTTP queues requests and reads snapshots. Only the network loop takes
// requests and publishes driver results. Never hold the lock across a call
// into the Wi-Fi driver.
class WifiScanState {
public:
  enum class State : uint8_t { Idle, Queued, Running, Complete, Unavailable };
  static constexpr int16_t DriverRunning = -1;
  static constexpr int16_t DriverFailed = -2;
  // Keeps even worst-case JSON escaping within the bounded HTTP buffer.
  static constexpr std::size_t MaxRows = 12;

  struct Row {
    char ssid[33]{};
    int32_t rssi = 0;
    bool secure = false;
  };
  using Rows = std::array<Row, MaxRows>;

  struct Snapshot {
    State state = State::Idle;
    int16_t count = DriverFailed;
    int16_t lastResult = DriverFailed;
    uint32_t requests = 0;
    uint32_t accepted = 0;
    uint32_t completed = 0;
    uint32_t unavailable = 0;
    Rows rows{};
  };

  bool request() {
    std::unique_lock<std::mutex> lock(mutex_, std::try_to_lock);
    if (!lock.owns_lock()) return false;
    ++snapshot_.requests;
    // A repeat click joins the existing in-flight request.
    if (busyLocked()) return true;
    ++snapshot_.accepted;
    snapshot_.state = State::Queued;
    snapshot_.count = snapshot_.lastResult = DriverFailed;
    snapshot_.rows = {};
    startPending_ = true;
    return true;
  }

  bool takeRequest() {
    std::lock_guard<std::mutex> lock(mutex_);
    const bool pending = startPending_;
    startPending_ = false;
    return pending;
  }

  void started(int16_t result) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (snapshot_.state == State::Queued && !startPending_ && result == DriverRunning) {
      snapshot_.state = State::Running;
      snapshot_.lastResult = result;
    }
  }

  bool isRunning() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return snapshot_.state == State::Running;
  }

  bool busy() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return busyLocked();
  }

  void finished(int16_t result, const Rows& rows) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!busyLocked() || startPending_ || result == DriverRunning) return;
    snapshot_.lastResult = result;
    if (result >= 0) {
      snapshot_.state = State::Complete;
      snapshot_.count = result > static_cast<int16_t>(MaxRows) ? static_cast<int16_t>(MaxRows) : result;
      snapshot_.rows = rows;
      ++snapshot_.completed;
    } else {
      snapshot_.state = State::Unavailable;
      ++snapshot_.unavailable;
    }
  }

  void read(Snapshot& out) const {
    std::lock_guard<std::mutex> lock(mutex_);
    out = snapshot_;
  }

private:
  bool busyLocked() const {
    return snapshot_.state == State::Queued || snapshot_.state == State::Running;
  }

  mutable std::mutex mutex_;
  Snapshot snapshot_;
  bool startPending_ = false;
};

} // namespace pp

#include "pp/wifi_scan_state.h"
#include <cassert>
#include <cstring>
#include <thread>

int main() {
  using Scan = pp::WifiScanState;
  Scan scan;
  Scan::Snapshot status;
  Scan::Rows rows{};
  std::strcpy(rows[0].ssid, "Test \"guest\"");
  std::thread http([&] { assert(scan.request()); });
  http.join();
  assert(scan.takeRequest());
  assert(!scan.takeRequest() && !scan.isRunning());
  scan.read(status);
  assert(status.state == Scan::State::Queued && status.count < 0);
  assert(scan.request()); // HTTP repeat during the loop's driver start
  assert(!scan.takeRequest());
  scan.started(Scan::DriverRunning);
  scan.finished(Scan::DriverRunning, rows);
  scan.read(status);
  assert(scan.isRunning() && status.lastResult == -1 && status.completed == 0);
  scan.finished(6, rows);
  scan.read(status);
  assert(status.state == Scan::State::Complete && status.count == 6);
  assert(std::strcmp(status.rows[0].ssid, rows[0].ssid) == 0);

  assert(scan.request());
  scan.read(status);
  assert(status.state == Scan::State::Queued && status.count < 0 && !status.rows[0].ssid[0]);
  assert(scan.takeRequest());
  scan.started(Scan::DriverRunning);
  scan.finished(Scan::DriverFailed, {});
  scan.read(status);
  assert(status.state == Scan::State::Unavailable && status.count < 0 && !status.rows[0].ssid[0]);
  assert(status.accepted == 2 && status.completed == 1 && status.unavailable == 1 && status.lastResult == -2);

  assert(scan.request() && scan.takeRequest());
  scan.started(Scan::DriverRunning);
  scan.finished(30, rows);
  scan.read(status);
  assert(status.state == Scan::State::Complete && status.lastResult == 30);
  assert(status.count == static_cast<int>(Scan::MaxRows) && status.completed == 2);
}

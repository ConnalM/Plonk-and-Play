$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$browser = Get-Content -Raw (Join-Path $root 'firmware/include/pp/browser_interface.h')
$core = Get-Content -Raw (Join-Path $root 'firmware/core/core_runtime_esp32.cpp')
$wifi = Get-Content -Raw (Join-Path $root 'firmware/include/pp/external_wifi.h')
$cmake = Get-Content -Raw (Join-Path $root 'firmware/core/CMakeLists.txt')
$embedded = Get-Content -Raw (Join-Path $root 'firmware/include/pp/normal_browser_page.inc')

function Require-Marker([string]$text, [string]$marker, [string]$description) {
  if (-not $text.Contains($marker)) { throw "Missing ${description}: $marker" }
}
function Section([string]$text, [string]$start, [string]$end) {
  $first = $text.IndexOf($start)
  $last = $text.IndexOf($end, $first)
  if ($first -lt 0 -or $last -lt $first) { throw "Missing source section $start" }
  return $text.Substring($first, $last - $first)
}

# The Core makes the sole explicit opt-in. Other roles retain their existing
# build-profile policy, while an AP-only caller cannot mutate STA settings.
Require-Marker $browser 'enum class NetworkMode' 'explicit network mode boundary'
Require-Marker $browser 'NetworkMode::ProfileDefault' 'profile-safe default'
Require-Marker $browser 'NetworkMode::AccessPointAndStation' 'AP+STA opt-in'
Require-Marker $browser 'stationNetworkEnabled_ && network_.connect(ssid, password)' 'station-operation guard'
Require-Marker $browser 'bool authorizesNetworkConfiguration(uint64_t token) const' 'connected-controller guard'
Require-Marker $browser 'return stationNetworkEnabled_ && authorizesStart(token);' 'authoritative network guard'
Require-Marker $core 'browser_.begin(pp::BrowserInterface::NetworkMode::AccessPointAndStation);' 'Core-only AP+STA selection'
Require-Marker $cmake 'PP_CORE_IDF_MDNS=1' 'Core IDF responder selection'

# The Core serves the existing V21 Browser on both normal product paths.  The
# former diagnostic page remains explicit, and empty optional diagnostic
# fragments cannot terminate its chunked response before its real terminator.
foreach ($marker in @('#include "normal_browser_page.h"',
                       'static esp_err_t normalPage(httpd_req_t* request)',
                       '{"/", HTTP_GET, normalPage, nullptr}',
                       '{"/normal", HTTP_GET, normalPage, nullptr}',
                       '{"/diagnostic", HTTP_GET, page, nullptr}',
                       'length == 0 ? ESP_OK : httpd_resp_send_chunk',
                       'NormalBrowserChunkSize = 4096')) {
  Require-Marker $browser $marker 'Core normal Browser route/chunk boundary'
}
foreach ($marker in @("new EventSource('/events')",
                       "fetch('/request/take-control'",
                       'const control=!!C?.isMaster&&!!C?.ownerConnected',
                       'title.textContent=x.ssid')) {
  Require-Marker $embedded $marker 'generated normal Browser identity marker'
}

# The manager keeps the AP alive while attempting saved or submitted STA
# credentials and reports actual DHCP state rather than inventing an address.
foreach ($marker in @('WiFi.mode(WIFI_AP_STA)', 'WiFi.softAP(FactoryApSsid)',
                       'hasStoredStationConfiguration()', 'WiFi.begin()',
                       'WiFi.localIP().toString()', 'if (accessPointOnly_) return;')) {
  Require-Marker $wifi $marker 'AP fallback/DHCP contract'
}

# Every mutating radio route is fail-closed on actual connected authority.
foreach ($pair in @(
  @('static esp_err_t networkScanRoute', 'static esp_err_t networkConnectRoute', 'authorizesNetworkConfiguration(client(request))'),
  @('static esp_err_t networkConnectRoute', 'static esp_err_t networkReconnectRoute', 'authorizesNetworkConfiguration(owner)'),
  @('static esp_err_t networkReconnectRoute', 'static esp_err_t networkDisconnectRoute', 'authorizesNetworkConfiguration(client(request))'),
  @('static esp_err_t networkDisconnectRoute', 'static esp_err_t networkForgetRoute', 'authorizesNetworkConfiguration(client(request))')
)) {
  $route = Section $browser $pair[0] $pair[1]
  Require-Marker $route $pair[2] 'fail-closed network route guard'
}
$forget = $browser.Substring($browser.IndexOf('static esp_err_t networkForgetRoute'))
Require-Marker $forget 'authorizesNetworkConfiguration(client(request))' 'forget route guard'

# The Core diagnostic page exposes a small local form; credentials are POST
# JSON only and the UI reports the real AP/STA state and DHCP address.
foreach ($marker in @("box.id='coreNetwork'", '/network/status', 'type="password"',
                       "mutate('/network/connect'", 'JSON.stringify(body)',
                       'house Wi-Fi:', 'network.mdns?.started', "password.value=''")) {
  Require-Marker $browser $marker 'Core local configuration form'
}
$networkControls = Section $browser 'static const char networkControls[]' 'static const char stage13Presentation[]'
if ($networkControls -match 'console\.log|diagnosticTrace|ssid=%s|password=%s') {
  throw 'Core network form logs or exposes credentials.'
}

Write-Host 'Core house Wi-Fi contract: PASS'

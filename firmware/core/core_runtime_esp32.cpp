#include "pp/s4_production_role_guard.h"

#if !defined(PP_S4_PRODUCTION_CORE) && !defined(PP_CORE_ENGINEERING_SIMULATION)
#error "core_runtime_esp32.cpp must only be compiled as the Core role"
#endif

#if defined(PP_S5_DIRECT)
#include "pp/direct_display_esp.h"
#include <esp_random.h>
#endif
#include <Arduino.h>
#include <Preferences.h>
#include "esp_log.h"
#include "esp_app_desc.h"
#include "pp/app_elf_provenance.h"

#if defined(PP_CORE_ENGINEERING_SIMULATION)
#include "driver/usb_serial_jtag.h"
#endif

#include "pp/browser_interface.h"
#if defined(PP_CORE_ENGINEERING_OTA)
#if !defined(PP_CORE_ENGINEERING_SIMULATION) || defined(PP_S4_PRODUCTION_CORE) || \
    !defined(CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE) || defined(PP_UPDATE_TEST_KEY)
#error "Core engineering OTA requires an isolated rollback-enabled engineering profile"
#endif
#include "pp/esp32_firmware_update_adapter.h"
#endif
#include "pp/core_runtime_contract.h"
#include "pp/core_runtime_wiring.h"
#include "pp/noticeboard.h"
#include "pp/persistent_storage.h"
#include "pp/controller_cycle.h"
#include "pp/controller_diagnostics.h"
#include "pp/diagnostic_sd.h"
#include "pp/settled_sd_recovery.h"
#include "pp/customer_maintenance_esp32.h"
#include "pp/physical_sd_owner.h"
#include "pp/sd_store_arduino.h"
#include "pp/mug_catalog.h"
#include "pp/auxiliary_display_config_store.h"
#include "pp/race_control.h"
#include "pp/race_engine.h"
#include "pp/system_time.h"
#include "pp/track_configuration.h"

#ifndef PP_CORE_BUILD_SOURCE_COMMIT
#define PP_CORE_BUILD_SOURCE_COMMIT "unknown"
#endif

#if defined(PP_S5_DIRECT)
#include "pp/taster_link_display_projection.h"
namespace direct = pp::taster_link::direct;
#endif
namespace {

class CoreNvsStore final : public pp::Store {
 public:
  void begin() { ready_ = preferences_.begin("pp-core", false); }
  bool available() const override { return ready_; }
  bool read(unsigned slot, uint8_t* data, size_t size) override {
    if (!ready_ || !data) return false;
    char key[16]{};
    keyFor(slot, key, sizeof(key));
    if (!preferences_.isKey(key)) return false;
    const size_t stored = preferences_.getBytesLength(key);
    if (stored != size) {
      memset(data, 0, size);
      return true;
    }
    return preferences_.getBytes(key, data, size) == size;
  }
  bool write(unsigned slot, const uint8_t* data, size_t size) override {
    if (!ready_ || !data) return false;
    char key[16]{};
    keyFor(slot, key, sizeof(key));
    return preferences_.putBytes(key, data, size) == size;
  }
  bool clear() override { return ready_ && preferences_.clear(); }

 private:
  static void keyFor(unsigned slot, char* key, size_t size) {
    snprintf(key, size, "core-%u", slot);
  }

  Preferences preferences_;
  bool ready_ = false;
};

class CoreAuthorityStore final : public pp::AuthorityStore {
 public:
  void begin() { ready_ = preferences_.begin("pp-core-auth", false); }
  bool loadMaster(uint64_t& fingerprint) override {
    if (!ready_ || !preferences_.isKey("master")) return false;
    fingerprint = preferences_.getULong64("master", 0);
    return fingerprint != 0;
  }
  bool saveMaster(uint64_t fingerprint) override {
    return ready_ && fingerprint != 0 &&
           preferences_.putULong64("master", fingerprint) == sizeof(fingerprint);
  }

 private:
  Preferences preferences_;
  bool ready_ = false;
};

class CoreRuntime {
 public:
  CoreRuntime()
      : lifecycle_(bus_.attach(pp::Role::Lifecycle)),
        memoryEndpoint_(bus_.attach(pp::Role::Memory)),
        inputEndpoint_(bus_.attach(pp::Role::Input)),
        raceControlEndpoint_(bus_.attach(pp::Role::RaceControl)),
        raceEngineEndpoint_(bus_.attach(pp::Role::RaceEngine)),
        presentationEndpoint_(bus_.attach(pp::Role::Presentation)),
        memory_(storage_),
        trackConfiguration_(storage_),
        input_(bus_, inputEndpoint_, detectors_),
        controller_(bus_, raceControlEndpoint_, raceEngineEndpoint_, history_, records_,
                    detectors_, trackConfiguration_, &memory_, &mugCatalog_, &activeDetail_),
        browser_(bus_, presentationEndpoint_, noticeboard_, &authority_, &history_,
                 &records_, &raceEngine_, &physicalSdOwner_,
#if defined(PP_CORE_ENGINEERING_OTA)
                 &firmwareUpdateService_,
#else
                 nullptr,
#endif
                 &maintenance_,
                 &detectors_, &mugCatalog_, &raceControl_, &presentationPreferences_, &auxiliaryConfigs_),
        memoryModule_(bus_, memoryEndpoint_, memory_) {}

  void begin() {
    Serial.begin(115200);
    storage_.begin();
#if defined(PP_CORE_ENGINEERING_OTA)
    if (firmwareUpdateAdapter_.initialize() && firmwareUpdateAdapter_.pendingBoot()) {
      otaBootPending_ = true;
      otaHealthDeadline_ = pp::systemTime() + 30'000'000;
    }
#endif
    (void)presentationPreferences_.load();
    physicalSdOwner_.setLifecycle(raceControl_.state());
    const bool physicalSdReady = physicalSdOwner_.begin();
    const bool sdStoreReady = sdPersistence_.begin(
        "/pp-p1", pp::Esp32SpiSdStore::StartupCleanup::PreserveSlotTemps);
    const auto auxiliaryConfigLoad=auxiliaryConfigs_.load();
    uint8_t auxiliarySavedCount=0;
    char auxiliaryAppliedName[24]{};
    auxiliaryConfigs_.summary(auxiliarySavedCount,auxiliaryAppliedName,sizeof auxiliaryAppliedName);
    ESP_LOGI("CORE", "Auxiliary configs=%s saved=%u applied=%s",
             auxiliaryConfigLoad==pp::taster_link::presentation::AuxiliaryDisplayConfigStore::LoadResult::Loaded ? "LOADED" :
             auxiliaryConfigLoad==pp::taster_link::presentation::AuxiliaryDisplayConfigStore::LoadResult::FactoryNoCard ? "FACTORY_NO_SD" :
             auxiliaryConfigLoad==pp::taster_link::presentation::AuxiliaryDisplayConfigStore::LoadResult::FactoryMissing ? "FACTORY_DEFAULT" : "FACTORY_RECOVERY",
             static_cast<unsigned>(auxiliarySavedCount), auxiliaryAppliedName);
    const auto mugCatalogLoad = mugCatalog_.load();
    const char* mugCatalogState =
        mugCatalogLoad == pp::MugCatalog::LoadResult::Remembered ? "REMEMBERED" :
        mugCatalogLoad == pp::MugCatalog::LoadResult::Empty ? "EMPTY" :
        mugCatalogLoad == pp::MugCatalog::LoadResult::Corrupt ? "CORRUPT" :
        mugCatalogLoad == pp::MugCatalog::LoadResult::MemoryUnavailable ? "NO_MEMORY" :
        "UNAVAILABLE";
    ESP_LOGI("CORE", "SD owner=%s store=%s MUG catalog=%s count=%u active=%u",
             physicalSdReady ? "READY" : "UNAVAILABLE",
             sdStoreReady ? "READY" : "UNAVAILABLE", mugCatalogState,
             static_cast<unsigned>(mugCatalog_.count()),
             static_cast<unsigned>(mugCatalog_.activeCount()));
    const bool historyReady = rawHistory_.reconstruct();
    const bool recordsReady = records_.reconstruct();
#if defined(PP_CORE_ENGINEERING_OTA)
    otaStoresReady_ = historyReady && recordsReady;
#endif
    ESP_LOGI("CORE", "History=%s Track Records=%s",
             historyReady ? "READABLE" : "UNAVAILABLE",
             recordsReady ? "READABLE" : "UNAVAILABLE");
    authority_.begin();
    (void)trackConfiguration_.load(track_);
    browser_.restorePersistedAuthority();
    raceControl_.setControllerStartAuthority(presentationEndpoint_, browser_);
    if (!subscribe()) {
      Serial.println("[CORE] runtime wiring rejected; Browser remains offline");
      return;
    }
    const bool diagnosticsReady = controllerDiagnostics_.begin(browser_.controllerEpoch());
    ESP_LOGI("CORE", "Diagnostics recorder=%s", diagnosticsReady ? "READY" : "DEGRADED");
    browser_.setDiagnosticTrace(&controllerDiagnostics_.trace());
    browser_.setDiagnosticBuildIdentity("Independent ESP32-S3 Core");
    const auto* description = esp_app_get_description();
    const bool hasElfHash = description &&
        pp::encodeAppElfSha256(description->app_elf_sha256, elfSha256_);
    browser_.setDiagnosticBuildProvenance(PP_CORE_BUILD_SOURCE_COMMIT, "core-esp32s3",
                                         hasElfHash ? elfSha256_ : nullptr);
    configureProposal(pp::Configuration{});
    // Detector capability remains unavailable on this bench.
    raceControl_.setRequiredCapabilityAvailable(false);
    pp::Message load{};
    load.type = pp::Type::LoadConfiguration;
    load.correlation = 1;
    if (bus_.publish(lifecycle_, load) != pp::Delivery::Delivered) {
      Serial.println("[CORE] configuration load route unavailable; Browser remains offline");
      return;
    }
    // The independent Core bench deliberately keeps its direct P&P access
    // point while also restoring or accepting locally authorised house Wi-Fi
    // credentials. The Browser defaults remain fail-closed for other roles.
#if defined(PP_CORE_ENGINEERING_SIMULATION)
    fixtureRuntime_ = this;
    // The bench uses UART0 as the primary console. COM12 is the native
    // USB Serial/JTAG peripheral, whose secondary console only mirrors output.
    if (!usb_serial_jtag_is_driver_installed()) {
      usb_serial_jtag_driver_config_t config = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
      const auto status = usb_serial_jtag_driver_install(&config);
      if (status != ESP_OK) {
        ESP_LOGW("CORE", "Engineering USB input unavailable: %s", esp_err_to_name(status));
      }
    }
    engineeringInputReady_ = usb_serial_jtag_is_driver_installed();
    browser_.setFixtureCallbacks(
        [](uint8_t lane) { return fixtureRuntime_->passage(lane); }, nullptr,
        [] { return fixtureRuntime_->raceControl_.armSimulatedSession(); });
#endif
#if defined(PP_S5_DIRECT)
    displayReady_ = direct::watch(true);
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
    display_.setDiagnosticClock(pp::systemTime);
#endif
#endif
    browser_.begin(pp::BrowserInterface::NetworkMode::AccessPointAndStation);
    initialized_ = true;
  }

#if defined(PP_S5_DIRECT)
  direct::Server display_;
  bool displayReady_ = false;
  uint64_t displayBoot_ = 0;
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
  uint64_t displayDiagAt_ = 0;
  static void reportDisplayExchange(const direct::CoreFailureTrace& failure,
                                    const direct::CoreExchangeTrace& exchange,const char* slot) {
    if (!exchange.seq) return;
    Serial.printf("[AUXFIRST] t_us=%llu side=core epoch=%llu link=%llu slot=%s seq=%llu "
                  "reason=%u sending=%u errno=%d request_complete_us=%llu staged_us=%llu "
                  "first_send_us=%llu last_send_us=%llu completed_us=%llu max_poll_gap_us=%llu "
                  "request_bytes=%u response_bytes=%u expected_bytes=%u\n",
      (unsigned long long)failure.atUs,(unsigned long long)failure.session.epoch,
      (unsigned long long)failure.session.link,slot,(unsigned long long)exchange.seq,
      static_cast<unsigned>(failure.reason),failure.sending?1u:0u,failure.socketError,
      (unsigned long long)exchange.requestCompleteUs,(unsigned long long)exchange.responseStagedUs,
      (unsigned long long)exchange.firstSendProgressUs,(unsigned long long)exchange.lastSendProgressUs,
      (unsigned long long)exchange.sendCompleteUs,(unsigned long long)exchange.maxPollGapUs,
      static_cast<unsigned>(exchange.requestBytes),static_cast<unsigned>(exchange.responseBytes),
      static_cast<unsigned>(exchange.expectedResponseBytes));
  }
#endif
  void serviceDisplay() {
    if (!displayReady_ || !direct::sr::Budget{CONFIG_LWIP_MAX_SOCKETS,10}.permits()) return;
    auto net = direct::network(true);
    if (!displayBoot_ && net.ready) esp_fill_random(&displayBoot_,sizeof displayBoot_);
    display_.poll(net,pp::systemTime(),displayBoot_,[this](auto session, uint64_t now, auto& out) {
      pp::TasterSnapshot sample{};
      sample.state = noticeboard_.currentAt(now);
      sample.readiness = raceControl_.readiness();
      if (const auto* setup = raceControl_.proposedRaceSetup()) sample.proposal = *setup;
      sample.proposalRevision = raceControl_.proposalRevision();
      auto context = raceControl_.remoteTasterContext();
      context.session = session;
      context.tasterAllowed = false;
      const auto prefs = presentationPreferences_.committed();
      const auto auxiliaryMode=static_cast<pp::taster_link::wire::DisplayMode>(
          sample.state.lifecycle==pp::SessionLifecycle::Ready ? sample.proposal.mode : sample.state.sessionMode);
      const auto auxiliaryConfig=auxiliaryConfigs_.effectiveForMode(auxiliaryMode);
      std::array<std::array<char,pp::taster_link::wire::LabelSize>,2> racerNames{};
      for(uint8_t i=0;i<sample.state.entryCount;++i) {
        const auto& live=sample.state.entries[i];
        if(live.lane<1 || live.lane>2) continue;
        if(sample.state.lifecycle==pp::SessionLifecycle::Ready) {
          for(uint8_t j=0;j<sample.proposal.activeLanes;++j)
            if(sample.proposal.entries[j].mugId==live.mugId) {
              pp::taster_link::wire::copyDisplayLabel(racerNames[live.lane-1],sample.proposal.entries[j].mugName); break;
            }
        } else if(const auto* definition=raceControl_.definition()) {
          for(uint8_t j=0;j<definition->entryCount();++j)
            if(definition->entry(j).mugId==live.mugId) {
              pp::taster_link::wire::copyDisplayLabel(racerNames[live.lane-1],definition->entry(j).mugName); break;
            }
        }
      }
      pp::taster_link::wire::ProjectionReject rejection{};
      const bool ok=pp::taster_link::wire::projectDisplay(sample,prefs.loaded?&prefs.value:nullptr,
          prefs.loaded?prefs.revision:0,context,now,out,&rejection,
          &auxiliaryConfig,auxiliaryConfigs_.generation(),&racerNames);
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
      if (!ok) display_.noteProjectionReject(static_cast<uint8_t>(rejection));
#endif
      return ok;
    });
#if defined(PP_S5_DIRECT_DIAGNOSTICS)
    if (const auto* failure=display_.takeFailureTrace()) {
      reportDisplayExchange(*failure,failure->previous,"previous");
      reportDisplayExchange(*failure,failure->current,"current");
    }
    const auto now=pp::systemTime();
    if (now>=displayDiagAt_) {
      const auto d=display_.takeDiagnostics();
      if (d.incompleteRequest || d.responseTimeout || d.peerClosed || d.peerError ||
          d.protocolReject || d.sessionMismatch || d.sampleReject || d.tasterDenied ||
          d.responseStaged || d.responseCompleted)
        Serial.printf("[AUXDIAG] t_us=%llu req_incomplete=%lu response_timeout=%lu peer_closed=%lu peer_error=%lu "
          "protocol=%lu session=%lu sample=%lu taster_denied=%lu response_staged=%lu response_completed=%lu "
          "proj=%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu\n",
          (unsigned long long)now,(unsigned long)d.incompleteRequest,(unsigned long)d.responseTimeout,(unsigned long)d.peerClosed,
          (unsigned long)d.peerError,(unsigned long)d.protocolReject,(unsigned long)d.sessionMismatch,
          (unsigned long)d.sampleReject,(unsigned long)d.tasterDenied,
          (unsigned long)d.responseStaged,(unsigned long)d.responseCompleted,
          (unsigned long)d.projectionReject[0],(unsigned long)d.projectionReject[1],
          (unsigned long)d.projectionReject[2],(unsigned long)d.projectionReject[3],
          (unsigned long)d.projectionReject[4],(unsigned long)d.projectionReject[5],
          (unsigned long)d.projectionReject[6],(unsigned long)d.projectionReject[7]);
      displayDiagAt_=now+5000000;
    }
#endif
  }
#endif
  void tick() {
#if defined(PP_CORE_ENGINEERING_OTA)
    serviceOtaHealth();
#endif
    if (!initialized_) return;
    physicalSdOwner_.setLifecycle(raceControl_.state());
    memoryModule_.tick();
    receiveConfiguration();
#if defined(PP_CORE_ENGINEERING_SIMULATION)
    pp::advanceController(raceControl_, input_, raceEngine_, [this](bool sessionExited) {
      if (sessionExited) {
        pp::cancelSimulatedPassages(input_, releaseA_, releaseB_);
        browser_.invalidateFixtureCommands();
      }
      browser_.processFixtureCommands();
      pp::releaseSimulatedPassages(input_, pp::systemTime(), releaseA_, releaseB_);
      readEngineeringKeys();
      // No real detector is present. Publish readiness for the newly armed
      // proposal before the next START and before exposing it to the Browser.
      const auto* setup = raceControl_.proposedRaceSetup();
      raceControl_.setRequiredCapabilityAvailable(
          raceControl_.simulatedSessionArmed() && setup &&
          pp::requiredDetectorCapabilitiesHealthy(*setup, detectors_));
    });
#else
    raceControl_.setRequiredCapabilityAvailable(false);
    pp::advanceController(raceControl_, input_, raceEngine_);
#endif
    if (raceEngine_.historyEligible()) activeDetail_.drain();
    if (records_.hasPending()) {
      auto lease = sdPersistence_.storageLock();
      if (lease && !records_.flushPending()) {
        raceEngine_.reportRecordPersistenceFailure(pp::systemTime());
      }
    }
    sdRecovery_.tick(physicalSdOwner_, raceControl_.state(), pp::systemTime(), [&](bool recovered) {
      if (!recovered) return;
      // A newly mounted card has no prior writable cache for these stores.
      // Use the same slot-preserving reconstruction as startup.
      (void)controllerDiagnostics_.recoverStorage();
      if (!sdPersistence_.begin("/pp-p1", pp::Esp32SpiSdStore::StartupCleanup::PreserveSlotTemps)) return;
      (void)mugCatalog_.reload();
      (void)rawHistory_.reconstruct();
      (void)records_.reconstruct();
      (void)auxiliaryConfigs_.load();
    });
    diagnosticStorage_.serviceWriteRecovery([&] {
      (void)controllerDiagnostics_.recoverStorage(false);
    });
    browser_.tick();
    controllerDiagnostics_.tick(raceControl_.state());
    browser_.serviceDiagnosticSnapshot(raceControl_.state());
#if defined(PP_S5_DIRECT)
    serviceDisplay();
#endif
  }

 private:
#if defined(PP_CORE_ENGINEERING_OTA)
  void serviceOtaHealth() {
    if (!otaBootPending_) return;
    const bool healthy = initialized_ && storage_.available() && browser_.serverReady() &&
                         physicalSdOwner_.available() && sdPersistence_.available() &&
                         otaStoresReady_;
    if (!healthy && pp::systemTime() < otaHealthDeadline_) return;
    otaBootPending_ = false;
    const auto result = firmwareUpdateAdapter_.confirmHealth(healthy);
    ESP_LOGI("CORE", "OTA health result=%u", static_cast<unsigned>(result));
    if (result != pp::FirmwarePlatformResult::Ok && firmwareUpdateAdapter_.pendingBoot())
      (void)firmwareUpdateAdapter_.confirmHealth(false);
  }
#endif
#if defined(PP_CORE_ENGINEERING_SIMULATION)
  inline static CoreRuntime* fixtureRuntime_ = nullptr;
  pp::Time releaseA_ = 0;
  pp::Time releaseB_ = 0;
  bool engineeringInputReady_ = false;

  void readEngineeringKeys() {
    if (!engineeringInputReady_) return;
    char input[16];
    const int count = usb_serial_jtag_read_bytes(input, sizeof(input), 0);
    for (int i = 0; i < count; ++i) {
      const char key = input[i];
      if (key == 'a') {
        ESP_LOGI("CORE", "[CORE TEST] simulation %s",
                 raceControl_.armSimulatedSession() ? "armed" : "rejected");
      } else if (key == '1' || key == '2') {
        passage(static_cast<uint8_t>(key - '0'));
      }
    }
  }

  bool passage(uint8_t lane) {
    return pp::acceptSimulatedPassage(raceControl_, input_, lane, pp::systemTime(),
                                      lane == 1 ? releaseA_ : releaseB_);
  }
#endif
  bool subscribe() {
    const bool diagnosticsReady = controllerDiagnostics_.subscribe();
    return pp::core_runtime::subscribeRuntime(
        bus_, {lifecycle_, memoryEndpoint_, inputEndpoint_, raceControlEndpoint_,
               raceEngineEndpoint_, presentationEndpoint_}) && diagnosticsReady;
  }

  void receiveConfiguration() {
    pp::Message message;
    while (bus_.receive(lifecycle_, message)) {
      if (message.type != pp::Type::ConfigurationLoaded || message.correlation != 1) continue;
      configureProposal(pp::valid(message.configuration) ? message.configuration
                                                          : pp::Configuration{});
    }
  }

  static pp::InputIdentity laneIdentity(uint8_t lane) {
#if defined(PP_CORE_ENGINEERING_SIMULATION)
    return pp::InputModule::simulatedDetectorIdentity(lane - 1);
#else
    return pp::core_runtime::UnavailableDetectorProvider::laneIdentity(lane);
#endif
  }

  void configureProposal(const pp::Configuration& configuration) {
    pp::ProposedRaceSetup setup{};
    setup.activeLanes = 2;
    setup.mode = configuration.mode == static_cast<uint8_t>(pp::SessionMode::Endurance)
                     ? pp::SessionMode::Endurance
                     : pp::SessionMode::LapRace;
    setup.lapTarget = configuration.laps ? configuration.laps : 10;
    setup.durationMinutes = configuration.durationMinutes ? configuration.durationMinutes : 10;
    setup.finish = setup.mode == pp::SessionMode::Endurance
                     ? pp::LapFinishBehaviour::CompleteCurrentLap
                     : pp::LapFinishBehaviour::CompleteFullRaceDistance;
    setup.entries[0].startFinish = {laneIdentity(1),
                                    1, pp::InputRole::StartFinish};
    setup.entries[1].startFinish = {laneIdentity(2),
                                    2, pp::InputRole::StartFinish};
    setup.entries[0].mugId = configuration.lane1MugId ? configuration.lane1MugId : 1;
    setup.entries[1].mugId = configuration.lane2MugId ? configuration.lane2MugId : 2;
    setup.startFinish = setup.entries[0].startFinish;
    setup.secondStartFinish = setup.entries[1].startFinish;
    setup.selectedMugId = setup.entries[0].mugId;
    setup.secondMugId = setup.entries[1].mugId;
    raceControl_.setProposedRaceSetup(setup);
  }

  pp::Bus bus_;
  pp::Bus::Endpoint lifecycle_;
  pp::Bus::Endpoint memoryEndpoint_;
  pp::Bus::Endpoint inputEndpoint_;
  pp::Bus::Endpoint raceControlEndpoint_;
  pp::Bus::Endpoint raceEngineEndpoint_;
  pp::Bus::Endpoint presentationEndpoint_;
  CoreNvsStore storage_;
  CoreAuthorityStore authority_;
  pp::PhysicalSdOwner physicalSdOwner_{4000000U};
  pp::SettledSdRecovery sdRecovery_;
  pp::diagnostic::Esp32SpiSdDiagnosticStorage diagnosticStorage_{
      physicalSdOwner_, pp::diagnostic::Esp32SpiSdDiagnosticStorage::Layout::FatShort};
  pp::diagnostic::ControllerDiagnostics controllerDiagnostics_{
      bus_, bus_.attach(pp::Role::Diagnostics), diagnosticStorage_};
  pp::Esp32SpiSdStore sdPersistence_{physicalSdOwner_};
  pp::taster_link::presentation::AuxiliaryDisplayConfigStore auxiliaryConfigs_{sdPersistence_};
  pp::MugCatalog mugCatalog_{sdPersistence_};
  pp::Memory memory_;
  pp::TrackConfigurationMemory trackConfiguration_;
  pp::TasterPresentationPreferencesMemory presentationPreferencesMemory_{storage_};
  pp::TasterPresentationPreferencesController presentationPreferences_{presentationPreferencesMemory_};
  pp::TrackConfiguration track_{};
#if defined(PP_CORE_ENGINEERING_SIMULATION)
  pp::SimulatedDetectorProvider detectors_;
#else
  pp::core_runtime::UnavailableDetectorProvider detectors_;
#endif
  pp::SlotHistoryStore rawHistory_{sdPersistence_};
  pp::VersionedHistoryStore history_{rawHistory_};
  pp::VersionedTrackRecordStore records_{
      sdPersistence_, pp::VersionedTrackRecordStore::Publication::Deferred};
  pp::SdActiveDetailStore activeDetail_{sdPersistence_, pp::SdActiveDetailStore::Names::FatShort};
  pp::InputModule input_;
  pp::Controller controller_;
  pp::RaceControlModule& raceControl_ = controller_.control;
  pp::RaceEngineModule& raceEngine_ = controller_.engine;
  pp::Noticeboard& noticeboard_ = controller_.noticeboard;
  pp::CustomerMaintenanceService maintenance_{memory_, history_, records_, raceControl_};
#if defined(PP_CORE_ENGINEERING_OTA)
  static constexpr char OtaBoard[] = "core-esp32s3-devkitc-1-n16r8";
  pp::DefaultFirmwareValidationProvider firmwareValidation_{"plonk-and-play", OtaBoard};
  pp::FirmwareUpdateStateMachine firmwareUpdateState_{
      pp::FirmwareIdentity{"plonk-and-play", OtaBoard, "boot", 0}, firmwareValidation_};
  pp::Esp32FirmwareUpdateAdapter firmwareUpdateAdapter_{&firmwareUpdateState_, OtaBoard};
  pp::Esp32FirmwareUpdateService firmwareUpdateService_{firmwareUpdateState_, firmwareUpdateAdapter_};
  bool otaBootPending_ = false;
  bool otaStoresReady_ = false;
  pp::Time otaHealthDeadline_ = 0;
#endif
  pp::BrowserInterface browser_;
  pp::MemoryModule memoryModule_;
  char elfSha256_[65]{};
  bool initialized_ = false;
};

CoreRuntime runtime;

}  // namespace

void setup() { runtime.begin(); }
void loop() { runtime.tick(); }

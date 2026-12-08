#pragma once

#include <Arduino.h>
#include "firmware_update_api.h"
#include "race_control.h"

namespace pp {

class CustomerMaintenanceService final : public pp::MaintenanceEndpoint {
public:
  CustomerMaintenanceService(pp::Memory& memory, pp::HistoryStore& history,
                             pp::TrackRecordStore& records, pp::RaceControlModule& raceControl)
      : memory_(memory), history_(history), records_(records), raceControl_(raceControl) {}
  pp::MaintenanceApiResult restart(uint64_t owner, const pp::MaintenanceRequestContext& context) override {
    if (!eligible(owner, context)) return context.controllingMaster ? pp::MaintenanceApiResult::LifecycleNotSettled : pp::MaintenanceApiResult::PermissionDenied;
    if (!context.confirmed) return pp::MaintenanceApiResult::ConfirmationRequired;
    if (rebootRequested_) return pp::MaintenanceApiResult::Busy;
    Serial.println("[WP6 MAINT] restart requested");
    rebootRequested_ = true;
    return pp::MaintenanceApiResult::Accepted;
  }
  pp::MaintenanceApiResult resetSettings(uint64_t owner, const pp::MaintenanceRequestContext& context) override {
    if (!eligible(owner, context)) return context.controllingMaster ? pp::MaintenanceApiResult::LifecycleNotSettled : pp::MaintenanceApiResult::PermissionDenied;
    if (!context.confirmed) return pp::MaintenanceApiResult::ConfirmationRequired;
    if (rebootRequested_) return pp::MaintenanceApiResult::Busy;
    if (!memory_.resetToDefaults()) return pp::MaintenanceApiResult::Failed;
    Serial.println("[WP6 MAINT] reset settings committed; customer records retained");
    rebootRequested_ = true;
    return pp::MaintenanceApiResult::Accepted;
  }
  pp::MaintenanceApiResult eraseEverything(uint64_t owner, const pp::MaintenanceRequestContext& context) override {
    if (!eligible(owner, context)) return context.controllingMaster ? pp::MaintenanceApiResult::LifecycleNotSettled : pp::MaintenanceApiResult::PermissionDenied;
    if (!context.confirmed || !context.strongConfirmation) return pp::MaintenanceApiResult::ConfirmationRequired;
    if (rebootRequested_) return pp::MaintenanceApiResult::Busy;
    if (!history_.clear() || !records_.clearAll() || !memory_.erase()) return pp::MaintenanceApiResult::Failed;
    Serial.println("[WP6 MAINT] erase everything committed; firmware/update capability retained");
    rebootRequested_ = true;
    return pp::MaintenanceApiResult::Accepted;
  }
  bool consumeRebootRequest() override {
    const bool pending = rebootRequested_;
    rebootRequested_ = false;
    return pending;
  }
private:
  bool eligible(uint64_t owner, const pp::MaintenanceRequestContext& context) const {
    (void)owner;
    const auto lifecycle = raceControl_.state();
    const bool settled = lifecycle == pp::SessionLifecycle::Ready || lifecycle == pp::SessionLifecycle::Finished;
    return owner != 0 && context.controllingMaster && context.lifecycleSettled && settled;
  }
  pp::Memory& memory_;
  pp::HistoryStore& history_;
  pp::TrackRecordStore& records_;
  pp::RaceControlModule& raceControl_;
  bool rebootRequested_ = false;
};
} // namespace pp

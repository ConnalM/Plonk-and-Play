#pragma once

#include "diagnostic_production.h"
#include "diagnostic_trace.h"
#include "system_time.h"

namespace pp::diagnostic {

class ControllerDiagnostics final {
public:
  ControllerDiagnostics(Bus& bus, Bus::Endpoint observer, DiagnosticStorage& storage)
      : bus_(bus), observer_(observer), recorder_(storage), trace_(recorder_) {}

  bool subscribe() {
    bool subscribed = true;
    for (Type type : {Type::InputEvent, Type::StartRequest, Type::SetupRequest,
                      Type::SessionOperationRequest, Type::RequestResult,
                      Type::SessionOperation, Type::GoScheduled, Type::LapCompleted,
                      Type::CompetitionComplete, Type::InputSettlement, Type::FinishSettlement,
                      Type::FinishSettled, Type::PauseSettled, Type::NoticeboardChanged,
                      Type::Paused, Type::RestartScheduled, Type::Resumed, Type::HistoryStored,
                      Type::StorageFault, Type::RaceIntegrityFault, Type::FalseStart,
                      Type::EnduranceExpired}) {
      subscribed = bus_.subscribe(observer_, type) && subscribed;
    }
    return subscribed;
  }

  bool begin(uint64_t epoch) {
    ControllerEpoch controllerEpoch{};
    controllerEpoch.value = epoch;
    ClientId observer{};
    observer.value = 1;
    return recorder_.beginNormal(controllerEpoch, observer);
  }

  bool recoverStorage(bool lateMount = true) { return recorder_.recoverStorage(lateMount); }

  void tick(pp::SessionLifecycle lifecycle) {
    Message message;
    while (bus_.receive(observer_, message)) {
      trace_.observe(message, static_cast<uint8_t>(lifecycle), systemTime());
    }
    trace_.tick(systemTime());
  }

  ControllerOperationTrace& trace() { return trace_; }

private:
  Bus& bus_;
  Bus::Endpoint observer_;
  ProductionDiagnosticRecorder recorder_;
  ControllerOperationTrace trace_;
};

} // namespace pp::diagnostic

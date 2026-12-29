#pragma once

// Thin ESP32 platform adapter for the WP6 controller-side update state
// machine.  It owns only OTA partition/bootloader operations; Browser/API
// code remains outside this boundary.

#include "pp/firmware_update.h"
#include "pp/signed_update_envelope.h"

#if defined(ARDUINO_ARCH_ESP32) || defined(ESP_PLATFORM)

#include <Arduino.h>
#include <esp_image_format.h>
#include <esp_err.h>
#include <esp_ota_ops.h>
#if __has_include(<esp_idf_version.h>)
#include <esp_idf_version.h>
#endif

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace pp {

enum class FirmwarePlatformResult : uint8_t {
  Ok,
  NotReady,
  InvalidState,
  Capacity,
  WriteFailed,
  ValidationFailed,
  RollbackFailed,
};

class Esp32FirmwareUpdateAdapter final {
 public:
  explicit Esp32FirmwareUpdateAdapter(FirmwareUpdateStateMachine* stateMachine = nullptr,
                                      const char* board = boardName())
      : stateMachine_(stateMachine), board_(board) {}

  // Read-only initialization.  This does not erase, mount, select, or reboot
  // an image.  It records the currently running slot as the known-good slot.
  bool initialize() {
    running_ = esp_ota_get_running_partition();
    next_ = esp_ota_get_next_update_partition(running_);
    // Fresh Wokwi images do not contain an initialized otadata record yet.
    // Keep production on the native round-robin selection, but discover the
    // inactive OTA slot directly so adapter startup remains observable there.
    if (!next_) {
      const esp_partition_t* ota0 = esp_partition_find_first(
          ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_0, nullptr);
      const esp_partition_t* ota1 = esp_partition_find_first(
          ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_1, nullptr);
      next_ = running_ == ota0 ? ota1 : ota0;
    }
    if (!running_ || !next_) {
      Serial.println("[WP6 OTA] adapter initialization FAILED no OTA slots");
      initialized_ = false;
      return false;
    }
    copyDescription(running_, knownGoodDescription_);
    initialized_ = true;
    esp_ota_img_states_t state{};
    const esp_err_t stateResult = esp_ota_get_state_partition(running_, &state);
    pendingBoot_ = stateResult == ESP_OK && state == ESP_OTA_IMG_PENDING_VERIFY;
    if (stateMachine_) {
      FirmwareIdentity knownIdentity = identityFromDescription(knownGoodDescription_);
      if (pendingBoot_) {
        // On a pending candidate boot, the inactive OTA slot is the previous
        // known-good image. Reconstruct both identities before health gating.
        esp_app_desc_t previous{};
        if (esp_ota_get_partition_description(next_, &previous) == ESP_OK) {
          knownGoodDescription_ = previous;
          knownIdentity = identityFromDescription(knownGoodDescription_);
          candidateDescription_ = {};
          copyDescription(running_, candidateDescription_);
          FirmwareCandidate pendingCandidate = candidateFromDescription(candidateDescription_, 0);
          stateMachine_->setKnownGoodIdentity(knownIdentity);
          stateMachine_->restorePendingCandidate(pendingCandidate);
        }
      } else {
        stateMachine_->setKnownGoodIdentity(knownIdentity);
      }
    }
    Serial.printf("[WP6 OTA] adapter initialized running=%s next=%s pending=%u rollback=%u\n",
                  running_->label, next_->label, pendingBoot_ ? 1u : 0u,
#if defined(CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE)
                  1u
#else
                  0u
#endif
    );
    return true;
  }

  bool initialized() const { return initialized_; }
  bool pendingBoot() const { return pendingBoot_; }
  const esp_partition_t* runningPartition() const { return running_; }
  const esp_partition_t* candidatePartition() const { return next_; }
  const esp_app_desc_t& knownGoodDescription() const { return knownGoodDescription_; }
  const FirmwareValidationDiagnostic& validationDiagnostic() const { return validationDiagnostic_; }
  size_t bytesWritten() const { return bytesWritten_; }
  size_t candidateCapacity() const { return next_ ? next_->size : 0; }
  bool stagingActive() const { return packageActive_; }

  FirmwarePlatformResult abortStaging() {
    if (!packageActive_) return FirmwarePlatformResult::InvalidState;
    const esp_err_t result = handleActive_ ? esp_ota_abort(handle_) : ESP_OK;
    handleActive_ = false;
    handle_ = 0;
    packageActive_ = false;
    verifier_.reset();
    return result == ESP_OK ? FirmwarePlatformResult::Ok : FirmwarePlatformResult::WriteFailed;
  }

  // Stage a complete candidate into the inactive OTA slot.  esp_ota_end is
  // the framework integrity/signature validation boundary; product identity,
  // board compatibility and version policy remain the state-machine validator.
  FirmwarePlatformResult beginStaging(size_t packageSize = OTA_SIZE_UNKNOWN) {
    if (!initialized_ || !next_ || packageActive_) return FirmwarePlatformResult::InvalidState;
    if (packageSize == OTA_SIZE_UNKNOWN || packageSize > next_->size + 256u) return FirmwarePlatformResult::Capacity;
    validationDiagnostic_ = {};
    const SignedEnvelopeResult result = verifier_.begin(packageSize, "plonk-and-play", board_);
    if (result != SignedEnvelopeResult::Ok) {
      recordValidationDiagnostic(FirmwareValidationDiagnosticStage::Ppu1Verifier,
                                 firmwareValidationDiagnosticReason(result),
                                 static_cast<int32_t>(result), firmwareValidationFailure(result));
      return FirmwarePlatformResult::ValidationFailed;
    }
    packageActive_ = true;
    bytesWritten_ = 0;
    return FirmwarePlatformResult::Ok;
  }

  FirmwarePlatformResult writeStaging(const uint8_t* data, size_t size) {
    if (!packageActive_ || !data || !size) return FirmwarePlatformResult::InvalidState;
    const SignedEnvelopeResult result = verifier_.consume(data, size, this, &beginPayloadThunk, &writePayloadThunk);
    if (result != SignedEnvelopeResult::Ok) {
      recordValidationDiagnostic(FirmwareValidationDiagnosticStage::Ppu1Verifier,
                                 firmwareValidationDiagnosticReason(result),
                                 static_cast<int32_t>(result), firmwareValidationFailure(result));
    }
    return result == SignedEnvelopeResult::Ok ? FirmwarePlatformResult::Ok : FirmwarePlatformResult::ValidationFailed;
  }

  FirmwarePlatformResult finishStaging(FirmwareCandidate& candidate) {
    if (!packageActive_ || !handleActive_) return FirmwarePlatformResult::InvalidState;
    SignedEnvelopeIdentity envelope{};
    const SignedEnvelopeResult envelopeResult = verifier_.finish(envelope);
    if (envelopeResult != SignedEnvelopeResult::Ok) {
      recordValidationDiagnostic(FirmwareValidationDiagnosticStage::Ppu1Verifier,
                                 firmwareValidationDiagnosticReason(envelopeResult),
                                 static_cast<int32_t>(envelopeResult), firmwareValidationFailure(envelopeResult));
      esp_ota_abort(handle_); handleActive_ = false; handle_ = 0; packageActive_ = false; verifier_.reset();
      return FirmwarePlatformResult::ValidationFailed;
    }
    const esp_err_t result = esp_ota_end(handle_);
    handleActive_ = false;
    handle_ = 0;
    packageActive_ = false;
    if (result != ESP_OK) {
      recordValidationDiagnostic(FirmwareValidationDiagnosticStage::EspOtaEnd,
                                 FirmwareValidationDiagnosticReason::OtaEndFailed,
                                 static_cast<int32_t>(result), FirmwareValidationFailure::IntegrityFailure);
      return FirmwarePlatformResult::ValidationFailed;
    }

    esp_app_desc_t description{};
    const esp_err_t descriptionResult = esp_ota_get_partition_description(next_, &description);
    if (descriptionResult != ESP_OK) {
      recordValidationDiagnostic(FirmwareValidationDiagnosticStage::PartitionDescription,
                                 FirmwareValidationDiagnosticReason::PartitionDescriptionFailed,
                                 static_cast<int32_t>(descriptionResult), FirmwareValidationFailure::IntegrityFailure);
      return FirmwarePlatformResult::ValidationFailed;
    }
    candidateDescription_ = description;
    candidate = {};
    candidate.identity = identityFromEnvelope(envelope);
    const FirmwareIdentity imageIdentity = identityFromDescription(candidateDescription_);
    if (!sameIdentity(candidate.identity, imageIdentity)) {
      recordValidationDiagnostic(FirmwareValidationDiagnosticStage::ImageIdentity,
                                 FirmwareValidationDiagnosticReason::IdentityMismatch,
                                 0, FirmwareValidationFailure::IncompatibleTarget);
      // Bounded development/acceptance evidence. It contains only public image
      // identity fields, never package bytes or signing material.
      Serial.printf("[WP6 OTA] validation rejected stage=image_identity manifest_build=%s image_build=%s manifest_version=%lu image_secure_version=%lu\n",
                    candidate.identity.buildId ? candidate.identity.buildId : "",
                    imageIdentity.buildId ? imageIdentity.buildId : "",
                    static_cast<unsigned long>(candidate.identity.version),
                    static_cast<unsigned long>(imageIdentity.version));
      return FirmwarePlatformResult::ValidationFailed;
    }
    candidate.imageSize = bytesWritten_;
    candidate.complete = true;
    candidate.integrityValid = true;
    // esp_ota_end performs platform image-format/integrity validation. The
    // signed P&P envelope is the product-authenticity boundary.
    candidate.authenticated = true;
    if (stateMachine_ && !stateMachine_->finishStaging(candidate)) {
      const FirmwareValidationFailure failure = stateMachine_->validationFailure();
      recordValidationDiagnostic(FirmwareValidationDiagnosticStage::StateMachine,
                                 FirmwareValidationDiagnosticReason::StateMachineRejected,
                                 static_cast<int32_t>(failure), failure);
      return FirmwarePlatformResult::ValidationFailed;
    }
    return FirmwarePlatformResult::Ok;
  }

  // Select the validated inactive slot and move the state machine to its
  // post-reboot health-confirmation boundary.  This does not reboot.
  FirmwarePlatformResult selectCandidate() {
    if (!initialized_ || !next_ || !candidateDescription_.magic_word) {
      Serial.println("[WP6 OTA] install boot-select rejected reason=INVALID_STATE");
      return FirmwarePlatformResult::InvalidState;
    }
    Serial.printf("[WP6 OTA] install boot-select attempted target=%s\n", next_->label);
    const esp_err_t selected = esp_ota_set_boot_partition(next_);
    if (selected != ESP_OK) {
      Serial.printf("[WP6 OTA] install boot-select failed result=%d\n", static_cast<int>(selected));
      return FirmwarePlatformResult::WriteFailed;
    }
    if (stateMachine_ && !stateMachine_->beginInstall()) {
      // Never leave a boot-selection side effect behind a rejected state
      // transition; restore the previously running known-good slot.
      esp_ota_set_boot_partition(running_);
      Serial.println("[WP6 OTA] install boot-select reverted reason=STATE_REJECTED");
      return FirmwarePlatformResult::InvalidState;
    }
    pendingBoot_ = true;
    Serial.println("[WP6 OTA] install boot-select accepted");
    return FirmwarePlatformResult::Ok;
  }

  // Called after normal startup health checks on the candidate boot.
  FirmwarePlatformResult confirmHealth(bool healthy) {
    if (!initialized_ || !pendingBoot_) return FirmwarePlatformResult::InvalidState;
    if (healthy) {
      if (stateMachine_ && !stateMachine_->healthConfirmation(true)) return FirmwarePlatformResult::InvalidState;
      if (esp_ota_mark_app_valid_cancel_rollback() != ESP_OK) return FirmwarePlatformResult::ValidationFailed;
      pendingBoot_ = false;
      return FirmwarePlatformResult::Ok;
    }

    if (stateMachine_) stateMachine_->healthConfirmation(false);
#if defined(ESP_IDF_VERSION_MAJOR) && ESP_IDF_VERSION_MAJOR >= 5
    const esp_err_t rollback = esp_ota_mark_app_invalid_rollback();
#else
    // Older Arduino/IDF combinations expose only the rebooting rollback API.
    // It is still the bootloader-owned rollback boundary; successful return is
    // not expected because the call restarts immediately.
    const esp_err_t rollback = esp_ota_mark_app_invalid_rollback_and_reboot();
#endif
    const bool restored = rollback == ESP_OK;
    if (stateMachine_) stateMachine_->completeRollback(restored);
    if (!restored) return FirmwarePlatformResult::RollbackFailed;
    pendingBoot_ = false;
    esp_restart();
    return FirmwarePlatformResult::Ok;  // unreachable on real hardware
  }

  static const char* boardName() { return "esp32-8048s070"; }

 private:
  static bool beginPayloadThunk(void* context, size_t imageSize) {
    return static_cast<Esp32FirmwareUpdateAdapter*>(context)->beginPayload(imageSize);
  }
  static bool writePayloadThunk(void* context, const uint8_t* data, size_t size) {
    return static_cast<Esp32FirmwareUpdateAdapter*>(context)->writePayload(data, size);
  }
  static const char* validationDiagnosticStageText(FirmwareValidationDiagnosticStage stage) {
    switch (stage) {
      case FirmwareValidationDiagnosticStage::Ppu1Verifier: return "ppu1";
      case FirmwareValidationDiagnosticStage::EspOtaEnd: return "esp_ota_end";
      case FirmwareValidationDiagnosticStage::PartitionDescription: return "partition_description";
      case FirmwareValidationDiagnosticStage::ImageIdentity: return "image_identity";
      case FirmwareValidationDiagnosticStage::StateMachine: return "state_machine";
      default: return "none";
    }
  }
  static const char* validationDiagnosticReasonText(FirmwareValidationDiagnosticReason reason) {
    switch (reason) {
      case FirmwareValidationDiagnosticReason::UnsupportedVersion: return "unsupported_version";
      case FirmwareValidationDiagnosticReason::Malformed: return "malformed";
      case FirmwareValidationDiagnosticReason::Truncated: return "truncated";
      case FirmwareValidationDiagnosticReason::SizeMismatch: return "size_mismatch";
      case FirmwareValidationDiagnosticReason::ProductMismatch: return "product_mismatch";
      case FirmwareValidationDiagnosticReason::BoardMismatch: return "board_mismatch";
      case FirmwareValidationDiagnosticReason::DigestMismatch: return "digest_mismatch";
      case FirmwareValidationDiagnosticReason::Unsigned: return "unsigned";
      case FirmwareValidationDiagnosticReason::InvalidSignature: return "invalid_signature";
      case FirmwareValidationDiagnosticReason::VerificationUnavailable: return "verification_unavailable";
      case FirmwareValidationDiagnosticReason::OtaEndFailed: return "ota_end_failed";
      case FirmwareValidationDiagnosticReason::PartitionDescriptionFailed: return "description_read_failed";
      case FirmwareValidationDiagnosticReason::IdentityMismatch: return "identity_mismatch";
      case FirmwareValidationDiagnosticReason::StateMachineRejected: return "state_machine_rejected";
      default: return "none";
    }
  }
  void recordValidationDiagnostic(FirmwareValidationDiagnosticStage stage,
                                  FirmwareValidationDiagnosticReason reason,
                                  int32_t code,
                                  FirmwareValidationFailure failure) {
    const FirmwareValidationDiagnostic value{stage, reason, code, failure};
    if (!recordFirstFirmwareValidationDiagnostic(validationDiagnostic_, value)) return;
    Serial.printf("[WP6 OTA] validation rejected stage=%s reason=%s code=%ld\n",
                  validationDiagnosticStageText(stage), validationDiagnosticReasonText(reason),
                  static_cast<long>(code));
  }
  bool beginPayload(size_t imageSize) {
    if (!imageSize || imageSize > next_->size || handleActive_) return false;
    if (esp_ota_begin(next_, imageSize, &handle_) != ESP_OK) return false;
    handleActive_ = true;
    bytesWritten_ = 0;
    return true;
  }
  bool writePayload(const uint8_t* data, size_t size) {
    if (!handleActive_ || bytesWritten_ + size > next_->size || esp_ota_write(handle_, data, size) != ESP_OK) return false;
    bytesWritten_ += size;
    return true;
  }
  static FirmwareIdentity identityFromEnvelope(const SignedEnvelopeIdentity& identity) {
    return FirmwareIdentity(identity.product, identity.board, identity.buildId, identity.version);
  }
  static bool sameIdentity(const FirmwareIdentity& a, const FirmwareIdentity& b) {
    return a.version == b.version && a.product && b.product && strcmp(a.product, b.product) == 0 &&
           a.board && b.board && strcmp(a.board, b.board) == 0 && a.buildId && b.buildId && strcmp(a.buildId, b.buildId) == 0;
  }
  FirmwareIdentity identityFromDescription(const esp_app_desc_t& description) const {
    FirmwareIdentity identity;
    identity.product = description.project_name;
    identity.board = board_;
    identity.buildId = description.version;
    identity.version = description.secure_version;
    return identity;
  }

  FirmwareCandidate candidateFromDescription(const esp_app_desc_t& description, size_t imageSize) const {
    FirmwareCandidate candidate;
    candidate.identity = identityFromDescription(description);
    candidate.imageSize = imageSize;
    candidate.complete = true;
    candidate.integrityValid = true;
    candidate.authenticated = true;
    return candidate;
  }

  static void copyDescription(const esp_partition_t* partition, esp_app_desc_t& out) {
    if (!partition || esp_ota_get_partition_description(partition, &out) != ESP_OK) out = {};
  }

  FirmwareUpdateStateMachine* stateMachine_ = nullptr;
  const char* const board_;
  const esp_partition_t* running_ = nullptr;
  const esp_partition_t* next_ = nullptr;
  esp_ota_handle_t handle_ = 0;
  size_t bytesWritten_ = 0;
  bool initialized_ = false;
  bool handleActive_ = false;
  bool packageActive_ = false;
  bool pendingBoot_ = false;
  FirmwareValidationDiagnostic validationDiagnostic_{};
  SignedFirmwareEnvelopeVerifier verifier_;
  esp_app_desc_t knownGoodDescription_{};
  esp_app_desc_t candidateDescription_{};
};

// Controller-owned Browser/update boundary. It coordinates the already
// approved state machine with the ESP32 adapter but exposes no OTA primitives
// to Browser code.
class Esp32FirmwareUpdateService final : public FirmwareUpdateEndpoint {
 public:
  Esp32FirmwareUpdateService(FirmwareUpdateStateMachine& stateMachine,
                             Esp32FirmwareUpdateAdapter& adapter,
                             OnlineFirmwareProvider* onlineProvider = nullptr)
      : stateMachine_(stateMachine), adapter_(adapter), onlineProvider_(onlineProvider) {}

  FirmwareUpdateApiResult begin(uint64_t owner, const FirmwareUpdateRequestContext& context,
                                size_t expectedBytes) override {
    if (!owner || !context.controllingMaster) return FirmwareUpdateApiResult::PermissionDenied;
    if (!context.lifecycleSettled) return FirmwareUpdateApiResult::LifecycleNotSettled;
    if (expectedBytes == 0) return FirmwareUpdateApiResult::InvalidRequest;
    if (stateMachine_.state() != FirmwareUpdateState::Idle &&
        stateMachine_.state() != FirmwareUpdateState::Failed &&
        stateMachine_.state() != FirmwareUpdateState::Committed &&
        stateMachine_.state() != FirmwareUpdateState::KnownGoodRestored &&
        stateMachine_.state() != FirmwareUpdateState::RecoveryRequired) {
      return FirmwareUpdateApiResult::AlreadyInProgress;
    }
    if (expectedBytes > adapter_.candidateCapacity() + 256u) return FirmwareUpdateApiResult::TooLarge;
    if (!stateMachine_.beginRequest(context)) return FirmwareUpdateApiResult::Rejected;
    const FirmwarePlatformResult result = adapter_.beginStaging(expectedBytes);
    if (result != FirmwarePlatformResult::Ok) {
      stateMachine_.abortRequest(adapterValidationFailure(FirmwareValidationFailure::Incomplete));
      return result == FirmwarePlatformResult::Capacity ? FirmwareUpdateApiResult::TooLarge : FirmwareUpdateApiResult::Rejected;
    }
    owner_ = owner;
    expectedBytes_ = expectedBytes;
    receivedBytes_ = 0;
    return FirmwareUpdateApiResult::Accepted;
  }

  FirmwareUpdateApiResult upload(uint64_t owner, const uint8_t* data, size_t size) override {
    if (!ownerMatches(owner) || stateMachine_.state() != FirmwareUpdateState::ReceivingStaging) return FirmwareUpdateApiResult::NotReady;
    if (!data || size == 0 || receivedBytes_ + size > expectedBytes_) return FirmwareUpdateApiResult::InvalidRequest;
    const FirmwarePlatformResult result = adapter_.writeStaging(data, size);
    if (result != FirmwarePlatformResult::Ok) {
      adapter_.abortStaging();
      stateMachine_.abortRequest(adapterValidationFailure(FirmwareValidationFailure::Incomplete));
      return result == FirmwarePlatformResult::Capacity ? FirmwareUpdateApiResult::TooLarge : FirmwareUpdateApiResult::Rejected;
    }
    receivedBytes_ += size;
    return FirmwareUpdateApiResult::Accepted;
  }

  FirmwareUpdateApiResult validate(uint64_t owner) override {
    if (!ownerMatches(owner) || stateMachine_.state() != FirmwareUpdateState::ReceivingStaging) return FirmwareUpdateApiResult::NotReady;
    if (receivedBytes_ != expectedBytes_) {
      adapter_.abortStaging();
      stateMachine_.abortRequest();
      return FirmwareUpdateApiResult::IncompleteUpload;
    }
    FirmwareCandidate candidate{};
    const FirmwarePlatformResult result = adapter_.finishStaging(candidate);
    if (result != FirmwarePlatformResult::Ok) {
      stateMachine_.abortRequest(adapterValidationFailure(FirmwareValidationFailure::IntegrityFailure));
      return FirmwareUpdateApiResult::InvalidCandidate;
    }
    return FirmwareUpdateApiResult::Accepted;
  }

  FirmwareUpdateApiResult install(uint64_t owner, const FirmwareUpdateRequestContext& context) override {
    if (!owner || !context.controllingMaster) return FirmwareUpdateApiResult::PermissionDenied;
    if (!context.lifecycleSettled) return FirmwareUpdateApiResult::LifecycleNotSettled;
    if (!ownerMatches(owner)) return FirmwareUpdateApiResult::PermissionDenied;
    if (stateMachine_.state() != FirmwareUpdateState::CandidateReady) return FirmwareUpdateApiResult::InvalidCandidate;
    if (adapter_.selectCandidate() != FirmwarePlatformResult::Ok) return FirmwareUpdateApiResult::Rejected;
    rebootRequested_ = true;
    Serial.println("[WP6 OTA] install restart requested");
    return FirmwareUpdateApiResult::Accepted;
  }

  void abort(uint64_t owner) override {
    if (!ownerMatches(owner)) return;
    if (adapter_.stagingActive()) adapter_.abortStaging();
    stateMachine_.abortRequest();
    owner_ = 0;
    expectedBytes_ = receivedBytes_ = 0;
  }

  bool owns(uint64_t owner) const override { return ownerMatches(owner); }

  FirmwareUpdateStatusView status() const override {
    FirmwareUpdateStatusView view;
    view.state = stateMachine_.state();
    view.validationFailure = stateMachine_.validationFailure();
    view.validationDiagnostic = adapter_.validationDiagnostic();
    view.lastRejection = stateMachine_.lastRejection();
    view.receivedBytes = receivedBytes_;
    view.expectedBytes = expectedBytes_;
    view.knownGoodVersion = stateMachine_.knownGood().version;
    view.pendingReboot = rebootRequested_;
    view.onlineOffer = onlineOffer_;
    return view;
  }

  FirmwareUpdateApiResult checkOnline(uint64_t owner, const FirmwareUpdateRequestContext& context,
                                      FirmwareOnlineOffer& offer) override {
    offer = {};
    if (!owner || !context.controllingMaster) return FirmwareUpdateApiResult::PermissionDenied;
    if (!context.lifecycleSettled) return FirmwareUpdateApiResult::LifecycleNotSettled;
    if (!onlineProvider_) return FirmwareUpdateApiResult::OnlineProviderUnavailable;
    const FirmwareUpdateApiResult result = onlineProvider_->check(stateMachine_.knownGood(), offer);
    if (result == FirmwareUpdateApiResult::Accepted) onlineOffer_ = offer;
    return result;
  }

  FirmwareUpdateApiResult startOnline(uint64_t owner, const FirmwareUpdateRequestContext& context) override {
    if (!onlineProvider_ || !onlineOffer_.available || !onlineOffer_.imageSize) {
      return FirmwareUpdateApiResult::OnlineProviderUnavailable;
    }
    const FirmwareUpdateApiResult begun = begin(owner, context, onlineOffer_.imageSize);
    if (begun != FirmwareUpdateApiResult::Accepted) return begun;
    if (onlineProvider_->beginDownload(onlineOffer_) != FirmwareUpdateApiResult::Accepted) {
      abort(owner);
      return FirmwareUpdateApiResult::OnlineDownloadFailed;
    }
    uint8_t buffer[1024];
    size_t total = 0;
    while (total < onlineOffer_.imageSize) {
      const size_t part = onlineProvider_->read(buffer, sizeof(buffer));
      if (!part || part > sizeof(buffer) || total + part > onlineOffer_.imageSize) {
        abort(owner);
        return FirmwareUpdateApiResult::OnlineDownloadFailed;
      }
      const FirmwareUpdateApiResult uploaded = upload(owner, buffer, part);
      if (uploaded != FirmwareUpdateApiResult::Accepted) {
        abort(owner);
        return FirmwareUpdateApiResult::OnlineDownloadFailed;
      }
      total += part;
    }
    return validate(owner);
  }

  bool consumeRebootRequest() override {
    const bool pending = rebootRequested_;
    rebootRequested_ = false;
    return pending;
  }

 private:
  FirmwareValidationFailure adapterValidationFailure(FirmwareValidationFailure fallback) const {
    const FirmwareValidationFailure failure = adapter_.validationDiagnostic().validationFailure;
    return failure == FirmwareValidationFailure::None ? fallback : failure;
  }
  bool ownerMatches(uint64_t owner) const { return owner != 0 && owner_ == owner; }
  FirmwareUpdateStateMachine& stateMachine_;
  Esp32FirmwareUpdateAdapter& adapter_;
  uint64_t owner_ = 0;
  size_t expectedBytes_ = 0;
  size_t receivedBytes_ = 0;
  bool rebootRequested_ = false;
  OnlineFirmwareProvider* onlineProvider_ = nullptr;
  FirmwareOnlineOffer onlineOffer_{};
};

}  // namespace pp

#else

namespace pp {
// Host builds use deterministic fakes; the ESP32 implementation above is
// intentionally unavailable outside the platform SDK.
class Esp32FirmwareUpdateAdapter final {
 public:
  bool initialize() { return false; }
  bool initialized() const { return false; }
  const FirmwareValidationDiagnostic& validationDiagnostic() const { return diagnostic_; }
 private:
  FirmwareValidationDiagnostic diagnostic_{};
};
class Esp32FirmwareUpdateService final : public FirmwareUpdateEndpoint {
 public:
  Esp32FirmwareUpdateService(FirmwareUpdateStateMachine&, Esp32FirmwareUpdateAdapter&, OnlineFirmwareProvider* = nullptr) {}
  FirmwareUpdateApiResult begin(uint64_t, const FirmwareUpdateRequestContext&, size_t) override { return FirmwareUpdateApiResult::Rejected; }
  FirmwareUpdateApiResult upload(uint64_t, const uint8_t*, size_t) override { return FirmwareUpdateApiResult::Rejected; }
  FirmwareUpdateApiResult validate(uint64_t) override { return FirmwareUpdateApiResult::Rejected; }
  FirmwareUpdateApiResult install(uint64_t, const FirmwareUpdateRequestContext&) override { return FirmwareUpdateApiResult::Rejected; }
  void abort(uint64_t) override {}
  bool owns(uint64_t) const override { return false; }
  FirmwareUpdateStatusView status() const override { return {}; }
  bool consumeRebootRequest() override { return false; }
  FirmwareUpdateApiResult checkOnline(uint64_t, const FirmwareUpdateRequestContext&, FirmwareOnlineOffer&) override { return FirmwareUpdateApiResult::OnlineProviderUnavailable; }
  FirmwareUpdateApiResult startOnline(uint64_t, const FirmwareUpdateRequestContext&) override { return FirmwareUpdateApiResult::OnlineProviderUnavailable; }
};
}  // namespace pp

#endif

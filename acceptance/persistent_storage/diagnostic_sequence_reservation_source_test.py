from pathlib import Path

source = Path("firmware/include/pp/diagnostic_sd.h").read_text()
contract = Path("firmware/include/pp/diagnostic_sequence_reservation.h").read_text()
export = Path("firmware/include/pp/diagnostic_export.h").read_text()
browser = Path("firmware/include/pp/browser_interface.h").read_text()

required = [
    'static constexpr uint16_t FormatVersion = 2;',
    'const bool initializationAllowed = metadataVirgin && !migrationMarkerPresent() &&',
    '(!hadDiagnosticFiles || createdFreshFile || legacyStream);',
    'migrationMarkerPath_(layout == Layout::FatShort ? "/pp-diag/managed.bin" : "/pp-diagnostics/managed.bin"),',
    'const bool legacyAllowed = metadataVirgin && legacyStream && !migrationMarkerPresent();',
    'bool migrationMarkerPresent() const',
    'bool ensureMigrationMarker()',
    'migrationMarkerPresent(),',
    'return legacy;',

    'sequenceReservation_.reserve(boundaryStore, lastSequence_, initializationAllowed)',
    '!owner_.missing(sequenceAPath_)',
    '!owner_.missing(sequenceBPath_)',
    '!owner_.missing(sequenceATemporaryPath_)',
    '!owner_.missing(sequenceBTemporaryPath_)',
    'header[6] = 1; // legacy sequence history cannot be reconstructed',
    'legacySequenceHistoryUncertain_',
    '(version == FormatVersion && (flags & ~uint16_t(1)) != 0)',
    'if (sequence <= lastSequence_)',
    'if (!sequenceReservation_.permits(sequence))',
    'sequenceReservationPending_ = true;',
    'sequenceReservationFaulted_ = true;',
    'if (sequenceReservationFaulted_)',
    'FailureReason::SequenceReservationUnavailable',
    'owner_.recoveryAllowed()',
    '(!writeRecoveryPending_ && !sequenceReservationPending_)',
    'sequenceReservation_.reserve(boundaryStore, lastSequence_, legacyAllowed)',
]
for item in required:
    assert item in source, f"missing durable sequence invariant: {item}"

migration_guard = 'if (legacyStream && (!ensureMigrationMarker() || !migrateLegacyFile())) {'
assert source.count(migration_guard) == 2, "begin and recover must both persist the migration marker before migration"

assert 'static constexpr uint64_t Block = 4096;' in contract
assert 'newer.through != older.through + Block' in contract
assert r'\"storageFailureReason\":%u' in export
assert 'metadata.storageFailureReason = static_cast<uint8_t>(storage.lastFailure);' in browser
assert 'SequenceBoundaryCodec::decode' in source
assert 'SequenceBoundaryCodec::encode' in source

# Recovery must not reopen the append path until the durable reservation has
# been validated and a new range has been committed.
recover = source[source.index('StorageResult recover() override'):source.index('template<class Recover>')]
assert recover.index('sequenceReservation_.reserve') < recover.index('open_ = true')

# The append path must only check the in-RAM reservation; it must not publish
# another block while a race is active.
append = source[source.index('StorageResult tryAppend'):source.index('size_t count() const override')]
assert 'sequenceReservation_.permits(sequence)' in append
assert 'SequenceBoundaryStore' not in append
assert 'publish(' not in append

print("diagnostic sequence reservation source contract: PASS")

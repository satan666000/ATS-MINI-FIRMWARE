#pragma once

// Módulo interno: se incluye después del estado del receptor.
constexpr uint8_t SYNC_MIN_SNR_DB = 6;
constexpr uint8_t SYNC_MIN_RSSI_DBUV = 18;
constexpr uint32_t SYNC_CHECK_INTERVAL_MS = 250;
constexpr uint32_t SYNC_HOLD_TIME_MS = 1500;
constexpr uint32_t SYNC_SETTLE_MS = 500;

bool afcEnabled = false; // Mantener el valor inicial y la preferencia guardada.
static bool syncGoodSignal = false;
static uint32_t lastSyncEval = 0;
static uint32_t syncResetAt = 0;
static uint32_t lastValidSignalMs = 0;

inline bool isSyncEligible() {
 return ready && band != 0 && band != CB_BAND && (mode == 1 || mode == 2) && patchLoaded;
}

// Indica que el AFC está habilitado, no que haya enganchado una portadora.
bool autoVfoActive() { return isSyncEligible() && afcEnabled; }

void resetSyncSignal() {
 syncGoodSignal = false;
 syncResetAt = lastSyncEval = millis();
 lastValidSignalMs = 0;
}

void setSyncPreference(bool enabled) {
 if (afcEnabled == enabled) return;
 afcEnabled = enabled;
 resetSyncSignal();
 filterCandidate = 255;
 lastFilterChange = millis();
}

// Usa las muestras existentes; RSSI/SNR no prueban enganche ni miden el desvío.
bool updateAutoSync(uint8_t rssi, uint8_t snr, uint32_t now) {
 const bool previous = syncGoodSignal;
 if (!autoVfoActive()) {
  syncGoodSignal = false;
 } else if (now - syncResetAt >= SYNC_SETTLE_MS &&
            now - lastSyncEval >= SYNC_CHECK_INTERVAL_MS) {
  lastSyncEval = now;
  if (rssi >= SYNC_MIN_RSSI_DBUV && snr >= SYNC_MIN_SNR_DB) {
   lastValidSignalMs = now;
   syncGoodSignal = true;
  } else if (now - lastValidSignalMs >= SYNC_HOLD_TIME_MS) {
   syncGoodSignal = false;
  }
 }
 return previous != syncGoodSignal;
}

const char* getSyncStatusLabel() {
 if (!autoVfoActive()) return "SYNC OFF";
 return syncGoodSignal ? "SYNC / buena señal" : "SYNC / señal baja";
}

#include "power_monitor.h"
#include "signals.h"
#include <Arduino.h>

// ==========================================
// 🎛️ ORCHESTRATORE NODO A - SCEGLI IL MODO
// 1 = MODE DEFAULT  (Sinusoidi pulite 3Hz + 5Hz)
// 2 = MODE BONUS 1  (Rotazione 3 segnali diversi)
// 3 = MODE BONUS 2  (Segnale con Rumore Gaussiano e Anomalie)
// ==========================================
#define RUN_MODE 1

TaskHandle_t TaskSignalHandle;

void setup() {
  Serial.begin(115200);
  while (!Serial) {
    delay(10);
  }
  delay(1000);

  Serial.println("=========================================");
  Serial.println("AVVIO NODO A: GENERATORE SEGNALE (WROOM)");

  // Inizializza il monitoraggio energetico (modulo separato)
  initPowerMonitor();

  // Avvio selettivo dei task
  if (RUN_MODE == 1) {
    Serial.println("MODALITA': DEFAULT (3Hz + 5Hz Pulito)");
    xTaskCreatePinnedToCore(vTaskSignalDefault, "SigDefTask", 4096, NULL, 2,
                            &TaskSignalHandle, 1);
  } else if (RUN_MODE == 2) {
    Serial.println("MODALITA': BONUS 1 (Test 3 Segnali Diversi)");
    xTaskCreatePinnedToCore(vTaskSignalBonus1, "SigBon1Task", 4096, NULL, 2,
                            &TaskSignalHandle, 1);
  } else if (RUN_MODE == 3) {
    Serial.println("MODALITA': BONUS 2 (Rumore e Anomalie)");
    xTaskCreatePinnedToCore(vTaskSignalBonus2, "SigBon2Task", 4096, NULL, 2,
                            &TaskSignalHandle, 1);
  }
  Serial.println("=========================================");
}

void loop() {
  vTaskDelete(NULL); // Lasciamo lavorare FreeRTOS in pace
}
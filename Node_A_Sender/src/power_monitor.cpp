#include "power_monitor.h"
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_INA219.h>

Adafruit_INA219 ina219;
TaskHandle_t TaskPowerHandle;

// Questo è il loop "infinito" del sensore di potenza
void vTaskPowerMonitor(void *pvParameters) {
    for(;;) {
        float busvoltage = ina219.getBusVoltage_V();
        float current_mA = ina219.getCurrent_mA();
        float power_mW = ina219.getPower_mW();

        // Stampa i consumi con un prefisso [INA219] per distinguerli
dai log del segnale
        Serial.printf("[INA219] Volt: %.2f V | Corrente: %7.2f mA |
Potenza: %7.2f mW\n",
                      busvoltage, current_mA, power_mW);

        // Aspetta 100ms (usando la funzione delay di FreeRTOS per non
bloccare il core)
        vTaskDelay(100 / portTICK_PERIOD_MS);
    }
}

// Questa è la funzione chiamata dal tuo main.cpp
void initPowerMonitor() {
    if (!ina219.begin()) {
        Serial.println("Errore: INA219 non trovato! Controlla i cavi SDA/SCL.");
        while (1) { delay(10); } // Blocco di sicurezza se l'I2C non è
collegato bene
    }

    ina219.setCalibration_32V_1A();
    Serial.println("Sensore INA219 pronto. Avvio Task sul Core 0...");

    // Creiamo il Task per leggere i consumi sul Core 0
    // (così non rallenta la generazione del segnale sul Core 1)
    xTaskCreatePinnedToCore(
        vTaskPowerMonitor, // Funzione da eseguire
        "PowerMonTask",    // Nome del task
        4096,              // Memoria
        NULL,              // Parametri
        1,                 // Priorità
        &TaskPowerHandle,  // Handle
        0                  // Core 0
    );
}
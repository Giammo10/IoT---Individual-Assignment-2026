#include "signals.h"
#include <Arduino.h>

const float MAX_AMP_B1 = 10.0;

// Variabile globale volatile per lo switch dei segnali
volatile int current_signal_b1 = 1; 

uint8_t mapToDAC_bonus1(float signal_value) {
    if (signal_value > MAX_AMP_B1) signal_value = MAX_AMP_B1;
    if (signal_value < -MAX_AMP_B1) signal_value = -MAX_AMP_B1;
    float normalized = (signal_value + MAX_AMP_B1) / (2.0 * MAX_AMP_B1);
    return (uint8_t)(normalized * 255.0);
}

// --- TASK AIUTANTE: Ascolta la tastiera senza bloccare il DAC ---
void vTaskSerialListenerB1(void *pvParameters) {
    while (1) {
        if (Serial.available() > 0) {
            char inChar = Serial.read();
            if (inChar == '1') {
                current_signal_b1 = 1;
                Serial.println("[NODO A] Manual Switch: Segnale 1 Lento (Max 5Hz) -> Max Risparmio Energetico");
            } else if (inChar == '2') {
                current_signal_b1 = 2;
                Serial.println("[NODO A] Manual Switch: Segnale 2 Medio (Max 70Hz) -> Basso Risparmio Energetico");
            } else if (inChar == '3') {
                current_signal_b1 = 3;
                Serial.println("[NODO A] Manual Switch: Segnale 3 Veloce (Max 90Hz) -> Nessun Risparmio");
            }
        }
        // Riposa per non pesare sulla CPU
        vTaskDelay(pdMS_TO_TICKS(100)); 
    }
}

void vTaskSignalBonus1(void *pvParameters) {
    // Appena si avvia il Bonus 1, lanciamo sul Core 0 il task in ascolto sulla seriale
    xTaskCreatePinnedToCore(vTaskSerialListenerB1, "SerialListenB1", 2048, NULL, 1, NULL, 0);

    const TickType_t xFrequency = pdMS_TO_TICKS(1); 
    TickType_t xLastWakeTime = xTaskGetTickCount();
    
    Serial.println("[NODO A] Bonus 1 Avviato! Digita 1, 2 o 3 nel Serial Monitor per cambiare onda.");

    while (1) {
        float t = (float)micros() / 1000000.0f;
        float val = 0.0;

        // Genera il segnale in base al tasto premuto (niente più timer di 10 secondi!)
        if (current_signal_b1 == 1) {        
            // Lento (Max 5Hz)
            val = 2.0 * sin(2.0 * PI * 3.0 * t) + 4.0 * sin(2.0 * PI * 5.0 * t);
        } else if (current_signal_b1 == 2) { 
            // Medio (Max 70Hz)
            val = 5.0 * sin(2.0 * PI * 40.0 * t) + 2.0 * sin(2.0 * PI * 70.0 * t);
        } else if (current_signal_b1 == 3) { 
            // Veloce (Max 90Hz)
            val = 3.0 * sin(2.0 * PI * 10.0 * t) + 3.0 * sin(2.0 * PI * 90.0 * t);
        }

        dacWrite(DAC_PIN, mapToDAC_bonus1(val));
        
        // Aspetta esattamente 1 millisecondo
        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
}
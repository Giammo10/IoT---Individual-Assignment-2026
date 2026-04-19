#include "signals.h"

const float MAX_AMP_B1 = 10.0;

uint8_t mapToDAC_bonus1(float signal_value) {
    if (signal_value > MAX_AMP_B1) signal_value = MAX_AMP_B1;
    if (signal_value < -MAX_AMP_B1) signal_value = -MAX_AMP_B1;
    float normalized = (signal_value + MAX_AMP_B1) / (2.0 * MAX_AMP_B1);
    return (uint8_t)(normalized * 255.0);
}

void vTaskSignalBonus1(void *pvParameters) {
    const TickType_t xFrequency = pdMS_TO_TICKS(1); 
    TickType_t xLastWakeTime = xTaskGetTickCount();
    
    int current_signal = 1;
    unsigned long last_switch = millis();

    while (1) {
        float t = (float)micros() / 1000000.0f;
        float val = 0.0;

        // Switch automatico ogni 10 secondi
        if (millis() - last_switch > 10000) {
            current_signal++;
            if (current_signal > 3) current_signal = 1;
            last_switch = millis();
            Serial.printf("[NODO A] Passaggio al Segnale Tipo %d\n", current_signal);
        }

        if (current_signal == 1) {        // Lento (3Hz + 5Hz)
            val = 2.0 * sin(2.0 * PI * 3.0 * t) + 4.0 * sin(2.0 * PI * 5.0 * t);
        } else if (current_signal == 2) { // Medio (40Hz + 70Hz)
            val = 5.0 * sin(2.0 * PI * 40.0 * t) + 2.0 * sin(2.0 * PI * 70.0 * t);
        } else {                          // Veloce (10Hz + 90Hz)
            val = 3.0 * sin(2.0 * PI * 10.0 * t) + 3.0 * sin(2.0 * PI * 90.0 * t);
        }

        dacWrite(DAC_PIN, mapToDAC_bonus1(val));
        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
}
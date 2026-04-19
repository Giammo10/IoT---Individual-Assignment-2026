#include "signals.h"

const float F1 = 3.0; // Hz
const float F2 = 5.0; // Hz
const float MAX_AMP_DEF = 7.0;

uint8_t mapToDAC_default(float signal_value) {
    if (signal_value > MAX_AMP_DEF) signal_value = MAX_AMP_DEF;
    if (signal_value < -MAX_AMP_DEF) signal_value = -MAX_AMP_DEF;
    float normalized = (signal_value + MAX_AMP_DEF) / (2.0 * MAX_AMP_DEF);
    return (uint8_t)(normalized * 255.0);
}

void vTaskSignalDefault(void *pvParameters) {
    const TickType_t xFrequency = pdMS_TO_TICKS(1); // 1000 Hz
    TickType_t xLastWakeTime = xTaskGetTickCount();

    while (1) {
        float t = (float)micros() / 1000000.0f;
        float current_signal = 2.0 * sin(2.0 * PI * F1 * t) + 4.0 * sin(2.0 * PI * F2 * t);
        
        dacWrite(DAC_PIN, mapToDAC_default(current_signal));
        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
}
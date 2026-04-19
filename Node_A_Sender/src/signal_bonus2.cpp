#include "signals.h"

const float F1_B2 = 3.0; 
const float F2_B2 = 5.0; 
const float SIGMA_NOISE = 0.2;
const float SPIKE_PROBABILITY = 0.02; 
const float MAX_AMP_B2 = 25.0;

float generateGaussianNoise(float sigma) {
    float u1 = (float)rand() / RAND_MAX;
    float u2 = (float)rand() / RAND_MAX;
    if (u1 <= 0.0001f) u1 = 0.0001f;
    float z0 = sqrt(-2.0 * log(u1)) * cos(2.0 * PI * u2);
    return z0 * sigma;
}

uint8_t mapToDAC_bonus2(float signal_value) {
    if (signal_value > MAX_AMP_B2) signal_value = MAX_AMP_B2;
    if (signal_value < -MAX_AMP_B2) signal_value = -MAX_AMP_B2;
    float normalized = (signal_value + MAX_AMP_B2) / (2.0 * MAX_AMP_B2);
    return (uint8_t)(normalized * 255.0);
}

void vTaskSignalBonus2(void *pvParameters) {
    const TickType_t xFrequency = pdMS_TO_TICKS(1); 
    TickType_t xLastWakeTime = xTaskGetTickCount();

    while (1) {
        float t = (float)micros() / 1000000.0f;
        float val = 2.0 * sin(2.0 * PI * F1_B2 * t) + 4.0 * sin(2.0 * PI * F2_B2 * t);

        float noise = generateGaussianNoise(SIGMA_NOISE);
        float anomaly = 0.0;

        if (((float)rand() / RAND_MAX) < SPIKE_PROBABILITY) {
            float magnitude = 5.0 + ((float)rand() / RAND_MAX) * 10.0;
            if (rand() % 2 == 0) magnitude = -magnitude;
            anomaly = magnitude;
        }
        
        val += (noise + anomaly);

        dacWrite(DAC_PIN, mapToDAC_bonus2(val));
        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
}
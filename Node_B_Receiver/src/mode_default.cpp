#include <Arduino.h>
#include "modes.h"
#include "services.h"
#include "network.h"

#define ADC_PIN 7

// 🎛️ SWITCH PER FILTRO HAMPEL NEL FLUSSO LIVE
const bool ENABLE_HAMPEL_LIVE = false; 

const unsigned long WINDOW_MS = 5000; 
const uint16_t SAMPLES = 1024;

double sampling_freq_live = 200.0; 
double vReal_live[SAMPLES];
double vImag_live[SAMPLES];
int fft_index_live = 0;
bool is_adaptive_done_live = false;

void vTaskCoreSystem(void *pvParameters) {
    unsigned long windowStartTime = millis(); 
    double runningSum = 0;
    int countSamples = 0;

    analogReadResolution(12);

    while (1) {
        TickType_t xLastWakeTime = xTaskGetTickCount();
        TickType_t xFreqTicks = pdMS_TO_TICKS(1000.0 / sampling_freq_live);

        double val = analogRead(ADC_PIN);

        if (ENABLE_HAMPEL_LIVE) {
            val = applyHampel(val);
        }

        runningSum += val;   
        countSamples++;      

        // Chiusura Tumbling Window (Ogni 5s)
        if (millis() - windowStartTime >= WINDOW_MS) {
            double average = runningSum / countSamples; 
            
            Serial.println("\n--- TUMBLING WINDOW AGGREGATION ---");
            Serial.printf("Duration: %lu ms | Samples: %d\n", WINDOW_MS, countSamples);
            Serial.printf("Average: %.2f | Freq: %.2f Hz\n", average, sampling_freq_live);
            Serial.println("-----------------------------------");
            sendDataMQTT(average);
            //sendDataLoRa(average); //DA DECOMMENTARE SE SI VUOLE ANCHE L'INVIO LORA
            

            runningSum = 0;
            countSamples = 0;
            windowStartTime = millis(); 
        }

        // Adaptive Sampling (Una volta sola per trovare F_Max)
        if (!is_adaptive_done_live) {
            vReal_live[fft_index_live] = val;
            vImag_live[fft_index_live] = 0.0;
            fft_index_live++;

            if (fft_index_live >= SAMPLES) {
                double f_max = getFMax(vReal_live, vImag_live, SAMPLES, sampling_freq_live);
                sampling_freq_live = (f_max * 2.0) + 5.0; 
                is_adaptive_done_live = true;
                
                Serial.printf("\n>>> ADAPTIVE SAMPLING CALCOLATO <<<\n");
                Serial.printf("F_Max: %.2f Hz -> Nuova freq: %.2f Hz\n\n", f_max, sampling_freq_live);
            }
        }

        vTaskDelayUntil(&xLastWakeTime, xFreqTicks);
    }
}

void startModeDefault() {
    xTaskCreatePinnedToCore(vTaskCoreSystem, "CoreTask", 8192, NULL, 2, NULL, 1);
}
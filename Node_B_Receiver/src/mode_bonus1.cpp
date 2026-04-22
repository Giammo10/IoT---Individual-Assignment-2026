#include <Arduino.h>
#include "modes.h"
#include "services.h"

#define ADC_PIN 7 // Pin di input dal Nodo A
const uint16_t SAMPLES_B1 = 512; 

double vReal_b1[SAMPLES_B1];
double vImag_b1[SAMPLES_B1];

void vTaskBonus1(void *pvParameters) {
    analogReadResolution(12);
    
    while (1) {
        // --- RESET ESPLORATIVO ---
        // Ogni nuova analisi parte da 200Hz. Questo è CRUCIALE: 
        // se restassimo a 20Hz, non potremmo mai accorgerci del segnale a 90Hz!
        double current_sampling_freq = 200.0;
        
        uint32_t delay_ms = floor(1000.0 / current_sampling_freq);
        TickType_t xFreqTicks = pdMS_TO_TICKS(delay_ms);
        TickType_t xLastWakeTime = xTaskGetTickCount();

        // 1. Acquisizione a 200Hz (Oversampling di controllo)
        for (int i = 0; i < SAMPLES_B1; i++) {
            vReal_b1[i] = analogRead(ADC_PIN);
            vImag_b1[i] = 0.0;
            vTaskDelayUntil(&xLastWakeTime, xFreqTicks);
        }

        // 2. Calcolo FFT con la nuova logica "Dinamica"
        double f_max = getFMax(vReal_b1, vImag_b1, SAMPLES_B1, current_sampling_freq);
        
        // 3. Calcolo Frequenza Adattiva Ideale (Nyquist * 2 + Margine)
        double f_adaptive = (f_max * 2.0) + 5.0; 
        
        // Limiti hardware
        if (f_adaptive > 200.0) f_adaptive = 200.0;
        if (f_adaptive < 10.0) f_adaptive = 10.0;

        // 4. Calcolo Risparmio
        double savings = ((200.0 - f_adaptive) / 200.0) * 100.0;

        // 5. Output formattato per Better Serial Plotter e Debug
        Serial.printf("F_Max_Rilevata:%.2f, Freq_Ottimale:%.2f, Risparmio_Energia:%.1f%%\n", 
                      f_max, f_adaptive, savings);

        // Aspetta un secondo tra un benchmark e l'altro
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void startModeBonus1() {
    xTaskCreatePinnedToCore(vTaskBonus1, "Bonus1Task", 8192, NULL, 2, NULL, 1);
}
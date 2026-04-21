#include <Arduino.h>
#include "modes.h"
#include "services.h"

static const uint16_t SAMPLES_B1 = 512; // 512 è un ottimo bilanciamento per la FFT
static const double BASE_FREQ_B1 = 200.0;
static double current_freq = 200.0;     // Parte da 200 Hz
static double vReal_b1[SAMPLES_B1];
static double vImag_b1[SAMPLES_B1];

// Usa il pin dove hai collegato fisicamente il cavo dal DAC del Nodo A
#define ADC_PIN 34 

void vTaskBonus1(void *pvParameters) {
    Serial.println("\n--- AVVIO BENCHMARK ADAPTIVE SAMPLING REALE ---");
    Serial.println("In attesa dei cambi di segnale dal Nodo A...");
    delay(2000);

    while(1) {
        unsigned long start_window = millis();
        int delay_us = 1000000 / current_freq; // Microsecondi tra un campione e l'altro

        // 1. Acquisizione FISICA reale dal pin
        for (int i = 0; i < SAMPLES_B1; i++) {
            vReal_b1[i] = analogRead(ADC_PIN);
            vImag_b1[i] = 0.0;
            delayMicroseconds(delay_us);
        }

        // 2. Analisi Frequenza tramite FFT
        double f_max = getFMax(vReal_b1, vImag_b1, SAMPLES_B1, current_freq);
        
        // 3. Calcolo Adaptive Sampling (Nyquist * 2 + Margine di sicurezza)
        double f_adaptive = (f_max * 2.0) + 5.0; 
        
        // Protezioni sui limiti
        if (f_adaptive > BASE_FREQ_B1) f_adaptive = BASE_FREQ_B1;
        if (f_adaptive < 10.0) f_adaptive = 10.0; // Non scendiamo sotto i 10 Hz

        // 4. Metriche di Performance per il Benchmark
        double energy_savings_pct = ((BASE_FREQ_B1 - f_adaptive) / BASE_FREQ_B1) * 100.0;

        Serial.printf("\n==================================================\n");
        Serial.printf("[BENCHMARK] Finestra completata in %lu ms\n", millis() - start_window);
        Serial.printf("- Frequenza di campionamento usata : %.2f Hz\n", current_freq);
        Serial.printf("- Frequenza Massima trovata (F_Max): %.2f Hz\n", f_max);
        Serial.printf("- Prossima Frequenza Adaptive      : %.2f Hz\n", f_adaptive);
        Serial.printf("-> Rispamio Energetico/CPU Stimato : %.1f%%\n", energy_savings_pct);
        Serial.printf("==================================================\n");

        // Applica la nuova frequenza per la prossima finestra!
        current_freq = f_adaptive;
    }
}

void startModeBonus1() {
    xTaskCreatePinnedToCore(vTaskBonus1, "Bonus1Task", 8192, NULL, 2, NULL, 1);
}
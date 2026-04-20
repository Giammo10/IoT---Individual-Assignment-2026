#include <Arduino.h>
#include "modes.h"
#include "services.h"

// Usiamo "static" per isolare queste variabili in questo file
static const uint16_t SAMPLES_B1 = 1024;
static const double BASE_FREQ_B1 = 200.0;
static double vReal_b1[SAMPLES_B1];
static double vImag_b1[SAMPLES_B1];

static void evaluatePerformance(int signal_type, String signal_name) {
    // Generazione segnali sintetici per il benchmark
    for (int i = 0; i < SAMPLES_B1; i++) {
        double t = (double)i / BASE_FREQ_B1;
        vImag_b1[i] = 0.0;
        
        if (signal_type == 1) {
            vReal_b1[i] = 2.0 * sin(2.0 * PI * 3.0 * t) + 4.0 * sin(2.0 * PI * 5.0 * t);
        } else if (signal_type == 2) {
            vReal_b1[i] = 5.0 * sin(2.0 * PI * 40.0 * t) + 2.0 * sin(2.0 * PI * 70.0 * t);
        } else {
            vReal_b1[i] = 3.0 * sin(2.0 * PI * 10.0 * t) + 3.0 * sin(2.0 * PI * 90.0 * t);
        }
    }

    double f_max = getFMax(vReal_b1, vImag_b1, SAMPLES_B1, BASE_FREQ_B1);
    double f_adaptive = (f_max * 2.0) + 5.0;
    if (f_adaptive > BASE_FREQ_B1) f_adaptive = BASE_FREQ_B1;

    double energy_savings_pct = ((BASE_FREQ_B1 - f_adaptive) / BASE_FREQ_B1) * 100.0;

    Serial.printf("\n==================================================\n");
    Serial.printf("TEST SEGNALE %d: %s\n", signal_type, signal_name.c_str());
    Serial.printf("--------------------------------------------------\n");
    Serial.printf("- Frequenza Massima (f_max)    : %.2f Hz\n", f_max);
    Serial.printf("- Freq. Adaptive Calcolata     : %.2f Hz\n", f_adaptive);
    Serial.printf("-> Riduzione carico CPU (ADC)  : %.1f%%\n", energy_savings_pct);
    Serial.printf("==================================================\n");
}

void vTaskBonus1(void *pvParameters) {
    Serial.println("\nINIZIO BENCHMARK SUI 3 SEGNALI DI INPUT");
    delay(2000);
    evaluatePerformance(1, "S(t) Lento (3Hz + 5Hz)");
    delay(2000);
    evaluatePerformance(2, "S(t) Medio-Veloce (40Hz + 70Hz)");
    delay(2000);
    evaluatePerformance(3, "S(t) Critico (10Hz + 90Hz)");
    
    Serial.println("\n--- BENCHMARK CONCLUSO ---");
    vTaskDelete(NULL);
}

void startModeBonus1() {
    xTaskCreatePinnedToCore(vTaskBonus1, "Bonus1Task", 8192, NULL, 2, NULL, 1);
}
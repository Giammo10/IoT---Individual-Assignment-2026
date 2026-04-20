#include <Arduino.h>
#include "modes.h"
#include "services.h"

static const int SAMPLES_B2 = 1000;
static const int WINDOW_B2 = 7;

static double noisy_signal[SAMPLES_B2];
static bool is_anomaly[SAMPLES_B2];

static double randomGaussian(double mean, double stddev) {
    double u1 = (double)random(1, 10000) / 10000.0;
    double u2 = (double)random(1, 10000) / 10000.0;
    double randStdNormal = sqrt(-2.0 * log(u1)) * cos(2.0 * PI * u2);
    return mean + stddev * randStdNormal;
}

static void runBenchmarkFilters(double p) {
    int total_anomalies = 0;
    int total_clean = 0;

    // Generazione Segnale e Anomalie
    for (int i = 0; i < SAMPLES_B2; i++) {
        double t = (double)i / 200.0;
        double clean = 2.0 * sin(2.0 * PI * 3.0 * t) + 4.0 * sin(2.0 * PI * 5.0 * t);
        noisy_signal[i] = clean + randomGaussian(0.0, 0.2);
        is_anomaly[i] = false;

        if ((double)random(0, 100) / 100.0 < p) {
            double spike = random(500, 1500) / 100.0; 
            if (random(0, 2) == 0) spike = -spike;   
            noisy_signal[i] += spike;
            is_anomaly[i] = true;
            total_anomalies++;
        } else {
            total_clean++;
        }
    }

    // Test Z-SCORE
    int z_tp = 0, z_fp = 0;
    std::vector<double> z_win;
    unsigned long z_start = micros();
    for (int i = 0; i < SAMPLES_B2; i++) {
        z_win.push_back(noisy_signal[i]);
        if (z_win.size() > WINDOW_B2) z_win.erase(z_win.begin());
        if (z_win.size() == WINDOW_B2) {
            bool flagged = isZScoreOutlier(z_win, noisy_signal[i], 3.0);
            if (flagged && is_anomaly[i]) z_tp++;
            if (flagged && !is_anomaly[i]) z_fp++;
        }
    }
    unsigned long z_dur = micros() - z_start;

    // Test HAMPEL
    int h_tp = 0, h_fp = 0;
    std::vector<double> h_win;
    unsigned long h_start = micros();
    for (int i = 0; i < SAMPLES_B2; i++) {
        h_win.push_back(noisy_signal[i]);
        if (h_win.size() > WINDOW_B2) h_win.erase(h_win.begin());
        if (h_win.size() == WINDOW_B2) {
            bool flagged = isHampelOutlier(h_win, noisy_signal[i], 3.0);
            if (flagged && is_anomaly[i]) h_tp++;
            if (flagged && !is_anomaly[i]) h_fp++;
        }
    }
    unsigned long h_dur = micros() - h_start;

    Serial.printf("\n=== BENCHMARK CON ANOMALY RATE %.0f%% ===\n", p * 100);
    Serial.printf("Z-SCORE -> TPR: %.1f%% | FPR: %.1f%% | Tempo: %lu us\n", 
        (total_anomalies>0 ? (double)z_tp/total_anomalies*100 : 0), (double)z_fp/total_clean*100, z_dur);
    Serial.printf("HAMPEL  -> TPR: %.1f%% | FPR: %.1f%% | Tempo: %lu us\n", 
        (total_anomalies>0 ? (double)h_tp/total_anomalies*100 : 0), (double)h_fp/total_clean*100, h_dur);
}

void vTaskBonus2(void *pvParameters) {
    Serial.println("\nINIZIO TEST SUITE: Z-SCORE vs HAMPEL");
    randomSeed(analogRead(0));

    runBenchmarkFilters(0.01); // 1%
    runBenchmarkFilters(0.05); // 5%
    runBenchmarkFilters(0.10); // 10%

    Serial.println("\n--- BENCHMARK CONCLUSO ---");
    vTaskDelete(NULL);
}

void startModeBonus2() {
    xTaskCreatePinnedToCore(vTaskBonus2, "Bonus2Task", 8192, NULL, 2, NULL, 1);
}
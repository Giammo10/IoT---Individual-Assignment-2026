#include <Arduino.h>
#include "arduinoFFT.h"
#include <vector>
#include <algorithm>

// ==========================================
// SWITCH PER LE OTTIMIZZAZIONI AVANZATE (Bonus)
// ==========================================
const bool ENABLE_BONUS_HAMPEL = false; // Metti a 'true' per pulire gli outlier

// ==========================================
// CONFIGURAZIONE HARDWARE E PARAMETRI BASE
// ==========================================
#define ADC_PIN 7

double sampling_freq = 200.0; // Frequenza iniziale veloce

// --- PARAMETRI TUMBLING WINDOW (AGGREGAZIONE) ---
const unsigned long WINDOW_MS = 5000; // Finestra fissa a 5 secondi
unsigned long windowStartTime = 0;
double runningSum = 0;
int countSamples = 0;

// --- PARAMETRI FFT E ADAPTIVE SAMPLING (REQUISITO CORE) ---
const uint16_t SAMPLES = 1024;
double vReal[SAMPLES];
double vImag[SAMPLES];
int fft_index = 0;
bool is_adaptive_done = false;
arduinoFFT FFT = arduinoFFT(vReal, vImag, SAMPLES, sampling_freq);

// --- PARAMETRI HAMPEL (Usati solo se BONUS_HAMPEL è true) ---
const int HAMPEL_WINDOW = 7;
std::vector<double> h_buffer;

// ==========================================
// FUNZIONE FILTRO HAMPEL (BONUS)
// ==========================================
double applyHampel(double val) {
    h_buffer.push_back(val);
    if (h_buffer.size() < HAMPEL_WINDOW) return val;
    if (h_buffer.size() > HAMPEL_WINDOW) h_buffer.erase(h_buffer.begin());
    std::vector<double> sorted = h_buffer;
    std::sort(sorted.begin(), sorted.end());
    double median = sorted[HAMPEL_WINDOW / 2];
    std::vector<double> diffs;
    for (double x : h_buffer) diffs.push_back(std::abs(x - median));
    std::sort(diffs.begin(), diffs.end());
    double mad = diffs[HAMPEL_WINDOW / 2];
    double sigma = 1.4826 * mad;
    if (std::abs(val - median) > 3.0 * sigma && sigma > 0) return median;
    return val;
}

// ==========================================
// CALCOLO FFT
// ==========================================
double getFMax() {
    FFT.Windowing(FFT_WIN_TYP_HAMMING, FFT_FORWARD);
    FFT.Compute(FFT_FORWARD);
    FFT.ComplexToMagnitude();
    double max_m = 0; int max_i = 0;
    for (int i = 2; i < (SAMPLES / 2); i++) {
        if (vReal[i] > max_m) { max_m = vReal[i]; max_i = i; }
    }
    return (max_i * sampling_freq) / SAMPLES;
}

// ==========================================
// TASK PRINCIPALE FREERTOS
// ==========================================
void vTaskProcessing(void *pvParameters) {
    windowStartTime = millis(); 

    while (1) {
        TickType_t xLastWakeTime = xTaskGetTickCount();
        TickType_t xFreqTicks = pdMS_TO_TICKS(1000.0 / sampling_freq);

        // 1. ACQUISIZIONE
        double val = analogRead(ADC_PIN);

        // 2. FILTRAGGIO (Se lo switch è attivo)
        if (ENABLE_BONUS_HAMPEL) {
            val = applyHampel(val);
        }

        // 3. AGGREGAZIONE: TUMBLING WINDOW (5 secondi)
        runningSum += val;   
        countSamples++;      

        if (millis() - windowStartTime >= WINDOW_MS) {
            double average = runningSum / countSamples; 
            
            Serial.println("\n--- TUMBLING WINDOW AGGREGATION ---");
            Serial.printf("Duration: %lu ms | Samples collected: %d\n", WINDOW_MS, countSamples);
            Serial.printf("Calculated Average: %.2f | Current Freq: %.2f Hz\n", average, sampling_freq);
            Serial.println("-----------------------------------");

            runningSum = 0;
            countSamples = 0;
            windowStartTime = millis(); 
        }

        // 4. ADAPTIVE SAMPLING (Eseguito sempre, una sola volta all'avvio)
        if (!is_adaptive_done) {
            vReal[fft_index] = val;
            vImag[fft_index] = 0.0;
            fft_index++;

            // Quando abbiamo raccolto i primi 1024 campioni, calcoliamo Nyquist
            if (fft_index >= SAMPLES) {
                double f_max = getFMax();
                sampling_freq = (f_max * 2.0) + 5.0; // Nuovo metronomo
                is_adaptive_done = true;
                
                Serial.printf("\n>>> ADAPTIVE SAMPLING TRIGGERED <<<\n");
                Serial.printf(">>> F_Max detected: %.2f Hz\n", f_max);
                Serial.printf(">>> Sampling Frequency updated to %.2f Hz\n\n", sampling_freq);
            }
        }

        // Riposo fino al prossimo campione
        vTaskDelayUntil(&xLastWakeTime, xFreqTicks);
    }
}

void setup() {
    Serial.begin(115200);
    delay(30000);
    analogReadResolution(12);
    
    Serial.println("=== NODO B AVVIATO ===");
    Serial.printf("Hampel Filter: %s\n", ENABLE_BONUS_HAMPEL ? "ON" : "OFF");
    Serial.println("=======================");

    xTaskCreatePinnedToCore(vTaskProcessing, "ProcTask", 8192, NULL, 2, NULL, 1);
}

void loop() { vTaskDelete(NULL); }
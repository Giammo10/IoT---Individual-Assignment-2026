#include <Arduino.h>
#include "modes.h"
#include "network.h"

// ==========================================
// 🎛️ ORCHESTRATORE NODO B - SCEGLI IL MODO
// 1 = MODE DEFAULT  (Acquisizione ADC, Hampel opzionale, Tumbling Window, FFT Adaptive)
// 2 = MODE BONUS 1  (Benchmark impatto energetico su 3 segnali diversi)
// 3 = MODE BONUS 2  (Benchmark TPR/FPR tra Z-Score e Hampel su anomalie)
// ==========================================
#define RUN_MODE 1 

void setup() {
    Serial.begin(115200);
    delay(3000); 
    
    Serial.println("=========================================");
    Serial.println("AVVIO NODO B: RICEVITORE E CERVELLO (Heltec)");

    // Inizializzazione Rete 
    initWiFiMQTT();
    
    //initLoRa(); //DA DECOMMENTARE SE SI VUOLE ANCHE L'INIZIALIZZAZIONE LORA

    if (RUN_MODE == 1) {
        Serial.println("-> Avvio MODALITA' 1: Core System (Adaptive Sampling & Tumbling Window)");
        startModeDefault();
    } 
    else if (RUN_MODE == 2) {
        Serial.println("-> Avvio MODALITA' 2: Benchmark Energetico (Bonus 1)");
        startModeBonus1();
    } 
    else if (RUN_MODE == 3) {
        Serial.println("-> Avvio MODALITA' 3: Benchmark Filtri Anomalie (Bonus 2)");
        startModeBonus2();
    }
    Serial.println("=========================================");
}

void loop() {
    // In un sistema FreeRTOS puro, il loop di base si elimina
    vTaskDelete(NULL); 
}
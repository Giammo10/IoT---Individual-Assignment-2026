#include "network.h"
#include <RadioLib.h>

// --- PINOUT SPECIFICO PER HELTEC V3 (Chip SX1262) ---
#define NSS_PIN   8
#define DIO1_PIN  14
#define NRST_PIN  12
#define BUSY_PIN  13

SX1262 radio = new Module(NSS_PIN, DIO1_PIN, NRST_PIN, BUSY_PIN);
LoRaWANNode node(&radio, &EU868);

// ==========================================
// 🔑 NUOVE CREDENZIALI TTN (Identità Pulita)
// ==========================================
uint64_t joinEUI = 0x1709197017091970;
uint64_t devEUI  = 0x70B3D57ED007709B;

uint8_t appKey[]  = { 0x94, 0x60, 0x6A, 0xA5, 0x9B, 0x40, 0x27, 0x26, 
                      0xF2, 0x0D, 0xE9, 0x05, 0x69, 0x07, 0x17, 0x90 };

bool isLoRaConnected = false;

// ==========================================
// INIZIALIZZAZIONE LORA
// ==========================================
void initLoRa() {
    Serial.print("[LORA] Inizializzazione radio SX1262... ");
    int state = radio.begin();
    if (state != RADIOLIB_ERR_NONE) {
        Serial.printf("Fallita! (%d)\n", state);
        return;
    }
    Serial.println("OK!");

    node.beginOTAA(joinEUI, devEUI, appKey, appKey);

    // --- CICLO DI RE-TRY ---
    int tentativi = 0;
    while (tentativi < 10) { 
        tentativi++;
        Serial.printf("[LORA] Tentativo Join #%d... ", tentativi);
        
        state = node.activateOTAA();

        if (state == RADIOLIB_ERR_NONE) {
            Serial.println("🟢 JOIN COMPLETATO!");
            isLoRaConnected = true;
            return; 
        } else {
            Serial.printf("FALLITO (%d). Riprovo tra 5 secondi...\n", state);
            delay(5000);
        }
    }
    
    Serial.println("[LORA] 🔴 Impossibile connettersi dopo 10 tentativi. Procedo senza LoRa.");
    isLoRaConnected = false;
}

// ==========================================
// INVIO DATI LORA
// ==========================================
void sendDataLoRa(double average_value) {
    if (!isLoRaConnected) return; 

    String payload = String(average_value, 2);
    Serial.printf("\n[LORA TX] Invio payload: %s ... ", payload.c_str());
    
    unsigned long start_lora_tx = micros();
    // Invio sulla porta 1
    int state = node.sendReceive((uint8_t*)payload.c_str(), payload.length(), 1);
    unsigned long lora_tx_time = micros() - start_lora_tx;

    if (state == RADIOLIB_ERR_NONE) {
        Serial.printf("OK! (Tempo: %.2f ms)\n", (float)lora_tx_time / 1000.0);
    } else {
        Serial.printf("ERRORE (%d)\n", state);
    }
}
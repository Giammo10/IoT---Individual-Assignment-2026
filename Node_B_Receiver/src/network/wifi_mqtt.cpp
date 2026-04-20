#include "network.h"
#include <WiFi.h>
#include <PubSubClient.h>

// --- I TUOI DATI ---
const char* ssid = "Room5";
const char* password = "Wonder234!!";
const char* mqtt_server = "100.100.100.28"; // <-- L'IP del tuo Mac
// -------------------

WiFiClient espClient;
PubSubClient client(espClient);

void initWiFiMQTT() {
    Serial.printf("\n[WIFI] Connessione a %s...", ssid);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.printf("\n[WIFI] Connesso! IP ESP32: %s\n", WiFi.localIP().toString().c_str());
    client.setServer(mqtt_server, 1883);
}

void sendDataMQTT(double average_value) {
    if (!client.connected()) {
        client.connect("Heltec_NodeB");
    }
    
    // 1. Prepariamo il payload
    String payload = String(average_value, 2);
    
    // 2. Misuriamo i BYTE (Data Volume)
    int payload_bytes = payload.length(); 

    // 3. Misuriamo il tempo di rete (Network Latency)
    unsigned long start_tx = micros();
    client.publish("iot/assignment/nodeB/average", payload.c_str());
    unsigned long tx_latency_us = micros() - start_tx;

    // 4. Stampa dei risultati per il Report
    Serial.printf("[MQTT STATS] Payload: %s | Volume: %d Bytes | TX Latency: %.2f ms\n", 
                  payload.c_str(), payload_bytes, (float)tx_latency_us / 1000.0);
    
    client.loop(); 
}

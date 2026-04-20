#ifndef NETWORK_H
#define NETWORK_H

// Funzioni WiFi e MQTT
void initWiFiMQTT();
void sendDataMQTT(double average_value);

// Funzioni LoRaWAN
void initLoRa();
void sendDataLoRa(double average_value);

#endif
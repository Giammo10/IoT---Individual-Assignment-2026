#ifndef SIGNALS_H
#define SIGNALS_H

#include <Arduino.h>

// Pin fisico per il DAC
#define DAC_PIN 25

// Dichiarazione dei 3 Task di generazione segnale
void vTaskSignalDefault(void *pvParameters);
void vTaskSignalBonus1(void *pvParameters);
void vTaskSignalBonus2(void *pvParameters);

#endif
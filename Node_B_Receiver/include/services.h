#ifndef SERVICES_H
#define SERVICES_H

#include <Arduino.h>
#include <vector>

// Funzioni Matematiche e FFT
double getFMax(double* vReal, double* vImag, uint16_t samples, double sampling_freq);

// Funzioni di Filtraggio
double applyHampel(double val);
bool isZScoreOutlier(const std::vector<double>& window, double current_val, double threshold = 3.0);
bool isHampelOutlier(const std::vector<double>& window, double current_val, double threshold = 3.0);

#endif
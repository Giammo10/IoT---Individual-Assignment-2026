#include "services.h"
#include "arduinoFFT.h"

double getFMax(double* vReal, double* vImag, uint16_t samples, double sampling_freq) {
    // Creiamo un'istanza locale della FFT per evitare conflitti globali
    arduinoFFT FFT = arduinoFFT(vReal, vImag, samples, sampling_freq);
    
    FFT.Windowing(FFT_WIN_TYP_HAMMING, FFT_FORWARD);
    FFT.Compute(FFT_FORWARD);
    FFT.ComplexToMagnitude();
    
    double max_m = 0; 
    int max_i = 0;
    
    // Partiamo da i=2 per ignorare la componente DC (corrente continua)
    for (int i = 2; i < (samples / 2); i++) {
        if (vReal[i] > max_m) { 
            max_m = vReal[i]; 
            max_i = i; 
        }
    }
    return (max_i * sampling_freq) / samples;
}
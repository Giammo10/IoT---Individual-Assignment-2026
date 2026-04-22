#include "services.h"
#include "arduinoFFT.h"

double getFMax(double* vReal, double* vImag, uint16_t samples, double sampling_freq) {
    arduinoFFT FFT = arduinoFFT(vReal, vImag, samples, sampling_freq);
    
    // Esecuzione algoritmo FFT:
    // 1. Applichiamo una finestra di Hamming per mitigare gli artefatti ai bordi
    // 2. Calcoliamo la trasformata di Fourier per passare nel dominio delle frequenze
    // 3. Convertiamo i risultati complessi in grandezze assolute (magnitudo)
    FFT.Windowing(FFT_WIN_TYP_HAMMING, FFT_FORWARD);
    FFT.Compute(FFT_FORWARD);
    FFT.ComplexToMagnitude();
    
    double max_m = 0; 
    int max_i = 0;
    
    // Ricerca della componente a maggior energia:
    // Partiamo da i=2 per ignorare volutamente la componente continua (DC, 0Hz) 
    // e i disturbi fisiologici a bassa frequenza tipici del rumore di fondo.
    for (int i = 2; i < (samples / 2); i++) {
        if (vReal[i] > max_m) { 
            max_m = vReal[i]; 
            max_i = i; 
        }
    }
    
    // Ritorniamo la frequenza (in Hz) convertendo l'indice del massimo picco trovato
    return (max_i * sampling_freq) / samples;
}
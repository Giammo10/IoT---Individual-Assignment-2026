#include "services.h"
#include "arduinoFFT.h"

double getFMax(double* vReal, double* vImag, uint16_t samples, double sampling_freq) {
    arduinoFFT FFT = arduinoFFT(vReal, vImag, samples, sampling_freq);
    
    // Fase 1: Calcolo FFT e Trasformazione dello Spettro
    // Applichiamo la finestra di Hamming per mitigare gli artefatti e processiamo il segnale 
    // per ottenere lo spettro assoluto delle ampiezze (magnitudo).
    FFT.Windowing(FFT_WIN_TYP_HAMMING, FFT_FORWARD);
    FFT.Compute(FFT_FORWARD);
    FFT.ComplexToMagnitude();
    
    double global_max_mag = 0; 
    int final_max_i = 0;

    // Fase 2: Determinazione della soglia di significatività
    // Troviamo innanzitutto il picco di potenza dominante escludendo la componente DC (partendo da i=2).
    // Questo ci eviterà di misurare il rumore bianco, ancorandoci alla forza dell'onda portante.
    for (int i = 2; i < (samples / 2); i++) {
        if (vReal[i] > global_max_mag) { 
            global_max_mag = vReal[i]; 
        }
    }
    
    // Impostiamo una "Dynamic Threshold" al 15% del picco dominante appena scovato.
    // Facendo così saremo in grado di tracciare le frequenze più alte o spurie 
    // anche se possiedono un'energia minore della fondamentale, a patto che emergano dal rumore di fondo.
    double dynamic_threshold = global_max_mag * 0.15;

    // Fase 3: Estrazione della massima frequenza innescata
    // Scorriamo tutto lo spettro utile. Ogni frequenza il cui segnale oltrepassa la nostra soglia
    // sovrascrive l'indice. Di conseguenza, a fine ciclo 'final_max_i' punterà inevitabilmente 
    // alla frequenza più alta in assoluto avvistata sul segnale.
    for (int i = 2; i < (samples / 2); i++) {
        if (vReal[i] > dynamic_threshold) { 
            final_max_i = i;
        }
    }
    
    // Condizione di "fallback" nel caso il segnale fosse vuoto o troppo piatto qualitativamente.
    if (final_max_i == 0) return 5.0;

    // Riconversione in Hz applicando la formula classica dell'Indice x Sampling e la sua risoluzione.
    return (final_max_i * sampling_freq) / samples;
}
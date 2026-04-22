#include "services.h"
#include <algorithm>

const int HAMPEL_WINDOW = 7;
std::vector<double> h_buffer_live;

double applyHampel(double val) {
    // Gestione della finestra mobile: implementiamo un buffer circolare 
    // a dimensione fissa (HAMPEL_WINDOW) per mantenere gli ultimi campioni analizzati.
    h_buffer_live.push_back(val);
    if (h_buffer_live.size() < HAMPEL_WINDOW) return val;
    if (h_buffer_live.size() > HAMPEL_WINDOW) h_buffer_live.erase(h_buffer_live.begin());
    
    // 1. Calcolo della mediana
    // Si usa una copia temporanea ordinata per non distruggere l'ordinamento spaziale.
    std::vector<double> sorted = h_buffer_live;
    std::sort(sorted.begin(), sorted.end());
    double median = sorted[HAMPEL_WINDOW / 2];
    
    // 2. Calcolo del MAD (Median Absolute Deviation)
    // Sfruttato per calcolare la devianza assoluta rispetto alla mediana centrale.
    std::vector<double> diffs;
    for (double x : h_buffer_live) diffs.push_back(std::abs(x - median));
    std::sort(diffs.begin(), diffs.end());
    double mad = diffs[HAMPEL_WINDOW / 2];
    
    // 3. Stima parametrica (3-Sigma)
    // Ricalcoliamo sigma approssimando la Gaussiana, poi epuriamo le misurazioni fittizie (Glitch/Spikes) 
    // rimpiazzando lo spike con la Mediana rintracciata qualora superi le tre deviazioni standard.
    double sigma = 1.4826 * mad;
    if (std::abs(val - median) > 3.0 * sigma && sigma > 0) return median;
    
    return val;
}

bool isZScoreOutlier(const std::vector<double>& window, double current_val, double threshold) {
    // Calcolo dei parametri descrittivi analitici base (Media & Deviazione Standard)
    double sum = 0;
    for (double x : window) sum += x;
    double mean = sum / window.size();

    double variance = 0;
    for (double x : window) variance += pow(x - mean, 2);
    double stddev = sqrt(variance / window.size());

    if (stddev == 0) return false;
    
    // Calcolo dello Z-Score: quantifica la distanza del dato dalla media (in termini di scarti quadratici)
    // Se lo scarto normalizzato sorpassa la threshold, si segna l'avvenuta anomalia.
    return (std::abs(current_val - mean) / stddev) > threshold;
}

bool isHampelOutlier(const std::vector<double>& window, double current_val, double threshold) {
    // Replica puramente euristica (True/False) delle metriche robuste viste nel filtro di Hampel.
    // 1. Estrazione Mediana
    std::vector<double> sorted = window;
    std::sort(sorted.begin(), sorted.end());
    double median = sorted[sorted.size() / 2];

    // 2. Estrazione MAD
    std::vector<double> diffs;
    for (double x : window) diffs.push_back(std::abs(x - median));
    std::sort(diffs.begin(), diffs.end());
    double mad = diffs[diffs.size() / 2];

    // 3. Verifica contro la soglia Sigma personalizzabile
    double sigma = 1.4826 * mad;
    if (sigma == 0) return false;
    
    return std::abs(current_val - median) > (threshold * sigma);
}
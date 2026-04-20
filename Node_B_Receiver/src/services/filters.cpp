#include "services.h"
#include <algorithm>

const int HAMPEL_WINDOW = 7;
std::vector<double> h_buffer_live;

double applyHampel(double val) {
    h_buffer_live.push_back(val);
    if (h_buffer_live.size() < HAMPEL_WINDOW) return val;
    if (h_buffer_live.size() > HAMPEL_WINDOW) h_buffer_live.erase(h_buffer_live.begin());
    
    std::vector<double> sorted = h_buffer_live;
    std::sort(sorted.begin(), sorted.end());
    double median = sorted[HAMPEL_WINDOW / 2];
    
    std::vector<double> diffs;
    for (double x : h_buffer_live) diffs.push_back(std::abs(x - median));
    std::sort(diffs.begin(), diffs.end());
    double mad = diffs[HAMPEL_WINDOW / 2];
    
    double sigma = 1.4826 * mad;
    if (std::abs(val - median) > 3.0 * sigma && sigma > 0) return median;
    return val;
}

bool isZScoreOutlier(const std::vector<double>& window, double current_val, double threshold) {
    double sum = 0;
    for (double x : window) sum += x;
    double mean = sum / window.size();

    double variance = 0;
    for (double x : window) variance += pow(x - mean, 2);
    double stddev = sqrt(variance / window.size());

    if (stddev == 0) return false;
    return (std::abs(current_val - mean) / stddev) > threshold;
}

bool isHampelOutlier(const std::vector<double>& window, double current_val, double threshold) {
    std::vector<double> sorted = window;
    std::sort(sorted.begin(), sorted.end());
    double median = sorted[sorted.size() / 2];

    std::vector<double> diffs;
    for (double x : window) diffs.push_back(std::abs(x - median));
    std::sort(diffs.begin(), diffs.end());
    double mad = diffs[diffs.size() / 2];

    double sigma = 1.4826 * mad;
    if (sigma == 0) return false;
    return std::abs(current_val - median) > (threshold * sigma);
}
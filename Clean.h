#pragma once
#include <cmath>
#include <algorithm>
namespace vtt::clean_v1 {
struct Params {
    float thresholdDb, ratio, kneeDb, attackMs, releaseMs;
};
class Compressor {
    double rate = 48000, gr = 0;
    int ch = 1;

  public:
    void prepare(double sampleRate, int /*maxBlock*/, int channels) {
        rate = sampleRate;
        ch = channels;
        reset();
    }
    void reset() { gr = 0; }
    double reduction() const { return gr; }
    void process(float *const *audio, int numSamples, const Params &p) {
        const double s = 1. - 1. / p.ratio, k = p.kneeDb;
        const double attack = std::exp(-1000. / (rate * p.attackMs));
        const double release = std::exp(-1000. / (rate * p.releaseMs));
        for (int i = 0; i < numSamples; ++i) {
            double peak = 1.e-9;
            for (int c = 0; c < ch; ++c)
                peak = std::max(peak, std::abs(double(audio[c][i])));
            double x = 20 * std::log10(peak) - p.thresholdDb;
            double target = x <= -k / 2 ? 0 : x >= k / 2 ? s * x : s * (x + k / 2) * (x + k / 2) / (2 * k);
            double a = target > gr ? attack : release;
            gr = a * gr + (1 - a) * target;
            float g = float(std::pow(10., -gr / 20));
            for (int c = 0; c < ch; ++c)
                audio[c][i] *= g;
        }
    }
};
} // namespace vtt::clean_v1

#pragma once
#include "Clean.h"
#include "Controls.h"
#include <vector>
#include <numbers>
#include <atomic>
namespace vox {
constexpr float pi = std::numbers::pi_v<float>;
inline float gain(float d) { return std::exp(0.11512925465f * d); }
inline float db(float x) { return 20 * std::log10(std::max(x, 1e-9f)); }
inline float unit(float x) { return std::clamp(x, 0.f, 1.f); }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline float sq(float x) { return x * x; }
inline float coef(float fs, float ms) { return -std::expm1(-1000 / (fs * ms)); }
struct Filter {
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, s = 0, t = 0;
    enum Type { HP, BP, Bell, High, LP };
    void tune(float fs, float hz, Type type, float q = .7071f, float d = 0) {
        double w = 2 * pi * std::clamp(hz / fs, .0001f, .45f), c = std::cos(w),
               alpha = std::sin(w) / (2 * q);
        double A = gain(.5f * d), a0 = 1 + alpha;
        a1 = -2 * c;
        a2 = 1 - alpha;
        switch (type) {
        case HP:
            b0 = b2 = (1 + c) / 2;
            b1 = -2 * b0;
            break;
        case LP:
            b0 = b2 = (1 - c) / 2;
            b1 = 2 * b0;
            break;
        case BP:
            b0 = alpha;
            b1 = 0;
            b2 = -alpha;
            break;
        case Bell:
            b0 = 1 + alpha * A;
            b1 = a1;
            b2 = 1 - alpha * A;
            a0 = 1 + alpha / A;
            a2 = 1 - alpha / A;
            break;
        case High: {
            double u = A + 1, v = A - 1, z = 2 * std::sqrt(A) * alpha;
            b0 = A * (u + v * c + z);
            b1 = -2 * A * (v + u * c);
            b2 = A * (u + v * c - z);
            a0 = u - v * c + z;
            a1 = 2 * (v - u * c);
            a2 = u - v * c - z;
            break;
        }
        }
        b0 /= a0;
        b1 /= a0;
        b2 /= a0;
        a1 /= a0;
        a2 /= a0;
    }
    float run(float x) {
        double y = b0 * x + s;
        s = b1 * x - a1 * y + t;
        t = b2 * x - a2 * y;
        return float(y);
    }
};
struct Line {
    std::vector<float> data;
    int pos = 0;
    void init(int n) {
        data.assign(n + 3, 0);
        pos = 0;
    }
    void push(float v) {
        data[pos] = v;
        if (++pos == int(data.size()))
            pos = 0;
    }
    float tap(float delay) const {
        int n = int(delay), i = pos - n;
        if (i < 0)
            i += int(data.size());
        return lerp(data[i], data[i ? i - 1 : int(data.size()) - 1], delay - n);
    }
    float pass(float x, float d) {
        float v = tap(d);
        push(x);
        return v;
    }
};
constexpr int latency = 16;
// Two symmetric FIR stages, each centred on sample 8 at host rate.
template <int N> struct Oversampler {
    static constexpr int size = latency * N + 1;
    std::array<float, size> h{}, y{};
    std::array<float, latency + 1> x{};
    int pos = 0;
    Oversampler() {
        double sum = 0;
        for (int i = 0; i < size; i++) {
            double a = std::numbers::pi * (i - size / 2) / N;
            h[i] =
                float((a == 0 ? 1 : sin(a * .94) / (.94 * a)) * (.42 + .5 * cos(a / 8) + .08 * cos(a / 4)));
            sum += h[i];
        }
        for (auto &v : h)
            v /= float(sum);
    }
    float run(float in, float g, bool residual, float asymmetry = .32f) {
        for (int j = latency; j > 0; j--)
            x[j] = x[j - 1];
        x[0] = in;
        float out = 0;
        for (int j = 0; j < N; j++) {
            float v = 0;
            for (int k = j; k < size; k += N)
                v += h[k] * x[k / N];
            float z = v * N * g;
            float sh = std::tanh(z);
            y[pos] = residual ? (sh + asymmetry * sh * sh - z) / g : sh / g;
            if (j == 0) {
                int n = pos;
                for (float w : h) {
                    out += w * y[n];
                    if (--n < 0)
                        n = size - 1;
                }
            }
            if (++pos == size)
                pos = 0;
        }
        return out;
    }
};
// FET-inspired peak control followed by opto-inspired two-speed recovery.
// Nominal times are design choices, not a circuit emulation.
struct SerialDynamics {
    float fet = 0, cell = 0, memory = 0;
    float catchPeak, relax, charge, discharge, tail, exposure;
    void prepare(float rate) {
        catchPeak = coef(rate, .55f);
        relax = coef(rate, 65);
        charge = coef(rate, 10);
        discharge = coef(rate, 75);
        tail = coef(rate, 900);
        exposure = coef(rate, 450);
    }
    float tick(float peakDb, float threshold) {
        float target = std::clamp(.75f * (peakDb - threshold - 7), 0.f, 8.f);
        fet = lerp(fet, target, target > fet ? catchPeak : relax);
        float light = std::clamp(.5f * (peakDb - fet - threshold), 0.f, 6.f);
        memory = lerp(memory, light, exposure);
        float releaseRate = lerp(discharge, tail, unit(memory / 4));
        cell = lerp(cell, light, light > cell ? charge : releaseRate);
        return fet + cell;
    }
};
struct Ambience {
    Line echoLine, early, fdn[4];
    Filter hp, lp, cut;
    float damp[4]{}, len[4]{}, fb[4]{}, time = 0, rate = 0, glide = 0;
    void init(float fs) {
        rate = fs;
        glide = coef(fs, 65);
        echoLine.init(int(fs * 1.51));
        early.init(int(fs * .21));
        hp.tune(fs, 220, Filter::HP);
        lp.tune(fs, 4800, Filter::LP);
        for (int k = 0; k < 4; k++) {
            len[k] = std::round(fs * (.0297f + .0073f * k + .00061f * k * k));
            fdn[k].init(int(len[k]));
        }
    }
    void tune(const Values &p) {
        cut.tune(rate, p[lowCut], Filter::HP);
        for (int k = 0; k < 4; k++)
            fb[k] = gain(-60 * len[k] / (rate * p[decay]));
    }
    float run(float x, const Values &p, float ms) {
        if (time == 0)
            time = ms;
        time = lerp(time, ms, glide);
        float e = lp.run(hp.run(echoLine.tap(time * .001f * rate)));
        echoLine.push(x * p[delayOn] + e * p[feedback] * .01f);
        float d = 1 + p[pre] * .001f * rate;
        float r = early.tap(d),
              reflections = .31f * early.tap(d + .011f * rate) - .22f * early.tap(d + .026f * rate);
        early.push(cut.run(x) * p[verbOn]);
        float sum = 0;
        for (int k = 0; k < 4; k++) {
            damp[k] = lerp(damp[k], fdn[k].tap(len[k]), .61f);
            sum += damp[k];
        }
        // Orthogonal Householder reflection, loop gain strictly below unity.
        for (int k = 0; k < 4; k++)
            fdn[k].push((k == 0 ? r : -r) * .45f + fb[k] * (damp[k] - .5f * sum));
        return .0001f * p[space] *
               (e * p[echo] * p[delayOn] + (reflections + .42f * sum) * p[plate] * p[verbOn]);
    }
};
} // namespace vox

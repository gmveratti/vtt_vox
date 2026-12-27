#pragma once
#include "Dsp.h"
#include <thread>
#include <chrono>
namespace vox {
struct Frame {
    float power = 0, peak = 0, clip = 0, band[5]{}, music[5]{};
    int ticket = 0;
    bool side = false;
};
struct Analyzer {
    Filter v[5], m[5];
    Frame f;
    int n = 0, length = 0;
    static constexpr float centres[] = {165, 370, 1100, 3300, 7400};
    void init(float fs) {
        length = int(fs * .1f);
        for (int i = 0; i < 5; i++)
            v[i].tune(fs, centres[i], Filter::BP, 1.25f);
        std::copy_n(v, 5, m);
    }
    bool run(float x, float sc, bool available, int ticket, Frame &result) {
        if (ticket != f.ticket) {
            n = 0;
            f = {};
            f.ticket = ticket;
        }
        f.power += x * x;
        f.peak = std::max(f.peak, std::abs(x));
        f.clip += std::abs(x) >= .999f;
        for (int i = 0; i < 5; i++) {
            f.band[i] += sq(v[i].run(x));
            f.music[i] += sq(m[i].run(sc));
        }
        if (++n < length)
            return false;
        f.side = available;
        f.power /= n;
        f.clip /= n;
        for (int i = 0; i < 5; i++) {
            f.band[i] /= n;
            f.music[i] /= n;
        }
        result = f;
        f = {};
        f.ticket = ticket;
        n = 0;
        return true;
    }
};
struct Advice {
    std::atomic<int> ticket{0}, progress{0}, status{0}, flags{0};
    std::atomic<float> level{0}, peak{0}, crest{0}, threshold{0}, tone[4]{};
    std::atomic<int> masks{0};
    std::array<Frame, 128> fifo{};
    std::atomic<unsigned> rd{0}, wr{0};
    std::atomic<bool> stop{false};
    std::thread worker;
    void startWorker() {
        worker = std::thread([this] {
            while (!stop.load()) {
                drain();
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
            }
        });
    }
    ~Advice() {
        stop = true;
        if (worker.joinable())
            worker.join();
    }
    void begin() {
        progress = 0;
        flags = 0;
        ticket++;
        status = 1;
    }
    void cancel() {
        status = 0;
        ticket++;
    }
    void push(const Frame &f) {
        auto w = wr.load();
        if (w - rd.load() >= fifo.size())
            return;
        fifo[w % fifo.size()] = f;
        wr = w + 1;
    }
    int id = -1, used = 0, pauses = 0, windows = 0, paired = 0;
    Frame active[80]{};
    float noise = 0, mask[5]{};
    void drain() {
        while (rd.load() != wr.load()) {
            auto f = fifo[rd % fifo.size()];
            ++rd;
            if (f.ticket != ticket)
                continue;
            if (!f.side) {
                paired = 0;
                masks = 0;
                std::fill_n(mask, 5, 0.f);
            } else if (f.power > 1e-5f) {
                for (int i = 0; i < 5; i++) {
                    float score = f.band[i] > .015f * f.power
                                      ? std::clamp(.5f * db((f.music[i] + 1e-12f) / (f.band[i] + 1e-12f)),
                                                   -24.f, 18.f)
                                      : -24;
                    mask[i] = lerp(mask[i], score, paired ? .09f : 1.f);
                }
                if (++paired >= 8) {
                    int bits = 0;
                    for (int k = 0; k < 2; k++) {
                        int best = -1;
                        for (int i = 0; i < 5; i++)
                            if (!(bits & (1 << i)) && mask[i] > 1 && (best < 0 || mask[i] > mask[best]))
                                best = i;
                        if (best >= 0)
                            bits |= 1 << best;
                    }
                    masks = bits;
                }
            }
            if (status != 1)
                continue;
            if (id != f.ticket) {
                id = f.ticket;
                used = pauses = windows = 0;
                noise = 0;
            }
            ++windows;
            if (f.power > 1e-5f && f.band[0] + f.band[1] + f.band[2] > .085f * f.power) {
                active[used++] = f;
                progress = used;
            } else {
                noise += f.power;
                pauses++;
            }
            if (used == 80)
                finish();
            else if (windows >= 400 && ticket == id) {
                int expected = 1;
                status.compare_exchange_strong(expected, 3);
            }
        }
    }
    void finish() {
        auto median = [&](auto get) {
            float data[80];
            for (int i = 0; i < 80; i++)
                data[i] = get(active[i]);
            std::nth_element(data, data + 40, data + 80);
            return data[40];
        };
        float l = median([](Frame f) { return db(std::sqrt(f.power)); });
        float c = median([](Frame f) { return db(f.peak / std::sqrt(f.power)); });
        float pk = 0, cl = 0;
        for (auto &f : active) {
            pk = std::max(pk, f.peak);
            cl += f.clip;
        }
        int warn = (!pauses ? 1 : 0) | (cl > .08f ? 2 : 0) |
                   ((pauses && db(std::sqrt(noise / pauses)) > l - 18) ? 4 : 0);
        float strength = (warn & 6) ? .35f : 1.f;
        auto band = [&](int i) { return median([&](Frame f) { return .5f * db(f.band[i] / f.power); }); };
        tone[0] = strength * std::clamp((-12 - band(0)) * .28f, 0.f, 3.f);
        tone[1] = strength * std::clamp((-4 - band(1)) * .6f, -3.f, 0.f);
        tone[2] = strength * std::clamp((-7 - band(3)) * .55f, -3.f, 0.f);
        tone[3] = strength * std::clamp((-11 - band(4)) * .4f, -3.f, 0.f);
        level = l;
        crest = c;
        peak = db(pk);
        flags = warn;
        threshold = std::clamp(l + .38f * c - 4, -42.f, -8.f);
        int expected = 1;
        if (ticket == id)
            status.compare_exchange_strong(expected, 2);
    }
};
} // namespace vox

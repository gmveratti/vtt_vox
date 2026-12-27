#include "Engine.h"
#include <vector>
#include <iostream>
#include <fstream>
#include <cstdlib>
using namespace std;
void check(bool b, const char *what) {
    if (!b) {
        cerr << "FAIL " << what << endl;
        exit(1);
    }
}
void cleanTest() {
    ofstream csv("clean.csv");
    csv << "block,sample,measured_db,reference_db\n";
    for (int block : {1, 64, 257, 1024}) {
        vtt::clean_v1::Compressor comp;
        comp.prepare(48000, block, 2);
        vtt::clean_v1::Params p{-18, 4, 0, 10, 100};
        vector<float> l(96000), r(96000);
        for (int i = 0; i < 96000; i++)
            r[i] = (l[i] = pow(10., i < 48000 ? -.3 : -1.5)) * (-.5f);
        for (int i = 0; i < 96000; i += block) {
            float *b[] = {l.data() + i, r.data() + i};
            comp.process(b, min(block, 96000 - i), p);
        }
        for (int i = 1; i <= 96000; i++) {
            double ref = i <= 48000 ? -9 * expm1(-i / 480.) : 9 * exp((48000 - i) / 4800.);
            double measured = (i <= 48000 ? -6 : -30) - 20 * log10(l[i - 1]);
            check(abs(ref - measured) < .0001 && r[i - 1] == -.5f * l[i - 1], "clean curve/link");
            if (i == 480 || i == 48000 || i == 52800)
                csv << block << "," << i << "," << measured << "," << ref << "\n";
        }
        comp.reset();
        p.ratio = 1;
        float a = 1, b = .2f;
        float *buf[] = {&a, &b};
        comp.process(buf, 1, p);
        check(a == 1 && b == .2f, "unity");
    }
}

#include <complex>
#include <random>
#include <chrono>
#include <bit>
#include <xmmintrin.h>
using namespace vox;
using Audio = vector<float>;
double rms(const Audio &a, int start = 0) {
    double s = 0;
    for (size_t i = start; i < a.size(); i++)
        s += sq(a[i]);
    return sqrt(s / (a.size() - start));
}
double amp(const Audio &a, double hz, int start, int end) {
    complex<double> z{};
    for (int i = start; i < end; i++)
        z += double(a[i]) * polar(1., 2 * numbers::pi * hz * i / 48000.);
    return 2 * abs(z) / (end - start);
}
void matrix() {
    mt19937 gen(123);
    for (int rate : {44100, 48000, 96000})
        for (int channels : {1, 2})
            for (int block : {1, 64, 257, 1024, 0}) {
                Engine e;
                e.prepare(float(rate), channels);
                Audio a(1024), b(a), ref(rate + 1024);
                float *data[] = {a.data(), b.data()};
                auto p = preset(0);
                p[focus] = 0;
                for (int t = 0; t < rate;) {
                    int n = block ? block : 1 + gen() % 1024;
                    for (int j = 0; j < n; j++)
                        b[j] = a[j] = ref[t + j] = .2f * sin(.3f * (t + j));
                    e.process(data, n, p);
                    for (int j = 0; j < n; j++)
                        check(a[j] == (t + j < latency ? 0 : ref[t + j - latency]), "dry null");
                    t += n;
                }
                for (int t = 0; t < rate;) {
                    int n = block ? block : 1 + gen() % 1024;
                    if (t == 0 || gen() % 4 == 0)
                        for (int j = 0; j < countKeys; j++)
                            p[j] = gen() % 2 ? specs[j].hi : specs[j].lo;
                    for (int j = 0; j < n; j++) {
                        a[j] = .5f * sin(.1f * (t + j));
                        b[j] = .4f * cos(.07f * (t + j));
                    }
                    e.process(data, n, p);
                    for (int j = 0; j < n; j++)
                        for (int k = 0; k < channels; k++)
                            check(isfinite(data[k][j]) && abs(data[k][j]) < 500, "automation");
                    t += n;
                }
                e.prepare(float(rate), channels);
                fill(a.begin(), a.end(), 0.f);
                b = a;
                a[0] = b[0] = .2f;
                e.process(data, 1024, preset(0));
                check(max_element(a.begin(), a.end()) - a.begin() == latency, "latency");
                e.prepare(float(rate), channels);
                fill(a.begin(), a.end(), 0.f);
                b = a;
                Audio sc(1024, .5f);
                e.process(data, 1024, preset(0), sc.data());
                check(rms(a) == 0 && rms(b) == 0, "reset/sidechain");
            }
    cout << "30 matrix cases passed\n";
}
Audio render(Audio a, Values p, Audio *right = nullptr) {
    Engine e;
    e.prepare(48000, right ? 2 : 1);
    float *b[] = {a.data(), right ? right->data() : nullptr};
    e.process(b, int(a.size()), p);
    return a;
}
template <int N> double alias() {
    Oversampler<N> os;
    Audio a(48000);
    for (int i = 0; i < 48000; i++)
        a[i] = os.run(.7f * sin(2 * numbers::pi * 9500 * i / 48000), 4, true);
    return db(amp(a, 1000, 24000, 48000));
}
void probes() {
    Audio x(48000);
    for (int i = 0; i < 48000; i++)
        x[i] = .12f * sin(2 * numbers::pi * 500 * i / 48000) +
               (i > 12000 && i < 36000 ? .16f * sin(2 * numbers::pi * 7000 * i / 48000) : 0);
    auto p = preset(1);
    p[match] = p[space] = p[satOn] = p[compOn] = p[eqOn] = p[hpOn] = 0;
    p[focus] = 100;
    auto a = render(x, p);
    p[essOn] = 0;
    auto b = render(x, p);
    for (int hz : {500, 7000}) {
        double change = db(amp(a, hz, 18000, 33000) / amp(b, hz, 18000, 33000));
        cout << hz << " Hz delta " << change << " dB\n";
        check(hz == 500 ? abs(change) < .2 : change < -5, "deess");
    }
    p[width] = 100;
    Audio r = x;
    auto l = render(x, p, &r);
    for (int i = 0; i < 48000; i++)
        l[i] = .5f * (l[i] + r[i]) - b[i];
    cout << "Width null " << db(rms(l)) << " dBFS\n";
    check(rms(l) < 3e-5, "mono");
    p[compare] = 1;
    auto dry = render(x, p);
    for (int i = 16; i < 48000; i++)
        check(dry[i] == x[i - 16], "bypass");
    p[compare] = 0;
    p[harSolo] = 1;
    p[harm] = 65;
    for (int i = 0; i < 48000; i++)
        x[i] = .14f * sin(2 * numbers::pi * 210 * i / 48000);
    a = render(x, p);
    for (int h : {420, 630}) {
        double mag = db(amp(a, h, 24000, 48000));
        cout << h << " Hz " << mag << " dBFS\n";
        check(mag > -85, "harmonics");
    }
    cout << "alias 1k 2x " << alias<2>() << " 4x " << alias<4>() << " dBFS\n";
    for (auto &v : x)
        v = tanh(14 * v) * .2f;
    p[harSolo] = 0;
    a = render(x, p);
    p[harm] = 0;
    b = render(x, p);
    cout << "Pre-saturated incremental RMS " << db(rms(a) / rms(b)) << " dB\n";
    p = preset(0);
    p[space] = p[echo] = 100;
    p[feedback] = 82;
    p[delayMs] = 55;
    p[vox::decay] = .5;
    x.assign(48000 * 6, 0);
    x[0] = .6f;
    a = render(x, p);
    check(rms(a, 240000) < 1e-6, "feedback decay");
    p[space] = 0;
    x.assign(48000, .0001f);
    a = render(x, p);
    check(rms(a, 24000) < .00012, "pause");
    Advice advice;
    Engine e;
    e.prepare(48000, 1);
    advice.begin();
    Audio side(4800), in(side);
    float *ptr[] = {in.data()};
    for (int i = 0; i < 90; i++) {
        for (int j = 0; j < 4800; j++)
            in[j] = i < 10 ? 0 : .1f * sin(2 * pi * 360 * j / 48000);
        for (int j = 0; j < 4800; j++)
            side[j] = in[j] * 4;
        e.process(ptr, 4800, p, side.data(), &advice);
        advice.drain();
        if (i == 9)
            check(advice.progress == 0, "silence");
    }
    check(advice.status == 2 && advice.progress == 80 && advice.flags == 0, "learn");
    check(popcount(unsigned(advice.masks.load())) > 0 && popcount(unsigned(advice.masks.load())) <= 2,
          "masks");
    advice.cancel();
    check(advice.status == 0, "cancel");
}
#include "Proof.h"
void calibration() {
    Engine e;
    e.prepare(48000, 1);
    auto p = preset(0);
    float v[480];
    float *b[] = {v};
    float sum = 0, den = 0;
    for (int i = 0; i < 250; i++) {
        for (int j = 0; j < 480; j++) {
            float ph = 2 * pi * 193 * (480 * i + j) / 48000;
            v[j] = .14f * sin(ph) + .082f * sin(2 * ph) + .063f * sin(5 * ph) + .025f * sin(13 * ph);
        }
        e.process(b, 480, p);
        if (i >= 150) {
            sum += e.gr;
            den += e.denGR;
        }
    }
    cout << "Full Lead 50% GR " << sum / 100 << " dB, Density " << den / 100 << " dB\n";
    check(sum >= 200 && sum <= 400 && den >= 600 && den <= 1000, "lead calibration");
    fill_n(v, 480, 0.f);
    // The aligned energy detector still receives the final 16 non-silent samples.
    e.process(b, latency, p);
    fill_n(v, latency, 0.f);
    float before = e.compensation;
    e.process(b, 480, p);
    check(e.compensation == before && abs(before) <= 6, "gain freeze");
    Advice advice;
    advice.begin();
    Frame f;
    f.ticket = advice.ticket;
    for (int i = 0; i < 400; i++) {
        advice.push(f);
        advice.drain();
    }
    check(advice.status == 3, "insufficient");
    advice.begin();
    f.ticket = advice.ticket;
    f.power = .08f;
    f.band[1] = .05f;
    f.clip = .02f;
    f.peak = 1;
    for (int i = 0; i < 80; i++) {
        advice.push(f);
        advice.drain();
    }
    check(advice.flags == 3 && abs(advice.tone[0]) <= 1.051f, "clip and uncertain noise");
}
void regressions() {
    auto run = [](Values p, int block, bool drain) {
        Engine engine;
        engine.prepare(48000, 1);
        Advice advice;
        Audio samples(96000), side(samples);
        for (int i = 0; i < int(samples.size()); ++i) {
            samples[i] = .11f * sin(2 * pi * 193 * i / 48000) + .04f * sin(2 * pi * 3300 * i / 48000);
            side[i] = samples[i] * 4;
        }
        for (int i = 0; i < int(samples.size()); i += block) {
            float *ptr[]{samples.data() + i};
            engine.process(ptr, min(block, int(samples.size()) - i), p, side.data() + i, &advice);
            if (drain) advice.drain();
        }
        return samples;
    };
    auto p = preset(0);
    auto control = run(p, 257, true);
    p[widSolo] = 1;
    check(run(p, 64, true) == control && rms(control) > .001, "mono width solo");
    p[widSolo] = 0;
    p[context] = 1;
    auto live = run(p, 64, true);
    check(live != control && live == run(p, 1024, false), "mix listen offline parity");
    p[serialOn] = 1;
    auto dual = run(p, 64, false);
    check(dual != live && isfinite(rms(dual)), "serial mode");
    p[harSolo] = 1;
    auto velvet = run(p, 257, true);
    p[colourMode] = 1;
    auto edge = run(p, 257, true);
    p[colourMode] = 2;
    auto bloom = run(p, 257, true);
    check(velvet != edge && edge != bloom && bloom != velvet && rms(velvet) > 0 &&
          rms(edge) > 0 && rms(bloom) > 0, "harmonic profiles");
    Advice advice;
    advice.begin();
    Frame frame;
    frame.ticket = advice.ticket;
    frame.power = frame.band[1] = .01f;
    frame.spectrum[10] = .004f;
    for (int i = 0; i < 80; ++i) advice.push(frame);
    advice.drain();
    check(advice.resonanceHz == 3040 && advice.tone[2] < 0, "persistent spectral peak");
    cout << "Mono solo, offline parity, serial, colours and spectral peak passed\n";
}
int main() {
    _mm_setcsr(_mm_getcsr() | 0x8040);
    cout << unitbuf;
    cleanTest();
    regressions();
    probes();
    calibration();
    proof();
    matrix();
}


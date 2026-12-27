// Included by Tests.cpp. These are synthetic probes, never voice recordings.
#include <filesystem>
void wave(const string &path, const Audio &l, const Audio &r) {
    ofstream s(path, ios::binary);
    auto put = [&](int v, int n = 4) { s.write(reinterpret_cast<const char *>(&v), n); };
    int bytes = int(l.size()) * 4;
    s.write("RIFF", 4);
    put(36 + bytes);
    s.write("WAVEfmt ", 8);
    put(16);
    put(1, 2);
    put(2, 2);
    put(48000);
    put(192000);
    put(4, 2);
    put(16, 2);
    s.write("data", 4);
    put(bytes);
    for (size_t i = 0; i < l.size(); i++)
        for (float v : {l[i], r[i]}) {
            check(abs(v) < 1, "file headroom");
            put(int(round(v * 32767)), 2);
        }
    check(bool(s), "wav");
}
void proof() {
    filesystem::create_directories("proof");
    ofstream log("proof/levels.csv");
    log << "stage,active_rms_dbfs,trim_db,consonant_rms_dbfs\n";
    const int n = 48000 * 4;
    Audio src(n), noise(n);
    mt19937 random(31);
    Filter hiss;
    hiss.tune(48000, 6900, Filter::BP, 2);
    for (int i = 0; i < n; i++) {
        float t = (i % 24000) / 48000.f;
        float a = unit(t * 150) * unit((.35f - t) * 40);
        double ph = 2 * numbers::pi * (i < 96000 ? 193 : 112) * i / 48000;
        float w = float(int(random() % 20000) - 10000) / 10000;
        float h = hiss.run(w);
        src[i] = a * float(.14 * sin(ph) + .082 * sin(ph * 2) + .063 * sin(ph * 5) + .025 * sin(ph * 13));
        if (t >= .35f && t < .39f)
            src[i] += .18f * h;
        noise[i] = w * .032f;
    }
    double ref = 0;
    for (int j = 0; j < 5; j++) {
        string name = std::array<string, 5>{"dry", "center", "density", "harmonics", "full"}[j];
        auto p = preset(0);
        p[match] = 0;
        if (!j)
            p[focus] = 0;
        if (j < 4)
            p[width] = p[space] = 0;
        if (j < 3)
            p[harm] = 0;
        if (j < 2)
            p[density] = 0;
        Audio r = src, l = render(src, p, &r);
        auto level = [&](int from, int to) {
            double energy = 0;
            int count = 0;
            for (int i = latency; i < n; i++) {
                int t = (i - latency) % 24000;
                if (t >= from && t < to) {
                    energy += sq(l[i]) + sq(r[i]);
                    count += 2;
                }
            }
            return db(sqrt(energy / count));
        };
        double orig = level(0, 18720);
        if (!j)
            ref = orig;
        float trim = gain(ref - orig);
        for (int i = 0; i < n; i++) {
            l[i] *= trim;
            r[i] *= trim;
        }
        log << name << "," << level(0, 18720) << "," << ref - orig << "," << level(16800, 18720) << "\n";
        check(abs(level(0, 18720) - ref) < .05, "matched RMS");
        wave("proof/" + name + ".wav", l, r);
        Filter hp, lp;
        hp.tune(48000, 300, Filter::HP);
        lp.tune(48000, 6000, Filter::LP);
        Audio mono(n), small(n);
        for (int i = 0; i < n; i++) {
            mono[i] = .5f * (l[i] + r[i]);
            small[i] = lp.run(hp.run(mono[i]));
            l[i] += noise[i];
            r[i] += noise[i];
        }
        wave("proof/" + name + "-mono.wav", mono, mono);
        wave("proof/" + name + "-small.wav", small, small);
        wave("proof/" + name + "-noise.wav", l, r);
    }
    Engine engine;
    engine.prepare(48000, 1);
    float maxStep = 0, last = 0;
    auto start = chrono::steady_clock::now();
    for (int i = 0; i < 7; i++) {
        Audio tone(24000);
        for (int j = 0; j < 24000; j++)
            tone[j] = .15f * sin(2 * pi * 180 * j / 48000);
        float *b[] = {tone.data()};
        engine.process(b, 24000, preset(i));
        for (float v : tone) {
            maxStep = max(maxStep, abs(v - last));
            last = v;
        }
    }
    cout << "preset max step " << maxStep << ", 3.5 seconds mono rendered in "
         << chrono::duration<double>(chrono::steady_clock::now() - start).count() << " s\n";
    check(maxStep < .03f, "preset step");
}

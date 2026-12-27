#pragma once
#include <array>
#include <algorithm>
namespace vox {
// clang-format off
#define VOX_CONTROLS(X) \
    X(focus, "Focus", 0, 100, 50, "%") \
    X(input, "Input", -24, 24, 0, "dB") \
    X(output, "Output", -24, 24, 0, "dB") \
    X(body, "Body", -6, 6, 0, "dB") \
    X(density, "Density", 0, 100, 50, "%") \
    X(presence, "Presence", -6, 6, 0, "dB") \
    X(width, "Width", 0, 100, 22, "%") \
    X(space, "Space", 0, 100, 18, "%") \
    X(air, "Air", -6, 6, 0, "dB") \
    X(ess, "Sibilance", 0, 200, 100, "%") \
    X(harm, "Harmonics", 0, 100, 32, "%") \
    X(mix, "Mix", 0, 100, 100, "%") \
    X(cut, "High pass", 30, 220, 75, "Hz") \
    X(bodyHz, "Body Hz", 120, 450, 240, "Hz") \
    X(presHz, "Presence Hz", 1500, 5500, 3200, "Hz") \
    X(airHz, "Air Hz", 6000, 16000, 10500, "Hz") \
    X(target, "Level target", -36, -12, -23, "dB") \
    X(thresh, "Threshold", -48, 0, -26, "dB") \
    X(ratio, "Ratio", 1, 10, 2, ":1") \
    X(attack, "Attack", .1, 100, 20, "ms") \
    X(release, "Release", 10, 800, 100, "ms") \
    X(knee, "Knee", 0, 24, 6, "dB") \
    X(makeup, "Makeup", -12, 12, 0, "dB") \
    X(essHz, "Detector", 4000, 10000, 7000, "Hz") \
    X(essThr, "Ess threshold", -60, -6, -32, "dB") \
    X(drive, "Drive", 0, 18, 4, "dB") \
    X(delayMs, "Delay", 30, 1500, 275, "ms") \
    X(beats, "Beats", .25, 2, .5, "x") \
    X(feedback, "Feedback", 0, 82, 28, "%") \
    X(echo, "Echo", 0, 100, 34, "%") \
    X(pre, "Pre-delay", 0, 150, 35, "ms") \
    X(decay, "Plate time", .2, 5, 1.2, "s") \
    X(lowCut, "Plate HP", 60, 600, 190, "Hz") \
    X(plate, "Plate", 0, 100, 65, "%") \
    X(style, "Style", 0, 6, 0, "") \
    X(match, "Auto gain", 0, 1, 1, "") \
    X(compare, "Dry", 0, 1, 0, "") \
    X(hpOn, "HPF", 0, 1, 1, "") \
    X(eqOn, "EQ", 0, 1, 1, "") \
    X(levelOn, "Leveler", 0, 1, 1, "") \
    X(compOn, "Clean", 0, 1, 1, "") \
    X(essOn, "De-esser", 0, 1, 1, "") \
    X(listen, "Ess solo", 0, 1, 0, "") \
    X(satOn, "Saturate", 0, 1, 1, "") \
    X(delayOn, "Delay on", 0, 1, 1, "") \
    X(sync, "BPM sync", 0, 1, 0, "") \
    X(verbOn, "Plate on", 0, 1, 1, "") \
    X(denMute, "D mute", 0, 1, 0, "") \
    X(denSolo, "D solo", 0, 1, 0, "") \
    X(harMute, "H mute", 0, 1, 0, "") \
    X(harSolo, "H solo", 0, 1, 0, "") \
    X(widMute, "W mute", 0, 1, 0, "") \
    X(widSolo, "W solo", 0, 1, 0, "") \
    X(mod, "Motion", 0, 1, 1, "") \
    X(context, "Mix Listen", 0, 1, 0, "") \
    X(serialOn, "FET + Opto", 0, 1, 0, "") \
    X(colourMode, "Colour", 0, 2, 0, "")
// clang-format on
#define KEY(k, n, l, h, v, u) k,
enum Key { VOX_CONTROLS(KEY) countKeys };
#undef KEY
struct Spec {
    const char *id, *name;
    float lo, hi, init;
    const char *unit;
};
#define ROW(k, n, l, h, v, u) {#k, n, float(l), float(h), float(v), u},
inline constexpr Spec specs[] = {VOX_CONTROLS(ROW)};
#undef ROW
#undef VOX_CONTROLS
using Values = std::array<float, countKeys>;
inline constexpr const char *names[] = {"Full Lead", "Natural", "Rock Lead", "Pop",
                                        "Rap",       "Podcast", "Backing"};
inline Values preset(int index) {
    Values p{};
    for (int i = 0; i < countKeys; i++)
        p[i] = specs[i].init;
    p[style] = float(index);
    auto set = [&](float b, float d, float pr, float w, float sp, float a, float h, float t, float r,
                   float dr) {
        p[body] = b;
        p[density] = d;
        p[presence] = pr;
        p[width] = w;
        p[space] = sp;
        p[air] = a;
        p[harm] = h;
        p[thresh] = t;
        p[ratio] = r;
        p[drive] = dr;
    };
    switch (index) {
    case 1:
        set(0, 0, 0, 0, 8, 0, 0, -18, 2, 1);
        p[levelOn] = 0;
        break;
    case 2:
        set(.6, 75, 1, 16, 15, .3, 60, -24, 3, 8);
        p[attack] = 12;
        break;
    case 3:
        set(.2, 53, .6, 33, 26, 1, 38, -22, 2.5, 4);
        p[ess] = 130;
        break;
    case 4:
        set(1, 68, .8, 0, 6, 0, 44, -23, 3, 5);
        p[release] = 65;
        break;
    case 5:
        set(1, 24, -.6, 0, 0, -.7, 12, -21, 2.3, 2);
        p[cut] = 90;
        break;
    case 6:
        set(-1, 32, -1, 72, 43, .3, 22, -23, 2, 3);
        p[cut] = 125;
        break;
    }
    return p;
}
} // namespace vox

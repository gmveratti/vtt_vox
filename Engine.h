#pragma once
#include "Analysis.h"
namespace vox {
struct Channel {
    Filter hp, b, pr, a, det, essBand, plosive, bass, upper, dc, soft, correction[5];
    Oversampler<4> saturation, harmonics;
    Line dry, mid, parallel, monitor;
    Ambience room;
    void init(float fs) {
        dry.init(latency);
        mid.init(latency);
        parallel.init(latency);
        monitor.init(latency);
        room.init(fs);
        plosive.tune(fs, 150, Filter::HP);
        bass.tune(fs, 90, Filter::HP);
        upper.tune(fs, 680, Filter::LP);
        dc.tune(fs, 45, Filter::HP);
        soft.tune(fs, 4600, Filter::LP);
    }
};
struct Engine {
    Values p{};
    Channel ch[2];
    Analyzer analysis;
    Frame stats{};
    vtt::clean_v1::Compressor clean;
    SerialDynamics serial;
    Line sideLine;
    Filter sideHP;
    int num = 0;
    unsigned phase = 0;
    bool first = true;
    float fs = 0, slow = 0, fast = 0, fall = 0, rise = 0, step = 0, slew = 0, autoRate = 0;
    float energyWeight = 0, env = 0, avg = 0, lev = 0, gr = 0, essGR = 0, denGR = 0, essEnv = 0, compensation = 0, inPow = 0,
          outPow = 0;
    float motion = 0, cPower = 0, sPower = 0, sideGain = 1, mainPeak = 0, outPeak = 0;
    float activity = 0, brightness = 0, hardness = 0, mud = 0, weight = 0;
    float bpm = 0;
    MaskTracker tracker;
    int maskBits = 0;
    float maskLevel[5]{};
    void prepare(float rate, int channels) {
        *this = Engine{};
        fs = rate;
        num = channels;
        clean.prepare(rate, 1, num);
        serial.prepare(rate);
        for (int i = 0; i < num; i++)
            ch[i].init(rate);
        sideLine.init(int(rate * .04));
        sideHP.tune(rate, 265, Filter::HP);
        slow = coef(fs, 420);
        fast = coef(fs, 1);
        rise = coef(fs, 8);
        fall = coef(fs, 90);
        step = coef(fs / 16, 17);
        slew = coef(fs, 180);
        autoRate = coef(fs, 1500);
        analysis.init(fs);
        for (auto &c : ch)
            for (int j = 0; j < 5; j++)
                c.correction[j].tune(fs, Analyzer::centres[j], Filter::Bell, 1.2f, 1.25f);
    }
    void tune(const Values &goal) {
        for (int i = 0; i < countKeys; i++) {
            p[i] = first ? goal[i] : lerp(p[i], goal[i], step);
            if (std::abs(p[i] - goal[i]) < .00005f * (specs[i].hi - specs[i].lo))
                p[i] = goal[i];
        }
        first = false;
        float f = p[focus] * .01f;
        for (int i = 0; i < num; i++) {
            auto &c = ch[i];
            c.hp.tune(fs, p[cut] * std::min(1.f, .55f + .9f * f), Filter::HP);
            c.b.tune(fs, p[bodyHz], Filter::Bell, .77f,
                     p[body] + std::min(2.f, weight * f * 2) - mud * f * 2);
            c.pr.tune(fs, p[presHz], Filter::Bell, .85f, p[presence] + 3 * f - hardness * f * 3);
            c.a.tune(fs, p[airHz], Filter::High, .7071f,
                     p[air] + 2 * f * (1 - brightness) * (1 - unit(essGR / 6)));
            c.det.tune(fs, p[essHz], Filter::BP, 2);
            c.essBand.tune(fs, p[essHz], Filter::BP, 1.35f);
            c.room.tune(p);
        }
    }
    void process(float *const *audio, int n, const Values &goal, const float *sc = nullptr,
                 Advice *advice = nullptr, const float *scR = nullptr, bool duplicate = false) {
        mainPeak = outPeak = 0;
        for (int i = 0; i < n; i++) {
            if ((phase++ & 15) == 0) {
                tune(goal);
                for (int k = 0; k < 5; k++)
                    maskLevel[k] = lerp(maskLevel[k], sc && (maskBits & (1 << k)) ? p[context] : 0.f, step);
            }
            float f = p[focus] * .01f, wet = unit(f * 8), strength = unit(2 * f);
            float raw[2]{}, x[2]{}, det[2]{}, pk = 0, denPeak = 0;
            float *buf[] = {x, x + 1};
            for (int j = 0; j < num; j++) {
                raw[j] = audio[duplicate ? 0 : j][i] * gain(p[input]);
                pk = std::max(pk, std::abs(raw[j]));
                x[j] = lerp(raw[j], ch[j].hp.run(raw[j]), p[hpOn] * strength);
            }
            mainPeak = std::max(mainPeak, pk);
            Frame frame;
            if (analysis.run(num == 2 ? .5f * (raw[0] + raw[1]) : raw[0],
                             sc ? (scR ? .5f * (sc[i] + scR[i]) : sc[i]) : 0, sc != nullptr,
                             advice ? advice->ticket.load() : 0, frame)) {
                stats = frame;
                maskBits = tracker.update(frame);
                if (advice) {
                    advice->push(frame);
                    advice->masks = maskBits;
                    for (int k = 0; k < bins; ++k)
                        advice->display[k] = frame.spectrum[k];
                }
            }
            env = lerp(env, pk, pk > env ? rise : fall);
            float active = unit((env - .005f) * 85);
            activity = lerp(activity, active, active > activity ? rise : fall);
            auto fraction = [&](int k) { return stats.band[k] / (stats.power + 1e-9f); };
            brightness = lerp(brightness, unit(fraction(4) * 8), fall);
            hardness = lerp(hardness, unit((fraction(3) - .19f) * 4), fall);
            mud = lerp(mud, unit((fraction(1) - .34f) * 3), fall);
            weight = lerp(weight, unit((.18f - fraction(0)) * 6) * unit(fraction(0) * 65), fall);
            float mono = num == 2 ? .5f * (x[0] + x[1]) : x[0];
            if (active > .5f) {
                // Normalize startup to avoid boosting the first word after reset.
                energyWeight = lerp(energyWeight, 1.f, slow);
                avg = lerp(avg, mono * mono, slow / energyWeight);
                float adj = std::clamp(p[target] - .5f * db(avg), -4.f, 4.f);
                if (adj < lev || (stats.power > .00025f && fraction(0) + fraction(1) + fraction(2) > .09f &&
                                  brightness < .7f))
                    lev = lerp(lev, adj, adj < lev ? slow : slow * .6f);
            }
            for (int j = 0; j < num; j++) {
                auto &c = ch[j];
                float v = x[j] * gain(lev * p[levelOn] * strength);
                float eq = c.a.run(c.pr.run(c.b.run(v)));
                x[j] = lerp(v, eq, p[eqOn]);
                for (int k = 0; k < 5; k++) {
                    if (maskLevel[k] < .00001f)
                        continue;
                    float corrected = c.correction[k].run(x[j]);
                    x[j] = lerp(x[j], corrected, maskLevel[k]);
                }
            }
            float r = 1 + (p[ratio] - 1) * (f <= .5f ? 2 * f : 4 * f - 1);
            float old[] = {x[0], x[1]};
            clean.process(buf, 1, {p[thresh], r, p[knee], p[attack], p[release]});
            float peak = std::max(std::abs(old[0]), std::abs(old[1]));
            float dual = serial.tick(db(peak), p[thresh]) * strength;
            float dualGain = gain(-dual);
            gr = lerp(float(clean.reduction()), dual, p[serialOn]) * p[compOn] * wet;
            float essPeak = 0;
            for (int j = 0; j < num; j++) {
                float compressed = lerp(x[j], old[j] * dualGain, p[serialOn]);
                x[j] = lerp(old[j], compressed * gain(p[makeup]), p[compOn]);
                det[j] = ch[j].det.run(x[j]);
                essPeak = std::max(essPeak, std::abs(det[j]));
            }
            essEnv = lerp(essEnv, essPeak, essPeak > essEnv ? fast : fall);
            essGR = std::min(6 * f * p[ess] * .01f, std::max(0.f, db(essEnv) - p[essThr])) * p[essOn];
            for (int j = 0; j < num; j++) {
                x[j] += (gain(-essGR) - 1) * ch[j].essBand.run(x[j]);
                denPeak = std::max(denPeak, std::abs(ch[j].plosive.run(x[j])));
            }
            float denTarget = std::max(0.f, (db(denPeak) + 31) * 5 / 6);
            denGR = lerp(denGR, denTarget, denTarget > denGR ? rise : fall);
            float solo = std::max({p[denSolo], p[harSolo], num == 2 ? p[widSolo] : 0.f});
            auto send = [&](Key mute, Key isolate) { return (1 - p[mute]) * (1 - solo + p[isolate]); };
            float center[2]{}, sum[2]{}, dry[2]{}, mon[2]{};
            // Crossfade harmonic profiles with the smoothed choice parameter.
            float edge = 1 - std::abs(p[colourMode] - 1);
            float bloom = unit(p[colourMode] - 1);
            float sustain = unit(env * 10) * (1 - unit((pk - env) * 6));
            float symmetry = .58f - .52f * edge - .19f * bloom;
            float colourDrive = 1 + .65f * edge + bloom * (1.4f * sustain - .45f);
            float ms = bpm > 0 ? lerp(p[delayMs], std::clamp(60000 * p[beats] / bpm, 30.f, 1500.f), p[sync])
                               : p[delayMs];
            for (int j = 0; j < num; j++) {
                auto &c = ch[j];
                dry[j] = c.dry.pass(raw[j], latency);
                mon[j] = c.monitor.pass(det[j], latency);
                float aligned = c.mid.pass(x[j], latency);
                float sat = c.saturation.run(x[j], gain(p[drive]), false);
                center[j] = lerp(aligned, sat, p[satOn] * strength);
                float d = c.parallel.pass(x[j] * gain(6 - denGR), latency) * gain(-16) * p[density] * .02f *
                          (.4f + 1.2f * f);
                float exc = c.upper.run(c.bass.run(x[j]));
                float g = 1 + (.5f + f) * p[harm] * colourDrive * .14f * (1 - brightness) * (1 - unit(essEnv * 4));
                float amount = .022f * p[harm] / (1 + .018f * std::max(0.f, p[harm] - 35));
                float h = c.soft.run(c.dc.run(c.harmonics.run(exc, g, true, symmetry))) * amount *
                          (.5f + f) / (1 + 22 * env);
                float room = c.room.run(center[j], p, ms) * (1 - .78f * activity);
                sum[j] = (center[j] + room) * (1 - solo) +
                         activity * (d * send(denMute, denSolo) + h * send(harMute, harSolo));
            }
            if (num == 2) {
                sideLine.push(sideHP.run((center[0] + center[1]) * .5f));
                motion += 1 / fs;
                if (motion >= 100)
                    motion -= 100;
                float a = sideLine.tap(fs * (.013f + .00045f * p[mod] * std::sin(2 * pi * .17f * motion)));
                float b =
                    sideLine.tap(fs * (.021f + .00058f * p[mod] * std::sin(2 * pi * .23f * motion + 1)));
                float side = .005f * (a - b) * p[width] * send(widMute, widSolo);
                cPower = lerp(cPower, sq(.5f * (center[0] + center[1])), slew);
                sPower = lerp(sPower, side * side, slew);
                sideGain =
                    lerp(sideGain, std::min(1.f, std::sqrt(.32f * cPower / (sPower + 1e-12f))), fall);
                sum[0] += side * sideGain;
                sum[1] -= side * sideGain;
            }
            float ip = 0, op = 0;
            for (int j = 0; j < num; j++) {
                ip += sq(dry[j]);
                op += sq(sum[j]);
            }
            if (active > .5f && solo < .01f && p[listen] < .01f && wet > .01f && ip > 1e-7f) {
                inPow = lerp(inPow, ip, slow);
                outPow = lerp(outPow, op, slow);
                compensation = lerp(compensation,
                                    std::clamp(.5f * db(inPow / (outPow + 1e-10f)), -6.f, 6.f), autoRate);
            }
            for (int j = 0; j < num; j++) {
                float y = lerp(sum[j] * gain(compensation * p[match] * wet), mon[j], p[listen]);
                float v = lerp(dry[j], y, wet * p[mix] * .01f * (1 - p[compare])) * gain(p[output]);
                audio[j][i] = v;
                outPeak = std::max(outPeak, std::abs(v));
            }
        }
    }
};
} // namespace vox

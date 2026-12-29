// Mayhemz: one effect slot. 31 effects that share one ring of recorded sound, one set of filters and one reverb.
//
// SPDX-License-Identifier: MIT
//
// The slot always records its input into the ring, so an echo or a loop can catch what was played just BEFORE the finger
// came down. A loop stops the recording while it runs. run() works on at most 16 frames at a time: coefficients are worked
// out once per call, only delay reads, oscillators and filters run per sample. No allocation after the constructor.
#pragma once
#include "mh_params.h"
#include "dsp/math.h"
#include <algorithm>
#include <cmath>
#include <vector>
namespace mh {
using mpc::clamp;
constexpr float kPi = 3.14159265f;
inline float sat(float x) { return clamp(x, 0.0f, 1.0f); }
inline float tanhish(float x) { x = clamp(x, -3.0f, 3.0f); return x * (27 + x * x) / (27 + 9 * x * x); }
inline float lim(float x) { return x > 1 ? 1 + 0.5f * tanhish((x - 1) * 2) : x < -1 ? -1 + 0.5f * tanhish((x + 1) * 2) : x; }   // untouched under full scale, never over 1.5
inline float sine(float p) { p -= std::floor(p); return mpc::dsp::fastSin01(p); }
inline float frac(float x) { return x - std::floor(x); }
inline uint32_t step(uint32_t& s) { return s = s * 1664525u + 1013904223u; }
inline float noise(uint32_t& s) { return float(int32_t(step(s))) * 4.6566e-10f; }

struct Svf {                                            // trapezoidal state variable filter
    float a = 0, b = 0, low = 0, band = 0, high = 0;
    void run(float x, float g, float k) { const float d = 1 / (1 + g * (g + k)); band = (a + g * (x - b)) * d; low = b + g * band; high = x - k * band - low; a = 2 * band - a; b = 2 * low - b; }
    void clear() { a = b = low = band = high = 0; }
};

// The shared settings of a run() call.
struct Now {
    float sr = 44100, x = 0.5f, y = 0.5f, synth = 0.6f; double beat = 0, perSample = 0;     // beat: song place in quarter notes
    int key = 0, scale = 5, octaves = 2; bool on = false, struck = false;                   // struck: the finger has just come down
};

inline float noteAt(const Now& n, float x, float root) {                    // MIDI note for a place left to right
    static const uint16_t mask[] = {0, 0xFFF, 0xAB5, 0x5AD, 0x295, 0x4A9, 0x4E9, 0x6AD, 0x9AD, 0x081};
    const float at = x * 12.0f * float(n.octaves); if (n.scale <= 0) return root + float(n.key) + at;
    const uint16_t m = mask[clamp(n.scale, 0, 9)]; int best = 0; float d = 99;
    for (int s = 0; s <= 12 * n.octaves; s++) if (m >> (s % 12) & 1) { const float e = std::fabs(float(s) - at); if (e < d) { d = e; best = s; } }
    return root + float(n.key + best);
}
inline float hz(float note) { return 440.0f * std::exp2((note - 69) / 12); }

class Slot {
  public:
    static constexpr int SIZE = 1 << 18, MASK = SIZE - 1, LINES = 8, LMASK = 8191;
    Slot() : ring(size_t(SIZE) * 2), rev(size_t(LINES) * (LMASK + 1)) {}
    void wipe() { std::fill(ring.begin(), ring.end(), 0.0f); std::fill(rev.begin(), rev.end(), 0.0f); w = 0; clearLight(); }
    // everything but the big memories: safe in the callback
    void clearLight() {
        for (auto& f : sv) f.clear();
        for (auto& f : ap) f = 0;
        for (auto& f : lp) f = 0;
        for (auto& f : env) f = 0;
        phase = phase2 = lfo = held = 0; heldL = heldR = 0; fbL = fbR = 0; gate = 1; delay = 0; speed = 1; fade = 0; glideNote = -1; tapA = tapB = 0; tapX = 1; index = -1; e = 0; revGain = 0;
        for (auto& g : grain) g = Grain();
    }
    int type = 0;

    void run(const float* inL, const float* inR, float* L, float* R, int n, const Now& c) {
        const float sr = c.sr, x = c.x, y = c.y, top = 0.45f * sr;
        auto g = [&](float f) { return std::tan(kPi * clamp(f, 20.0f, top) / sr); };
        auto record = [&](int i, float a, float b) { ring[size_t(w) * 2] = a; ring[size_t(w) * 2 + 1] = b; w = (w + 1) & MASK; (void)i; };
        const float beatLen = c.perSample > 0 ? float(1 / c.perSample) : 0.5f * sr;     // samples in a quarter note
        switch (type) {
        case fLowPass: case fHighPass: case fBandPass: case fDJFilter: {
            float f, k = 1.9f - 1.78f * y; int mode = type - fLowPass;
            if (type == fBandPass) { f = 80 * std::exp2(x * 7.4f); k = 1.6f - 1.5f * y; }
            else if (type == fDJFilter) {                // the middle is open; left closes from the top, right from the bottom
                const float d = 2 * x - 1; mode = d < 0 ? 0 : 1; const float a = std::fabs(d);
                if (a < 0.03f) { f = mode ? 20.0f : top; k = 1.9f; } else f = mode ? 20 * std::exp2(a * 8.8f) : 18000 * std::exp2(-a * 8.6f);
            }
            else if (type == fHighPass) f = 25 * std::exp2(x * 8.8f);
            else f = 55 * std::exp2(x * 8.35f);
            const float gg = g(f), trim = 1 - 0.35f * y;
            for (int i = 0; i < n; i++) for (int s = 0; s < 2; s++) {
                const float in = s ? inR[i] : inL[i]; Svf &a = sv[s], &b = sv[2 + s];
                a.run(in, gg, 1.6f); const float m = mode == 0 ? a.low : mode == 1 ? a.high : a.band * 1.6f;
                b.run(m, gg, k); const float o = mode == 0 ? b.low : mode == 1 ? b.high : b.band * (k + 0.25f);
                (s ? R : L)[i] = tanhish(o * trim * 0.8f) * 1.25f; record2(s, in);
            }
            break; }
        case fVowel: {
            static const float F[5][3] = {{730, 1090, 2440}, {530, 1840, 2480}, {270, 2290, 3010}, {570, 840, 2410}, {300, 870, 2240}};
            const float at = x * 3.999f; const int v = int(at); const float t = at - float(v), size = std::exp2((y - 0.5f) * 1.4f); float gg[3];
            for (int q = 0; q < 3; q++) gg[q] = g((F[v][q] + (F[v + 1][q] - F[v][q]) * t) * size);
            for (int i = 0; i < n; i++) for (int s = 0; s < 2; s++) {
                const float in = s ? inR[i] : inL[i]; float o = 0.12f * in; static const float lev[3] = {0.40f, 0.34f, 0.24f};
                for (int q = 0; q < 3; q++) { Svf& f = sv[s * 3 + q]; f.run(in, gg[q], 0.14f); o += f.band * lev[q]; }
                (s ? R : L)[i] = tanhish(o); record2(s, in);
            }
            break; }
        case fDecimator: {
            const float inc = std::exp2(-x * 6.6f), q = std::exp2(15 - 13.2f * y), iq = 1 / q;
            for (int i = 0; i < n; i++) { held += inc; if (held >= 1) { held -= 1; heldL = std::floor(inL[i] * q + 0.5f) * iq; heldR = std::floor(inR[i] * q + 0.5f) * iq; } L[i] = heldL; R[i] = heldR; record(i, inL[i], inR[i]); }
            break; }
        case fDistortion: {
            const float drive = std::exp2(y * 6.2f), gg = g(300 * std::exp2(x * 5.8f)), out = 0.8f * std::exp2(-2.1f * y);
            for (int i = 0; i < n; i++) for (int s = 0; s < 2; s++) { const float in = s ? inR[i] : inL[i]; sv[s].run(tanhish(in * drive + 0.12f * y) - tanhish(0.12f * y), gg, 1.1f); (s ? R : L)[i] = sv[s].low * out; record2(s, in); }
            break; }
        case fRingMod: {
            const float inc = 20 * std::exp2(x * 7.6f) / sr;
            for (int i = 0; i < n; i++) { phase = frac(phase + inc); const float m = 1 - y + y * 1.35f * sine(phase); L[i] = inL[i] * m; R[i] = inR[i] * m; record(i, inL[i], inR[i]); }
            break; }
        case fFlanger: {
            const float fb = 0.93f * y, want = 0.00025f * std::exp2((1 - x) * 5.4f) * sr;
            for (int i = 0; i < n; i++) {
                lfo = frac(lfo + 0.13f / sr); delay += 0.004f * (want * (1 + 0.18f * sine(lfo)) - delay);
                record(i, lim(inL[i] + fb * fbL), lim(inR[i] + fb * fbR)); fbL = back(0, delay + 1); fbR = back(1, delay * 1.06f + 1);
                const float t = 0.72f - 0.30f * y; L[i] = (inL[i] + fbL) * t; R[i] = (inR[i] + fbR) * t;
            }
            break; }
        case fPhaser: {
            lfo = frac(lfo + 0.16f * float(n) / sr); const float fb = 0.88f * y; float c1[2];
            for (int s = 0; s < 2; s++) { const float t = g(110 * std::exp2(x * 5.6f + 0.55f * sine(lfo + 0.12f * float(s)))); c1[s] = (t - 1) / (t + 1); }
            for (int i = 0; i < n; i++) for (int s = 0; s < 2; s++) {
                const float in = s ? inR[i] : inL[i]; float v = in + fb * (s ? fbR : fbL); float* z = ap + 6 * s;
                for (int q = 0; q < 6; q++) { const float o = c1[s] * v + z[q]; z[q] = v - c1[s] * o; v = o; }
                v = lim(v); (s ? fbR : fbL) = v; (s ? R : L)[i] = (in + v) * (0.70f - 0.27f * y); record2(s, in);
            }
            break; }
        case fChorus: {
            const float inc = 0.08f * std::exp2(x * 6.4f) / sr, amp = (0.0004f + 0.0062f * y / (1 + 5 * x)) * sr, mid = 0.009f * sr;
            for (int i = 0; i < n; i++) { lfo = frac(lfo + inc); record(i, inL[i], inR[i]); const float a = sine(lfo), b = sine(lfo + 0.25f); L[i] = 0.72f * inL[i] + 0.6f * back(0, mid + amp * a) - 0.0f * b; R[i] = 0.72f * inR[i] + 0.6f * back(1, mid + amp * b); }
            break; }
        case fPitchShift: {
            const float r = std::exp2(std::floor(x * 24 + 0.5f - 12) / 12), len = 0.055f * sr, inc = (1 - r) / len, wet = sat(y * 1.6f), dry = 1 - sat(y * 1.6f - 0.6f);
            for (int i = 0; i < n; i++) {
                record(i, inL[i], inR[i]); phase = frac(phase + inc); const float p2 = frac(phase + 0.5f), f = 0.5f - 0.5f * sine(phase + 0.25f), a = phase * len + 2, b = p2 * len + 2;
                L[i] = dry * inL[i] + wet * (f * back(0, a) + (1 - f) * back(0, b)); R[i] = dry * inR[i] + wet * (f * back(1, a) + (1 - f) * back(1, b));
            }
            break; }
        case fSlicer: case fWobble: case fAutoPan: {
            static const float len[8] = {2, 1, 0.75f, 0.5f, 1 / 3.0f, 0.25f, 1 / 6.0f, 0.125f};
            const double l = len[std::min(7, int(x * 8))]; const float slew = 1 - std::exp(-1 / (0.0012f * sr));
            if (type == fWobble) {
                const float p = float(c.beat / l - std::floor(c.beat / l)), gg = g(90 * std::exp2((0.5f + 0.5f * sine(p + 0.75f)) * (2.2f + 5.2f * y)));
                gate += (gg - gate) * 0.6f; for (int i = 0; i < n; i++) for (int s = 0; s < 2; s++) { const float in = s ? inR[i] : inL[i]; sv[s].run(in, gate, 0.45f); sv[2 + s].run(sv[s].low, gate, 1.2f); (s ? R : L)[i] = tanhish(sv[2 + s].low * 0.8f) * 1.25f; record2(s, in); }
                break;
            }
            for (int i = 0; i < n; i++) {
                const double q = (c.beat + c.perSample * i) / l; const float p = float(q - std::floor(q));
                if (type == fSlicer) { gate += slew * ((p < 0.92f - 0.8f * y ? 1.0f : 0.0f) - gate); L[i] = inL[i] * gate; R[i] = inR[i] * gate; }
                else { const float s = y * sine(p); L[i] = inL[i] * (1 - std::max(0.0f, s)); R[i] = inR[i] * (1 + std::min(0.0f, s)); }
                record(i, inL[i], inR[i]);
            }
            break; }
        case fEcho: case fPingPong: case fReverseEcho: {
            static const float len[9] = {0.25f, 1 / 3.0f, 0.5f, 2 / 3.0f, 0.75f, 1, 1.5f, 2, 3};
            const float want = std::min(float(SIZE - 64) * (type == fReverseEcho ? 0.45f : 0.95f), len[std::min(8, int(x * 9))] * beatLen), fb = c.on ? 0.92f * y : 0.0f, lev = 0.34f + 0.22f * y;
            if (tapA <= 0) { tapA = tapB = want; tapX = 1; }
            if (tapX >= 1 && std::fabs(want - tapB) > 1) { tapA = tapB; tapB = want; tapX = 0; }
            const float inc = 1 / (0.03f * sr);
            for (int i = 0; i < n; i++) {
                float a, b;
                if (type == fReverseEcho) {              // two windows that read backwards, half a turn apart
                    phase += 1 / tapB; if (phase >= 1) phase -= 1; const float p2 = frac(phase + 0.5f), f = 0.5f - 0.5f * sine(phase + 0.25f);
                    a = f * back(0, 2 * phase * tapB + 1) + (1 - f) * back(0, 2 * p2 * tapB + 1); b = f * back(1, 2 * phase * tapB + 1) + (1 - f) * back(1, 2 * p2 * tapB + 1); if (tapX < 1) tapX = 1;
                } else {
                    a = back(0, tapB); b = back(1, tapB); if (tapX < 1) { a = tapX * a + (1 - tapX) * back(0, tapA); b = tapX * b + (1 - tapX) * back(1, tapA); tapX += inc; }
                }
                lp[0] += 0.42f * (a - lp[0]); lp[1] += 0.42f * (b - lp[1]);
                if (type == fPingPong) record(i, lim(0.5f * (inL[i] + inR[i]) * 1.2f + fb * lp[1]), lim(fb > 0 ? 0.97f * lp[0] : inR[i]));
                else if (type == fReverseEcho) record(i, lim(inL[i] + 0.8f * fb * lp[0]), lim(inR[i] + 0.8f * fb * lp[1]));
                else record(i, lim(inL[i] + fb * lp[0]), lim(inR[i] + fb * lp[1]));
                L[i] = inL[i] * (1 - 0.25f * y) + lev * a; R[i] = inR[i] * (1 - 0.25f * y) + lev * b;
            }
            break; }
        case fTapeEcho: {
            const float want = std::min(float(SIZE) * 0.9f, 0.045f * std::exp2(x * 4.4f) * sr), fb = c.on ? 1.04f * y : 0.0f, k = 1 - std::exp(-1 / (0.09f * sr)), lev = 0.38f + 0.14f * y; if (delay <= 0) delay = want;
            for (int i = 0; i < n; i++) {
                lfo = frac(lfo + 0.7f / sr); delay += k * (want - delay); const float d = delay * (1 + 0.0022f * sine(lfo)) + 1, a = back(0, d), b = back(1, d);
                lp[0] += 0.28f * (a - lp[0]); lp[1] += 0.28f * (b - lp[1]); lp[2] += 0.012f * (lp[0] - lp[2]); lp[3] += 0.012f * (lp[1] - lp[3]);
                record(i, tanhish(inL[i] + fb * 1.12f * (lp[0] - lp[2])), tanhish(inR[i] + fb * 1.12f * (lp[1] - lp[3]))); L[i] = inL[i] * (1 - 0.25f * y) + lev * a; R[i] = inR[i] * (1 - 0.25f * y) + lev * b;
            }
            break; }
        case fLooper: case fReverseLoop: case fPitchLoop: {
            static const float len[8] = {4, 2, 1, 0.5f, 0.25f, 0.125f, 0.0625f, 0.03125f};
            if (!c.on && fade <= 0 && index < 0) { for (int i = 0; i < n; i++) { record(i, inL[i], inR[i]); L[i] = inL[i]; R[i] = inR[i]; } break; }
            const int want = std::min(7, int(x * 8)); const float span = std::min(float(SIZE) * 0.9f, len[want] * beatLen);
            const float rate = type == fPitchLoop ? std::exp2(std::floor(y * 24 + 0.5f - 12) / 12) : 1.0f, gg = type == fPitchLoop ? 0 : g(180 * std::exp2(y * 7.2f)); const bool rv = type == fReverseLoop;
            if (c.struck || index < 0) { index = want; e = 0; pos = rv ? -1 : -span; fade = 0; }
            else if (want != index) { index = want; jump(rv ? -1 - std::fmod(e, span) : -span + std::fmod(e, span)); }
            for (int i = 0; i < n; i++) {
                float a = at(0, pos), b = at(1, pos);
                if (fade > 0) { const float t = fade * (1.0f / 160); a += t * (at(0, old) - a); b += t * (at(1, old) - b); old += rv ? -rate : rate; fade -= 1; }
                pos += rv ? -rate : rate; e += 1; if (!rv && pos >= -1) jump(pos - span); else if (rv && pos <= -span) jump(pos + span - 1);
                if (gg > 0) { sv[0].run(a, gg, 0.8f); sv[1].run(b, gg, 0.8f); a = sv[0].low; b = sv[1].low; }
                L[i] = a; R[i] = b;
            }
            break; }
        case fGrainShift: case fFreeze: {
            if (!c.on && index < 0) { for (int i = 0; i < n; i++) { record(i, inL[i], inR[i]); L[i] = inL[i]; R[i] = inR[i]; } break; }
            if (c.struck || index < 0) { index = 0; phase = 0; grainSpan = 0; for (int q = 0; q < 4; q++) { grain[q].at = float(q) * 0.25f; grain[q].from = -1; } }
            const bool fr = type == fFreeze; const float span = (fr ? 0.16f : 0.012f * std::exp2((1 - x) * 4.6f)) * sr, inc = 1 / span, gg = fr ? g(200 * std::exp2(y * 6.6f)) : 0; const int voices = fr ? 4 : 2;
            if (grainSpan > 0 && grainSpan != span) for (auto& v : grain) if (v.from != -1) v.from += v.at * (grainSpan - span);     // the size moves, the reading place does not
            grainSpan = span;
            for (int i = 0; i < n; i++) {
                float a = 0, b = 0;
                for (int q = 0; q < voices; q++) {
                    Grain& v = grain[q]; if (v.from == -1) { if (!fr) v.at = float(q) * 0.5f; fresh(v, fr, x, y, span, sr); }
                    const float win = 0.5f - 0.5f * sine(v.at + 0.25f), p = v.from + v.at * span; a += win * at(0, p); b += win * at(1, p);
                    v.at += inc; if (v.at >= 1) { v.at -= 1; fresh(v, fr, x, y, span, sr); }
                }
                if (fr) { a *= 0.72f; b *= 0.72f; sv[0].run(a, gg, 1.2f); sv[1].run(b, gg, 1.2f); a = sv[0].low; b = sv[1].low; }
                L[i] = a; R[i] = b;
            }
            break; }
        case fBrake: {
            if (c.struck) { speed = 1; delay = 1; } const float k = 1 - std::exp(-3.2f / ((0.12f + 2.6f * x * x) * sr)), end = y < 0.04f ? 0.0f : y * 0.96f;
            for (int i = 0; i < n; i++) {
                record(i, inL[i], inR[i]); if (!c.on) { L[i] = back(0, std::max(1.0f, delay)); R[i] = back(1, std::max(1.0f, delay)); continue; }
                speed += k * (end - speed); delay = std::min(delay + 1 - speed, float(SIZE - 64)); const float v = sat(speed * 14 - 0.05f), room = sat((float(SIZE - 64) - delay) * 0.001f);
                L[i] = back(0, delay) * v * room; R[i] = back(1, delay) * v * room;
            }
            break; }
        case fReverb: case fBigSpace: {
            static const int base[LINES] = {1433, 1601, 1867, 2053, 2251, 2399, 2617, 2797}; const bool big = type == fBigSpace;
            const float scale = std::min(2.9f, (big ? 1.45f : 0.62f + 0.6f * x) * sr / 44100), secs = big ? 2.5f * std::exp2(y * 5.5f) : 0.35f * std::exp2(x * 4.2f), damp = big ? 0.06f + 0.6f * x : 0.42f;
            if (revGain <= 0) revSize = scale; revSize += 0.02f * (scale - revSize); int len[LINES]; float fb[LINES]; const float wetIn = c.on ? 1.0f : 0.0f;
            for (int q = 0; q < LINES; q++) { len[q] = std::min(LMASK - 2, int(float(base[q]) * revSize)); fb[q] = big && y > 0.97f ? 0.9998f : std::exp(-6.9f * float(len[q]) / (secs * sr)); }
            const float lev = big ? 0.42f : 0.95f * y, dry = big ? 0.7f : 1 - 0.55f * y;
            for (int i = 0; i < n; i++) {
                revGain += 0.0004f * (1 - revGain); float v[LINES], sum = 0;       // old sound in the lines fades in, never jumps in
                for (int q = 0; q < LINES; q++) { const float r = rev[size_t(q * (LMASK + 1) + ((rw - len[q]) & LMASK))]; lp[q] += damp * (r - lp[q]); v[q] = lp[q] * fb[q]; sum += v[q]; }
                sum *= 0.25f; for (int q = 0; q < LINES; q++) rev[size_t(q * (LMASK + 1) + rw)] = lim(v[q] - sum + 0.42f * wetIn * (q & 1 ? inR[i] : inL[i]));
                rw = (rw + 1) & LMASK; const float a = v[0] - v[2] + v[4] - v[6], b = v[1] - v[3] + v[5] - v[7];
                L[i] = dry * inL[i] + lev * revGain * a; R[i] = dry * inR[i] + lev * revGain * b; record(i, inL[i], inR[i]);
            }
            break; }
        case fVocoder: {
            constexpr int B = 10; const float note = hz(noteAt(c, x, 36)), inc = note / sr, shift = std::exp2((y - 0.5f) * 1.6f); float ga[B], gb[B];
            for (int q = 0; q < B; q++) { const float f = 140 * std::exp2(float(q) * 0.62f); ga[q] = g(f); gb[q] = g(f * shift); }
            const float up = 1 - std::exp(-1 / (0.004f * sr)), down = 1 - std::exp(-1 / (0.03f * sr));
            for (int i = 0; i < n; i++) {
                const float in = 0.5f * (inL[i] + inR[i]), s1 = saw(phase, inc), s2 = saw(phase2, inc * 1.006f), car = 0.42f * (s1 + s2) + 0.10f * noise(seed); float o = 0;
                for (int q = 0; q < B; q++) { sv[q].run(in, ga[q], 0.28f); const float m = std::fabs(sv[q].band); env[q] += (m > env[q] ? up : down) * (m - env[q]); car10[q].run(car, gb[q], 0.28f); o += car10[q].band * env[q]; }
                o = tanhish(o * (0.36f + 0.64f * c.synth)); L[i] = R[i] = o; record(i, inL[i], inR[i]);
            }
            break; }
        case fLeadSynth: case fSiren: case fNoiseSweep: {
            const float lev = c.synth * c.synth;
            if (type == fNoiseSweep) { const float gg = g(120 * std::exp2(x * 7)), a = lev * (0.15f + 0.85f * y);
                for (int i = 0; i < n; i++) for (int s = 0; s < 2; s++) { sv[s].run(noise(seed), gg, 0.35f); const float in = s ? inR[i] : inL[i]; (s ? R : L)[i] = in + a * 0.42f * tanhish(sv[s].band); record2(s, in); } break; }
            float note = type == fSiren ? 40 + 50 * x : noteAt(c, x, 48);
            if (type == fSiren) { lfo = frac(lfo + 0.25f * std::exp2(y * 6) * float(n) / sr); note += 9 * (1 - 2 * std::fabs(2 * lfo - 1)); }
            if (glideNote < 0 || c.struck) glideNote = note; glideNote += (note - glideNote) * (type == fSiren ? 0.35f : 0.09f);
            const float inc = hz(glideNote) / sr, gg = g(type == fSiren ? 3800 : 180 * std::exp2(y * 6.3f));
            for (int i = 0; i < n; i++) {
                const float a = saw(phase, inc), b = saw(phase2, inc * 1.007f); sv[0].run(0.5f * (a + b), gg, 0.5f); const float o = lev * 0.6f * tanhish(1.3f * sv[0].low);
                L[i] = inL[i] + o; R[i] = inR[i] + o; record(i, inL[i], inR[i]);
            }
            break; }
        default: for (int i = 0; i < n; i++) { L[i] = inL[i]; R[i] = inR[i]; record(i, inL[i], inR[i]); }
        }
        if (!c.on && !(type >= fLooper && type <= fFreeze)) index = -1;
    }
    // the loop or grain has faded out: record again
    void letGo() { index = -1; fade = 0; }
    void quietRecord(const float* inL, const float* inR, int n) { for (int i = 0; i < n; i++) { ring[size_t(w) * 2] = inL[i]; ring[size_t(w) * 2 + 1] = inR[i]; w = (w + 1) & MASK; } }

  private:
    struct Grain { float at = 0, from = -1; };
    std::vector<float> ring, rev; int w = 0, rw = 0; Svf sv[10], car10[10]; float ap[12] = {}, lp[8] = {}, env[10] = {};
    float phase = 0, phase2 = 0, lfo = 0, held = 0, heldL = 0, heldR = 0, fbL = 0, fbR = 0, gate = 1, delay = 0, speed = 1, fade = 0, glideNote = -1, tapA = 0, tapB = 0, tapX = 1, pos = 0, old = 0, e = 0, revGain = 0, revSize = 1, grainSpan = 0;
    int index = -1; uint32_t seed = 0x1234567; Grain grain[4];
    void record2(int s, float in) { ring[size_t(w) * 2 + size_t(s)] = in; if (s) w = (w + 1) & MASK; }
    float back(int s, float d) const { d = clamp(d, 1.0f, float(SIZE - 4)); const int k = int(d); const float f = d - float(k); const float a = ring[size_t((w - k) & MASK) * 2 + size_t(s)], b = ring[size_t((w - k - 1) & MASK) * 2 + size_t(s)]; return a + f * (b - a); }
    float at(int s, float p) const { return back(s, -p); }                    // p < 0: a place in the stopped recording
    void jump(float to) { old = pos; pos = to; fade = 160; }                  // an old and a new reader cross over: no click
    void fresh(Grain& v, bool fr, float x, float y, float span, float sr) { const float r = 0.5f + 0.5f * noise(seed); v.from = -span - 2 - (fr ? r * (0.02f + 0.5f * x) * sr : (1 - y) * 1.5f * sr); }
    static float saw(float& p, float inc) { p += inc; if (p >= 1) p -= 1; float s = 2 * p - 1; if (p < inc) { const float t = p / inc; s -= t + t - t * t - 1; } else if (p > 1 - inc) { const float t = (p - 1) / inc; s -= t * t + t + t + 1; } return s; }
};
}

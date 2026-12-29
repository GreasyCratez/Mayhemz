// Mayhemz: the sound path.
//
// SPDX-License-Identifier: MIT
//
//   in -> (Mute) -> split at Keep Low -> effect A -> effect B -> effect C (or side by side) -> Tail -> + the lows -> Volume
//
// Every slot fades between its input and its effect: Rise when the finger comes down, Release when it lifts. While nothing
// is touched the slots only record (a slot switched off by its key A, B or C does the same, after a 6 ms fade), and with no tail left the output is the input, bit for bit (times Volume).
#pragma once
#include "mh_fx.h"
namespace mh {
constexpr int CHUNK = 16;
struct SlotCtl { int type = 0, axes = 0, flip = 0, when = 0; float depth = 1; bool live = true; };     // live: the key A, B or C
struct Ctl {
    float sr = 44100, x = 0.5f, y = 0.5f, depth = 1, tail = 0, rise = 8, release = 40, glide = 25, tailBeats = 0.75f, tone = 0.6f, wide = 0.5f, low = 0, synth = 0.6f;
    double beat = 0, bpm = 120; bool on = false, mute = false, parallel = false; int key = 0, scale = 5, octaves = 2; SlotCtl s[3];
};
class Engine {
  public:
    static constexpr int TSIZE = 1 << 17, TMASK = TSIZE - 1;
    Ctl c;
    Engine() : line(size_t(TSIZE) * 2) {}
    void wipe() { for (auto& s : slot) s.wipe(); std::fill(line.begin(), line.end(), 0.0f); light(); }
    void light() { for (int k = 0; k < 3; k++) { slot[k].clearLight(); slot[k].type = 0; env[k] = 0; swap[k] = 1; was[k] = false; dep[k] = c.s[k].depth * c.depth; } open = 1; ring = 0; feed = 0; loud = 0; lowL = lowR = low2L = low2R = 0; tl = tr = hl = hr = 0; tapA = 0; tapX = 1; x = c.x; y = c.y; idle = true; }
    float px() const { return x; }
    float py() const { return y; }
    bool sounding() const { return !idle; }

    void run(float* L, float* R, int n) {               // in place, n <= CHUNK
        const float sr = c.sr, k = 1 - std::exp(-float(n) * 1000 / (c.glide * sr));
        const bool began = c.on && !lastOn; lastOn = c.on;
        if (began) { x = c.x; y = c.y; } else { x += k * (c.x - x); y += k * (c.y - y); }        // a new touch starts where the finger is
        float dryL[CHUNK], dryR[CHUNK], bL[CHUNK], bR[CHUNK]; const float mk = 1 - std::exp(-1 / (0.003f * sr)), muted = c.mute ? 0.0f : 1.0f;
        for (int i = 0; i < n; i++) { if (open != muted) { open += mk * (muted - open); if (std::fabs(open - muted) < 1e-4f) open = muted; } if (open != 1) { L[i] *= open; R[i] *= open; } dryL[i] = L[i]; dryR[i] = R[i]; }
        const bool split = c.low >= 20; float loL[CHUNK] = {}, loR[CHUNK] = {};
        if (split) { const float a = 1 - std::exp(-2 * kPi * c.low / sr); for (int i = 0; i < n; i++) { lowL += a * (L[i] - lowL); lowR += a * (R[i] - lowR); low2L += a * (lowL - low2L); low2R += a * (lowR - low2R); loL[i] = low2L; loR[i] = low2R; } }
        bool any = false;
        for (int i = 0; i < n; i++) { L[i] -= loL[i]; R[i] -= loR[i]; bL[i] = L[i]; bR[i] = R[i]; }
        float sumL[CHUNK] = {}, sumR[CHUNK] = {}; const float up = float(n) * 1000 / (c.rise * sr), down = float(n) * 1000 / (c.release * sr), sw = float(n) / (0.006f * sr);
        for (int s = 0; s < 3; s++) {
            const SlotCtl& q = c.s[s]; const bool on = q.live && (q.when == 1 || (q.when == 0 && c.on)), struck = on && !was[s]; was[s] = on;
            const bool change = slot[s].type != q.type; float from = env[s] * swap[s];
            if (change && from <= 0) { slot[s].clearLight(); slot[s].type = q.type; }
            const bool ready = slot[s].type == q.type; const bool fresh = change && ready;
            swap[s] = sat(swap[s] + (ready && q.live ? sw : -sw)); env[s] = sat(env[s] + (on ? up : -down)); const float to = env[s] * swap[s], want = q.depth * c.depth, d0 = dep[s]; dep[s] += 0.12f * (want - dep[s]); if (std::fabs(want - dep[s]) < 1e-5f) dep[s] = want;
            const float *iL = c.parallel ? bL : L, *iR = c.parallel ? bR : R;
            if (!slot[s].type || (from <= 0 && to <= 0)) { slot[s].letGo(); slot[s].quietRecord(iL, iR, n); continue; }
            any = true; Now now; now.sr = sr; now.on = on; now.struck = struck || (fresh && on); now.synth = c.synth; now.beat = c.beat; now.perSample = c.bpm / (60.0 * sr); now.key = c.key; now.scale = c.scale; now.octaves = c.octaves;
            float a = x, b = y; if (q.axes == 1) std::swap(a, b); else if (q.axes == 2) b = 0.5f; else if (q.axes == 3) { a = 0.5f; }
            if (q.flip & 1) a = 1 - a; if (q.flip & 2) b = 1 - b; now.x = sat(a); now.y = sat(b);
            float oL[CHUNK], oR[CHUNK]; slot[s].run(iL, iR, oL, oR, n, now);
            for (int i = 0; i < n; i++) {
                const float t = float(i + 1) / float(n), w = (from + (to - from) * t) * (d0 + (dep[s] - d0) * t), eL = w * (lim(oL[i]) - iL[i]), eR = w * (lim(oR[i]) - iR[i]);
                if (c.parallel) { sumL[i] += eL; sumR[i] += eR; } else { L[i] += eL; R[i] += eR; }
            }
        }
        if (c.parallel && any) for (int i = 0; i < n; i++) { L[i] += sumL[i]; R[i] += sumR[i]; }
        for (int i = 0; i < n; i++) { L[i] += loL[i]; R[i] += loR[i]; }
        if (!any) for (int i = 0; i < n; i++) { L[i] = dryL[i]; R[i] = dryR[i]; }
        const bool rang = echo(L, R, dryL, dryR, n); idle = !any && !rang && open == 1;
    }

  private:
    // The Tail: while the finger is down it only listens to what the effects did; when the finger lifts it echoes that away.
    bool echo(float* L, float* R, const float* dL, const float* dR, int n) {
        const float sr = c.sr, want = clamp(float(c.tailBeats * 60 / c.bpm) * sr, 64.0f, float(TSIZE - 8)), inOn = c.on ? 1.0f : 0.0f, outOn = c.on || c.tail < 0.005f ? 0.0f : std::sqrt(c.tail) * 0.9f;
        if (c.on) ring = c.tail < 0.005f ? 0 : 12 * sr; if (ring <= 0) { feed = 0; loud = 0; return false; }
        if (tapA <= 0) { tapA = tapB = want; } if (tapX >= 1 && std::fabs(want - tapB) > 1) { tapA = tapB; tapB = want; tapX = 0; }
        const float k = 1 - std::exp(-1 / (0.004f * sr)), fb = 0.25f + 0.66f * c.tail, a = 0.06f + 0.9f * c.tone * c.tone, h = 0.012f, inc = 1 / (0.03f * sr); float peak = 0;
        for (int i = 0; i < n; i++) {
            feed += k * (inOn - feed); loud += k * (outOn - loud); float l = tap(0, tapB), r = tap(1, tapB); if (tapX < 1) { l = tapX * l + (1 - tapX) * tap(0, tapA); r = tapX * r + (1 - tapX) * tap(1, tapA); tapX += inc; }
            tl += a * (l - tl); tr += a * (r - tr); hl += h * (tl - hl); hr += h * (tr - hr); l = tl - hl; r = tr - hr;
            const float cl = l + c.wide * (r - l), cr = r + c.wide * (l - r), back = fb * (1 - feed); (void)dL; (void)dR;
            const float inL = feed * L[i], inR = feed * (R[i] * (1 - 0.8f * c.wide)); line[size_t(tw) * 2] = lim(inL + back * cl); line[size_t(tw) * 2 + 1] = lim(inR + back * cr); tw = (tw + 1) & TMASK;
            L[i] += loud * l; R[i] += loud * r; peak = std::max(peak, std::fabs(l) + std::fabs(r));
        }
        if (!c.on) { ring -= float(n); if (peak > 2e-4f) hush = 0; else if ((hush += float(n)) > want * 1.5f) ring = 0; } else hush = 0;
        return true;
    }
    float tap(int s, float d) const { return line[size_t((tw - int(d)) & TMASK) * 2 + size_t(s)]; }
    Slot slot[3]; float env[3] = {}, swap[3] = {1, 1, 1}, dep[3] = {1, 1, 1}; bool was[3] = {}, lastOn = false, idle = true;
    std::vector<float> line; int tw = 0; float x = 0.5f, y = 0.5f, open = 1, lowL = 0, lowR = 0, low2L = 0, low2R = 0, ring = 0, hush = 0, feed = 0, loud = 0, tl = 0, tr = 0, hl = 0, hr = 0, tapA = 0, tapB = 0, tapX = 1;
};
}

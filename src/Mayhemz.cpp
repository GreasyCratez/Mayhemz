// GreasyCratez Mayhemz: a touch pad full of effects.
//
// SPDX-License-Identifier: MIT
//
// Files: src/mh_engine.h (the sound path, at its top), src/mh_fx.h (the 31 effects), src/mh_bank.h (programs and factory
// memories, written by tools/bank.py), src/mh_params.h (the list, written by tools/panel.py; never reorder it).
//
// This file decides where the finger is and whether it is down. In this order: a finger on the pad; a recorded Motion that
// plays; X or Y being turned on a Q-Link or by automation (that counts as a touch until it has been still for a moment);
// Hold, which keeps the effects on at the last place. It also records the Motion, stores and recalls the eight memories,
// and moves the lights. Memories and the Motion are atomics, saved with the project. No threads, allocation, locks or
// I/O in process().
#include "mh_engine.h"
#include "mh_bank.h"
#include "gc_preset_report.h"

using namespace mh;

class Mayhemz : public mpc::Plugin {
  public:
    static constexpr int POINTS = 1024, MEMS = 8, SAVED = 26, SAVED1 = 23;     // SAVED1: 0.1.0, before the switches
    // what a memory holds
    static constexpr int saved[SAVED] = {kfxa, kfxb, kfxc, kdepth, kx, ky, ktail, khold, kdepa, kaxesa, kflipa, kwhena, kdepb, kaxesb, kflipb, kwhenb, kdepc, kaxesc, kflipc, kwhenc, kroute, krise, krelease, kona, konb, konc};

  private:
    Engine eng;
    std::atomic<bool> hard{true}, soft{true};
    std::atomic<float> wanted{44100};
    std::atomic<uint32_t> path[POINTS];                 // 0 = finger up, else x << 16 | y, both 1..65535
    std::atomic<float> memory[MEMS][SAVED];
    float sr = 0, volume = 1; double freeBeat = 0, recorded = 0; bool recording = false;
    float lastX = 0.5f, lastY = 0.5f, fx = 0, fy = 0, wroteX = -1, wroteY = -1, seen[kSound] = {}; bool down = false, first = true;
    int odd = 0, settle = 0, knob = 0, tick = 0, quiet = 0, tell = -1, lastPoint = -1; float trail[6] = {.5f, .5f, .5f, .5f, .5f, .5f};

    static mpc::PluginInfo info() { mpc::PluginInfo i; i.name = "Mayhemz"; i.vendor = "GreasyCratez"; i.uniqueId = MPC_FOURCC('M', 'h', 'm', 'z'); i.version = 2000; i.tailSamples = 0; return i; }
    static int pick(float v, int n) { return std::min(n - 1, std::max(0, int(v + 0.5f))); }
    static uint32_t pack(float x, float y) { return uint32_t(1 + sat(x) * 65534) << 16 | uint32_t(1 + sat(y) * 65534); }
    void send(int i, float v) { if (get(i) == v) return; set(i, v); if (quiet <= 0) notifyHostParameterChanged(i); }

    void store(int m) { for (int k = 0; k < SAVED; k++) memory[m][k].store(get(saved[k]), std::memory_order_relaxed); }
    void recall(int m) { for (int k = 0; k < SAVED; k++) { set(saved[k], memory[m][k].load(std::memory_order_relaxed)); seen[saved[k]] = get(saved[k]); } wroteX = get(kx); wroteY = get(ky); tell = 0; knob = 0; }
    void factory() { for (int m = 0; m < MEMS; m++) { for (int k = 0; k < SAVED; k++) memory[m][k].store(param(saved[k]).def, std::memory_order_relaxed); for (int j = 0; j < factoryMemory[m].count; j++) for (int k = 0; k < SAVED; k++) if (saved[k] == factoryMemory[m].values[j].id) memory[m][k].store(factoryMemory[m].values[j].value, std::memory_order_relaxed); } }

    // where the finger is this block; returns whether it is down
    bool finger(int n) {
        const float tx = getNormalised(ktx), ty = getNormalised(kty); const bool up = tx <= 0 && ty <= 0;
        if (up) { down = false; odd = 0; return false; }
        // the MPC sends X and Y one after the other, also when both go back to 0: one lone zero far from the last place is half a lift
        if (down && ((tx <= 0 && fx > 0.03f) || (ty <= 0 && fy > 0.03f)) && (odd += n) < int(0.03f * sr)) return true;
        if (!down && (tx <= 0 || ty <= 0) && (odd += n) < int(0.012f * sr)) return false;
        odd = 0; fx = tx; fy = ty; down = true; return true;
    }

    void keys() {
        const int m = pick(get(kmem), MEMS + 1);
        if (m > 0) { set(kmem, 0); if (quiet <= 0) notifyHostParameterChanged(kmem); if (get(kwrite) > 0.5f) { store(m - 1); send(kwrite, 0); } else recall(m - 1); send(kmemlit, float(m)); }
        for (int k = 0; k < 8 && tell >= 0; k++) { if (tell >= SAVED) tell = -1; else notifyHostParameterChanged(saved[tell++]); }
    }

    void lights(float x, float y, bool on, int n) {
        if (quiet > 0) { quiet -= n; return; } if ((tick -= n) > 0) return; tick = int(sr / 30);
        const float g = float(GRID), q[2] = {(std::floor(std::min(sat(x), 0.9999f) * g) + 0.5f) / g, (std::floor(std::min(sat(y), 0.9999f) * g) + 0.5f) / g};
        static const float follow[2] = {0.45f, 0.22f}; if (!(get(klit) > 0.5f)) for (int k = 0; k < 6; k++) trail[k] = k & 1 ? y : x;
        for (int k = 0; k < 2; k++) { trail[2 + 2 * k] += follow[k] * (x - trail[2 + 2 * k]); trail[3 + 2 * k] += follow[k] * (y - trail[3 + 2 * k]); }
        if (on) { send(kl1x, q[0]); send(kl1y, q[1]); for (int k = 2; k < 6; k++) send(kl1x + k, (std::floor(std::min(sat(trail[k]), 0.9999f) * g) + 0.5f) / g); }
        send(klit, on ? 1.0f : 0.0f);
    }

  public:
    Mayhemz() : mpc::Plugin(info()) {
        std::vector<float> seed; for (int j = 0; j < Count; j++) { auto d = descriptor(j); if (j >= kSound) d.automatable = false; addParam(d); seed.push_back(d.def); }
        for (const auto& pr : factoryBank) { auto p = seed; for (int j = 0; j < pr.count; j++) p[size_t(pr.values[j].id)] = pr.values[j].value; addProgram(pr.name, std::vector<float>(p.begin(), p.begin() + kSound)); }
        for (auto& p : path) p.store(0, std::memory_order_relaxed); factory();
    }
    void prepare(double rate, int) override { wanted.store(rate >= 16000 && rate <= 192000 ? float(rate) : 44100.0f, std::memory_order_release); hard.store(true, std::memory_order_release); }
    void reset() override { soft.store(true, std::memory_order_release); }

    // the memories and the motion: "MH2", 8 x 26 floats, 1024 points ("MH1" had 23 floats)
    void saveExtraState(std::vector<uint8_t>& out) override {
        auto put = [&](uint32_t v) { for (int i = 0; i < 4; i++) out.push_back(uint8_t(v >> (8 * i))); }; put(0x0032484D);
        for (auto& m : memory) for (auto& v : m) { const float f = v.load(std::memory_order_relaxed); uint32_t b; std::memcpy(&b, &f, 4); put(b); } for (auto& p : path) put(p.load(std::memory_order_relaxed));
    }
    void loadExtraState(const uint8_t* d, size_t size) override {
        if (size < 4) return; auto get32 = [&]() { uint32_t v = 0; for (int i = 0; i < 4; i++) v |= uint32_t(*d++) << (8 * i); return v; }; const uint32_t tag = get32(); const int held = tag == 0x0032484D ? SAVED : tag == 0x0031484D ? SAVED1 : 0; if (!held || size < 4u * size_t(1 + MEMS * held + POINTS)) return;
        for (auto& m : memory) for (int k = 0; k < SAVED; k++) { if (k >= held) { m[k].store(param(saved[k]).def, std::memory_order_relaxed); continue; } const uint32_t b = get32(); float f; std::memcpy(&f, &b, 4); const mpc::Param& p = param(saved[k]); m[k].store(std::isfinite(f) ? clamp(f, p.min, p.max) : p.def, std::memory_order_relaxed); }
        for (auto& p : path) p.store(get32(), std::memory_order_relaxed);
    }

    bool formatValue(int index, float value, std::string& out) override {
        char b[32]; if (index >= ktx && index < klit) { out.clear(); return true; }
        const int v = int(std::floor(value + 0.5f));
        if (index == kkeeplow && value < 20) { out = "Off"; return true; } if (index == ktail && !v) { out = "Off"; return true; }
        const std::string u = unitOf[index]; if (u.empty()) return false;
        if (u == "ms" && value >= 999.5f) { std::snprintf(b, sizeof b, "%.2f s", value * 0.001); out = b; return true; }
        out = param(index).display(value) + " " + u; return true;
    }
    const Engine& engine() const { return eng; }
    int motionPoints() const { int k = 0; for (auto& p : path) k += p.load(std::memory_order_relaxed) != 0; return k; }

    void process(mpc::ProcessContext& ctx) override {
        if (ctx.numOutputs < 1 || ctx.numInputs < 1 || ctx.numFrames < 1) return;
        const float rate = wanted.load(std::memory_order_acquire); const bool wipe = hard.exchange(false, std::memory_order_acq_rel) || rate != sr, load = soft.exchange(false, std::memory_order_acq_rel) || wipe; sr = rate;
        if (load) {                                      // a finger, a tapped key or a light is never part of a project; an armed REC or WRITE comes back lit
            for (int k = kmem; k < kmemlit; k++) set(k, param(k).def); quiet = int(sr * 2); settle = int(sr * 0.25f); down = false; knob = 0; tell = -1; recording = false; wroteX = get(kx); wroteY = get(ky); first = true;
        }
        keys();
        Ctl& c = eng.c; c.sr = sr; const int n = ctx.numFrames;
        const mpc::Transport& t = ctx.transport; const bool playing = t.valid && t.playing && t.ppqValid; c.bpm = t.tempoValid && t.bpm > 20 && t.bpm < 999 ? t.bpm : 120.0; const double per = c.bpm / (60.0 * sr);
        if (playing && std::isfinite(t.ppqPos)) freeBeat = t.ppqPos; if (!(std::fabs(freeBeat) < 1e9)) freeBeat = 0;
        static const float beats[] = {1, 2, 4, 8, 16, 32}, speeds[] = {0.25f, 0.5f, 1, 2, 4}, tails[] = {0.25f, 1 / 3.0f, 0.5f, 0.75f, 1, 1.5f, 2}, steps[] = {0, 0.125f, 0.25f, 0.5f, 1};

        // ---- a knob or automation that moves X or Y is a touch too, but not when a whole program arrives ----
        int moved = 0, tapped = -1; for (int k = 1; k < kSound; k++) { const float v = get(k); if (v != seen[k]) { moved += k != kx && k != ky; if (k >= kona && k <= konc) tapped = k - kona; seen[k] = v; } }
        const float X = get(kx) * 0.01f, Y = get(ky) * 0.01f; const bool turned = std::fabs(get(kx) - wroteX) > 1e-3f || std::fabs(get(ky) - wroteY) > 1e-3f; wroteX = get(kx); wroteY = get(ky);
        if (first || moved > 2) { settle = std::max(settle, int(sr * 0.1f)); first = false; } if (settle > 0) settle -= n; else if (turned) knob = int(sr * 0.45f); else if (knob > 0) knob -= n;

        // ---- the keys A, B, C: the display follows the last one tapped; an empty slot stays switched on, so an effect put there works at once ----
        if (tapped >= 0 && moved <= 2 && settle <= 0) { send(kslot, float(tapped)); seen[kslot] = get(kslot); }
        for (int k = 0; k < 3; k++) if (get(kfxa + k) < 0.5f && get(kona + k) < 0.5f) { send(kona + k, 1); seen[kona + k] = 1; }

        // ---- where is the finger ----
        const bool touch = finger(n); const int mode = pick(get(kmotion), 3); const double span = beats[pick(get(kmlen), 6)]; float x = lastX, y = lastY; bool on = false;
        if (touch) { x = fx; y = fy; on = true; } else if (knob > 0) { x = X; y = Y; on = true; }
        if (mode == 1) {
            if (!recording && on) { for (auto& p : path) p.store(0, std::memory_order_relaxed); recording = true; recorded = 0; lastPoint = -1; }
            if (recording) {
                const double phase = freeBeat / span; const int at = std::min(POINTS - 1, int((phase - std::floor(phase)) * POINTS)); const uint32_t v = on ? pack(x, y) : 0;
                if (lastPoint < 0) lastPoint = at; for (int k = lastPoint, g = 0; g <= POINTS; g++, k = (k + 1) % POINTS) { path[k].store(v, std::memory_order_relaxed); if (k == at) break; } lastPoint = at;
                if ((recorded += n * per) >= span * (1 - 1.0 / POINTS)) { recording = false; send(kmotion, 2); }
            }
        } else recording = false;
        if (mode == 2 && !touch && knob <= 0) {
            double b = freeBeat; const float st = steps[pick(get(kmstep), 5)]; if (st > 0) b = std::floor(b / st + 1e-6) * st;
            double turn = b * speeds[pick(get(kmspeed), 5)] / span; const int dir = pick(get(kmdir), 3); double p = turn - std::floor(turn); if (dir == 1) p = 1 - p; else if (dir == 2 && (int64_t(std::floor(turn)) & 1)) p = 1 - p;
            const uint32_t v = path[std::min(POINTS - 1, std::max(0, int(p * POINTS)))].load(std::memory_order_relaxed);
            if (v) { x = float((v >> 16) - 1) / 65534.0f; y = float((v & 0xFFFF) - 1) / 65534.0f; on = true; }
        }
        const bool gesture = on; if (!on && get(khold) > 0.5f) { on = true; if (!touch) { x = X; y = Y; } }
        if (!on) { x = lastX; y = lastY; } lastX = x; lastY = y;
        if (touch && tick - n <= 0) { send(kx, std::floor(x * 1000 + 0.5f) * 0.1f); send(ky, std::floor(y * 1000 + 0.5f) * 0.1f); wroteX = get(kx); wroteY = get(ky); }       // the knobs follow the finger
        if (touch && quiet > 0) { set(kx, x * 100); set(ky, y * 100); wroteX = get(kx); wroteY = get(ky); } (void)gesture;

        // ---- settings ----
        c.x = x; c.y = y; c.on = on; c.depth = get(kdepth) * 0.01f; c.tail = get(ktail) * 0.01f; c.rise = get(krise); c.release = get(krelease); c.glide = get(kglide); c.tailBeats = tails[pick(get(kttime), 7)]; c.tone = get(kttone) * 0.01f; c.wide = get(ktwide) * 0.01f;
        c.low = get(kkeeplow); c.synth = get(ksynth) * 0.01f; c.mute = get(kmute) > 0.5f; c.parallel = get(kroute) > 0.5f; c.key = pick(get(kkey), 12); c.scale = pick(get(kscale), 10); c.octaves = clamp(getInt(krange), 1, 4);
        for (int k = 0; k < 3; k++) { SlotCtl& s = c.s[k]; const int o = kdepa + 4 * k; s.type = pick(get(kfxa + k), FxCount); s.depth = get(o) * 0.01f; s.axes = pick(get(o + 1), 4); s.flip = pick(get(o + 2), 4); s.when = pick(get(o + 3), 3); s.live = get(kona + k) > 0.5f; }
        if (wipe) eng.wipe(); else if (load) eng.light();
        const float goal = get(kvolume) <= -39.95f ? 0.0f : std::fabs(get(kvolume)) < 0.005f ? 1.0f : std::pow(10.0f, get(kvolume) * 0.05f); if (load) volume = goal; const float vs = (goal - volume) / float(n);

        // ---- sound ----
        const float *a = ctx.inputs[0], *b = ctx.numInputs > 1 && ctx.inputs[1] ? ctx.inputs[1] : a; float *L = ctx.outputs[0], *R = ctx.numOutputs > 1 ? ctx.outputs[1] : nullptr;
        for (int i = 0; i < n; i += CHUNK) {
            const int m = std::min(CHUNK, n - i); float l[CHUNK], r[CHUNK]; for (int k = 0; k < m; k++) { l[k] = std::isfinite(a[i + k]) ? a[i + k] : 0; r[k] = std::isfinite(b[i + k]) ? b[i + k] : 0; }
            c.beat = freeBeat + per * i; eng.run(l, r, m);
            for (int k = 0; k < m; k++) { const float v = vs == 0 ? goal : volume + vs * float(i + k + 1); if (R) { L[i + k] = l[k] * v; R[i + k] = r[k] * v; } else L[i + k] = 0.5f * (l[k] + r[k]) * v; }
        }
        volume = goal; freeBeat += per * n; lights(eng.px(), eng.py(), on, n);
    }
};
constexpr int Mayhemz::saved[];
GC_PLUGIN_ENTRY(Mayhemz)

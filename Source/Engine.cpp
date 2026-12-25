#include "Engine.h"
#include <juce_dsp/juce_dsp.h>
namespace fl
{
using namespace juce; static constexpr float tau = 6.28318531f; static float cl (float v, float a = 0, float b = 1) { return v < a ? a : v > b ? b : v; }
const char* const partName[kKeys] { "Size", "Density", "Spray", "Flaw", "Pitch", "Shape", "Space", "Attack", "Release", "Drift", "Filter" }; const char* const partId[kKeys] { "size", "density", "spray", "flaw", "pitch", "shape", "space", "attack", "release", "drift", "filter" };
float grainMs (float v) { return 8 * std::pow (50.0f, v); } float grainRate (float v) { return 2 * std::pow (60.0f, v); } float semitones (float v) { return std::round (v * 48 - 24); } float attackMs (float v) { return 1 + 2500 * v * v * v; } float releaseMs (float v) { return 15 + 6000 * v * v * v; }
float driftOf (float v) { const float x = v * 2; return x <= 1 ? x : 1 + (x - 1) * 3; }      // 0 stands still, the middle is the original speed, 4 times at the end
String partText (int p, float v)
{
    switch (p) { case kSize: return String (roundToInt (grainMs (v))) + " ms"; case kDensity: { const float r = grainRate (v); return (r < 10 ? String (r, 1) : String (roundToInt (r))) + " / s"; } case kPitch: { const int s = (int) semitones (v); return (s > 0 ? String ("+") : s < 0 ? String (CharPointer_UTF8 ("\xe2\x88\x92")) : String()) + String (std::abs (s)) + " st"; } case kShape: return v < .2f ? "Sharp" : v < .45f ? "Pluck" : v < .7f ? "Even" : "Soft";
        case kAttack: { const float m = attackMs (v); return m < 1000 ? String (roundToInt (m)) + " ms" : String (m / 1000, 1) + " s"; } case kRelease: { const float m = releaseMs (v); return m < 1000 ? String (roundToInt (m)) + " ms" : String (m / 1000, 1) + " s"; } case kDrift: { const float d = driftOf (v); return d < .005f ? String ("Freeze") : String (d, 2) + " x"; }
        case kFilter: { const float d = (v - .5f) * 2; return std::abs (d) < .03f ? String ("Open") : String (d < 0 ? "Low " : "High ") + String (roundToInt (std::abs (d) * 100)); } default: return String (roundToInt (v * 100)) + " %"; }
}
Set mixed (const Settings& s, int k) { Set r; for (size_t i = 0; i < r.size(); ++i) r[i] = cl (s.all[i] + s.own[(size_t) jlimit (0, kMost - 1, k)][i]); return r; }
// ---------------------------------------------------------------- pieces
struct Svf { float a = 0, b = 0; void run (float x, float g, float k, float& lp, float& hp) { const float d = 1 / (1 + g * (g + k)), v = (a + g * (x - b)) * d, w = b + g * v; a = 2 * v - a; b = 2 * w - b; lp = w; hp = x - k * v - w; } };
struct Engine::Tables { float win[4][1025]; Tables() { for (int i = 0; i <= 1024; ++i) { const float t = (float) i / 1024; win[0][i] = jmin (1.0f, t * 60, (1 - t) * 60); win[1][i] = jmin (1.0f, t * 40) * std::pow (1 - t, 1.7f); win[2][i] = t < .2f ? .5f - .5f * std::cos (kPiF * t / .2f) : t > .8f ? .5f - .5f * std::cos (kPiF * (1 - t) / .2f) : 1.0f; win[3][i] = .5f - .5f * std::cos (tau * t); } } static constexpr float kPiF = 3.14159265f;
    float at (float shape, float t) const { const float s = cl (shape) * 2.999f; const int k = (int) s; const float f = s - (float) k, p = cl (t) * 1023.99f; const int i = (int) p; const float g = p - (float) i, a = win[k][i] + (win[k][i + 1] - win[k][i]) * g, b = win[k + 1 > 3 ? 3 : k + 1][i] + (win[k + 1 > 3 ? 3 : k + 1][i + 1] - win[k + 1 > 3 ? 3 : k + 1][i]) * g; return a + (b - a) * f; } };
struct Engine::Grain { bool on = false; double pos = 0, step = 1; int age = 0, len = 1, wait = 0, voice = 0; float l = 0, r = 0, shape = 0, send = 0; };
struct Engine::Voice { bool on = false, held = false; int slice = 0, key = 0, id = 0, age = 0, wait = 0; float vel = 0, semis = 0, env = 0; double pos = 0, next = 0, left = -1; Svf f[2]; Rng rng; int num = 0; float peak = 0, power = 0; };
struct Engine::Room
{
    std::vector<float> d[8]; int at[8] {}, len[8] {}; float lp[8] {}, dc[8] {}, ph = 0; void prepare (double sr) { static const float ms[8] { 37.3f, 43.9f, 53.1f, 61.7f, 71.3f, 79.9f, 91.3f, 101.1f }; for (int i = 0; i < 8; ++i) { len[i] = (int) (ms[i] * .001 * sr); d[i].assign ((size_t) len[i] + 64, 0); at[i] = 0; lp[i] = dc[i] = 0; } }
    void run (const float* il, const float* ir, float* l, float* r, int n, float t60, float damp, double sr)
    {
        float g[8], md[8]; ph += .6f * (float) n / (float) sr; if (ph > 1) ph -= 1; for (int i = 0; i < 8; ++i) { g[i] = std::pow (10.0f, -3 * (float) len[i] / ((float) sr * t60)); md[i] = 8 + 7 * std::sin (tau * (ph + (float) i / 8)); }
        for (int j = 0; j < n; ++j)
        {
            float v[8], w[8]; for (int i = 0; i < 8; ++i) { const int size = (int) d[i].size(); float p = (float) at[i] - (float) len[i] - md[i]; while (p < 0) p += (float) size; int k = (int) p; if (k >= size) { k = 0; p = 0; } const float f = p - (float) k, s = d[i][(size_t) k], x = s + (d[i][(size_t) (k + 1 >= size ? 0 : k + 1)] - s) * f; lp[i] += (x - lp[i]) * damp; dc[i] += (lp[i] - dc[i]) * .0012f; v[i] = (lp[i] - dc[i]) * g[i]; }
            l[j] = (v[0] + v[2] - v[4] + v[6]) * .42f; r[j] = (v[1] - v[3] + v[5] + v[7]) * .42f; for (int i = 0; i < 4; ++i) { w[i] = v[i] + v[i + 4]; w[i + 4] = v[i] - v[i + 4]; } for (int i = 0; i < 8; i += 4) for (int k = 0; k < 2; ++k) { const float p = w[i + k], q = w[i + k + 2]; v[i + k] = p + q; v[i + k + 2] = p - q; } for (int i = 0; i < 8; i += 2) { const float p = v[i], q = v[i + 1]; w[i] = (p + q) * .35355f; w[i + 1] = (p - q) * .35355f; }
            for (int i = 0; i < 8; ++i) { d[i][(size_t) at[i]] = w[i] + (i & 1 ? ir[j] : il[j]) * .5f; if (++at[i] >= (int) d[i].size()) at[i] = 0; }
        }
    }
};
constexpr int kVoices = 24, kGrains = 512;
Engine::Engine() : voices (new Voice[kVoices]), grains (new Grain[kGrains]), room (new Room) { static const Tables t; tables = &t; prepare (48000, 512); } Engine::~Engine() = default;
void Engine::prepare (double r, int n) { sr = r; room->prepare (r); for (int i = 0; i < kVoices; ++i) voices[(size_t) i] = {}; for (int i = 0; i < kGrains; ++i) grains[(size_t) i].on = false; for (auto* b : { &dry[0], &dry[1], &wet[0], &wet[1], &out[0], &out[1] }) b->assign ((size_t) jmax (n, 64), 0); lastStep = -1; ran = false; own = 0; rng.s = 0x1234567; }
// ---------------------------------------------------------------- notes
void Engine::begin (int slice, int key, float vel, float semis, int id, const Settings& s, int delay, double len)
{
    if (! now || slice < 0 || slice >= now->cut.n) return; int best = 0; double worst = -1; for (int i = 0; i < kVoices; ++i) { const auto& v = voices[(size_t) i]; if (! v.on) { best = i; break; } const double w = (v.held ? 0 : 1e9) + v.age; if (w > worst) { worst = w; best = i; } }
    for (int i = 0; i < kGrains; ++i) if (grains[(size_t) i].on && grains[(size_t) i].voice == best && voices[(size_t) best].on) { auto& g = grains[(size_t) i]; g.len = jmin (g.len, g.age + 200); }
    auto& v = voices[(size_t) best]; v = {}; v.on = v.held = true; v.slice = slice; v.key = key; v.vel = vel; v.semis = semis; v.id = id; v.wait = delay; v.pos = now->cut.at[(size_t) slice]; { const float d = mixed (s, slice)[kDrift]; if (d < .12f) v.pos += (1 - d / .12) * .22 * (now->cut.at[(size_t) slice + 1] - now->cut.at[(size_t) slice]); }      // what hardly moves starts behind the attack, in the body of the sound
     v.left = len; v.rng.s = 0x9e3779b9u ^ (unsigned) (++stamp * 7919); live.hits[(size_t) slice]++; live.last = slice;
}
void Engine::letGo (int id) { for (int i = 0; i < kVoices; ++i) { auto& v = voices[(size_t) i]; if (v.on && v.held && v.id == id) v.held = false; } }
void Engine::note (int n, float vel, bool on, const Settings& s, int delay, int)
{
    if (! on) { if (! s.hold) letGo (n); return; } if (! now) return; if (s.hold) for (int i = 0; i < kVoices; ++i) if (voices[(size_t) i].held && voices[(size_t) i].id < 1000) { const bool same = voices[(size_t) i].id == n; voices[(size_t) i].held = false; if (same) return; }
    if (s.oneShot) { const int k = jlimit (0, jmax (0, now->cut.n - 1), s.slice); begin (k, n, vel, (float) n - 60, n, s, delay, -1); } else { const int k = n >= 60 ? n - 60 : n - kFirst; if (k >= 0 && k < now->cut.n) begin (k, n, vel, 0, n, s, delay, -1); }      // from C2 up, and once more from middle C
}
int Engine::orderAt (const Settings& s, int step, int n)
{
    if (n < 1) return 0; step = ((step % n) + n) % n; if (s.order == 0) return step; if (s.order == 1) return n - 1 - step; unsigned h = s.seed * 2654435761u; std::array<int, kMost> p {}; for (int i = 0; i < n; ++i) p[(size_t) i] = i;      // mostly a new order, sometimes a slice twice: that is what makes a loop groove
    for (int i = n - 1; i > 0; --i) { h ^= h << 13; h ^= h >> 17; h ^= h << 5; std::swap (p[(size_t) i], p[(size_t) (h % (unsigned) (i + 1))]); } for (int i = 1; i < n; ++i) { h ^= h << 13; h ^= h >> 17; h ^= h << 5; if (h % 5 == 0) p[(size_t) i] = p[(size_t) i - 1]; } return p[(size_t) step];
}
double Engine::bars (const Sound& s, double bpm, int wanted) { if (wanted == 0 && s.even()) return 2; if (wanted > 0) return std::pow (2.0, wanted - 1) * .5; const double q = s.b.getNumSamples() / s.rate * bpm / 240; return std::pow (2.0, jlimit (-1.0, 4.0, std::round (std::log2 (jmax (.1, q))))); }
// ---------------------------------------------------------------- grains
void Engine::spawn (Voice& v, const Set& p, const Settings& s, int offset)
{
    int k = -1; for (int i = 0; i < kGrains; ++i) if (! grains[(size_t) i].on) { k = i; break; } if (k < 0) return; auto& g = grains[(size_t) k]; auto& R = v.rng; const double from = now->cut.at[(size_t) v.slice], to = now->cut.at[(size_t) v.slice + 1], ratio = now->rate / sr; const float flaw = p[kFlaw], spray = p[kSpray];
    float ms = grainMs (p[kSize]), semis = v.semis + semitones (p[kPitch]); const float root = now->roots[(size_t) v.slice]; const bool tone = s.tone, keys = s.oneShot && v.id < 1000;
    if (tone) { const float hz = 440 * std::exp2 (((keys ? (float) v.key : 60) + semitones (p[kPitch]) - 69) / 12); ms = jlimit (1.5f, 400.0f, 1000 / hz * (1 + 5 * p[kSize])); semis = 0; }      // the grains themselves become the note
    else if (keys) semis += root > 0 ? 60 - root : 0;
    semis += flaw * flaw * (R() - .5f) * 5 + flaw * (R() - .5f) * .35f; if (flaw > .35f && R() < (flaw - .35f) * .35f) semis += R() < .5f ? 12.0f : -12.0f; const bool back = R() < flaw * .7f; g = {}; g.on = true; g.len = jmax (32, (int) (ms * .001 * sr)); g.step = std::exp2 (semis / 12) * ratio;
    const double span = jmax (64.0, to - from), need = g.len * g.step; double at = v.pos + (R() - .5) * 2 * spray * spray * .5 * span + (spray > 0 ? (R() - .5) * spray * .02 * now->rate : 0); if (at < from) at = from + std::fmod (from - at, span); if (at < 2) at = 2; if (at > to) at = from + std::fmod (at - from, span); const double end = now->b.getNumSamples() - 4.0; if (at + need > end) at = jmax (0.0, end - need); if (need > end) g.len = jmax (32, (int) (end / g.step) - 2);
    g.pos = back ? jmin (end, at + jmin (need, end)) : at; if (back) g.step = -g.step; const float pan = .5f + (R() - .5f) * jmin (1.0f, spray * 1.3f + flaw * .3f), a = pan * 1.5707963f; const float over = jmax (1.0f, ms * .001f * (tone ? 1000 / ms * (1 + 5 * p[kSize]) : grainRate (p[kDensity]))); const float level = v.vel / std::pow (over, .62f) * (1 - flaw * .45f * R()); g.l = std::cos (a) * 1.41421f * level; g.r = std::sin (a) * 1.41421f * level;
    g.shape = p[kShape]; g.send = p[kSpace]; g.wait = offset; g.voice = v.num; const int d = live.dot++ & 31; live.dots[(size_t) d] = (float) (at / jmax (1, now->b.getNumSamples()));
}
void Engine::process (float* L, float* R, int n, const Settings& s, const Clock& c, const MidiBuffer& m)
{
    { const SpinLock::ScopedTryLockType sl (lock); if (sl.isLocked()) now = mine; } if (now.get() != was) { was = now.get(); for (int i = 0; i < kGrains; ++i) grains[(size_t) i].on = false; for (int i = 0; i < kVoices; ++i) voices[(size_t) i].on = false; } if (quiet.exchange (false)) for (int i = 0; i < kVoices; ++i) voices[(size_t) i].held = false;
    if ((int) dry[0].size() < n) for (auto* b : { &dry[0], &dry[1], &wet[0], &wet[1], &out[0], &out[1] }) b->assign ((size_t) n, 0);
    while (uiRead != uiAt.load()) { const int e = ui[(size_t) (uiRead++ & 63)]; if (e & 512) note (e & 127, .85f, (e & 256) != 0, s); } for (const auto x : m) { const auto q = x.getMessage(); if (q.isNoteOn()) note (q.getNoteNumber(), .25f + .75f * q.getFloatVelocity(), true, s, x.samplePosition); else if (q.isNoteOff()) note (q.getNoteNumber(), 0, false, s); else if (q.isAllNotesOff() || q.isAllSoundOff()) for (int i = 0; i < kVoices; ++i) voices[(size_t) i].held = false; }
    if (held && ! s.hold) for (int i = 0; i < kVoices; ++i) if (voices[(size_t) i].id < 1000) voices[(size_t) i].held = false; held = s.hold;
    // the loop: all slices one after the other, stretched over whole bars, in the order that was asked for
    if (s.play && now && now->cut.n > 0)
    {
        const double beats = bars (*now, c.bpm, s.bars) * 4, per = c.bpm / 60 / sr; if (c.playing && c.known) own = c.beats; else if (! ran) own = 0; const int N = now->cut.n; const bool even = now->even(); const double total = now->cut.at[(size_t) N] - now->cut.at[0];
        for (int i = 0; i < n; i += 16) { const double b = own + i * per, q = b / beats, ph = (q - std::floor (q)); const double at = now->cut.at[0] + ph * total; int k = 0; const int steps = even ? jmax (1, roundToInt (beats * 2)) : N; if (even) k = jmin (steps - 1, (int) (ph * steps + 1e-6)); else while (k + 1 < N && now->cut.at[(size_t) k + 1] <= at + 1) ++k; const int id = (int) (((long long) std::floor (q) * steps + k) & 0xffffff); if (id != lastStep) { lastStep = id; if (! even) letGo (2000); int slice; if (even) { auto z = s; z.seed += (unsigned) (k / N) * 101; slice = orderAt (z, k % N, N); } else slice = orderAt (s, k, N); const double len = even ? (now->cut.at[(size_t) slice + 1] - now->cut.at[(size_t) slice]) / now->rate * sr : (now->cut.at[(size_t) k + 1] - now->cut.at[(size_t) k]) / total * beats / per; begin (slice, 60, .8f, 0, 2000, s, i, len); live.step = k; } } own += n * per; ran = true;
    }
    else if (ran) { ran = false; lastStep = -1; live.step = -1; letGo (2000); }
    for (int q = 0; q < 2; ++q) { std::fill (dry[q].begin(), dry[q].begin() + n, 0.0f); std::fill (wet[q].begin(), wet[q].begin() + n, 0.0f); } if (! now) { std::fill (L, L + n, 0.0f); std::fill (R, R + n, 0.0f); live.loud = live.loud * .8f; return; }
    const float* sl = now->b.getReadPointer (0); const float* sR = now->b.getReadPointer (1); const int size = now->b.getNumSamples(); float bigSpace = 0; int nv = 0, ng = 0;
    for (int i = 0; i < kVoices; ++i)
    {
        auto& v = voices[(size_t) i]; if (! v.on) continue; ++nv; v.num = i; const Set p = mixed (s, v.slice); bigSpace = jmax (bigSpace, p[kSpace]); const double rate = s.tone ? jlimit (10.0, 3000.0, 440 * std::exp2 (((s.oneShot && v.id < 1000 ? v.key : 60) + semitones (p[kPitch]) - 69) / 12.0)) : (double) grainRate (p[kDensity]), every = sr / rate; const double from = now->cut.at[(size_t) v.slice], to = now->cut.at[(size_t) v.slice + 1], move = driftOf (p[kDrift]) * now->rate / sr; const float flaw = p[kFlaw], up = 1 - std::exp (-4 / (attackMs (p[kAttack]) * .001f * (float) sr)), down = std::exp (-5 / (releaseMs (p[kRelease]) * .001f * (float) sr));
        // the grains of this voice go into its own strip, so that it can have its own envelope and filter
        float* a = out[0].data(); float* b = out[1].data(); std::fill (a, a + n, 0.0f); std::fill (b, b + n, 0.0f); int j0 = jmin (n, v.wait); v.wait -= j0;
        for (int j = j0; j < n; ++j) { if (v.next <= 0 && (v.held || v.env > .002f)) { spawn (v, p, s, j); v.next += every * (s.tone ? 1 + flaw * flaw * (v.rng() - .5) * .5 : 1 + (flaw * 1.7 + p[kSpray] * .6 + (p[kDrift] < .1f ? .35 : .08)) * (v.rng() - .5)); if (v.next < 8) v.next = 8; } v.next -= 1; v.pos += move; if (v.pos >= to) v.pos = from + std::fmod (v.pos - from, jmax (64.0, to - from)); ++v.age; if (v.left > 0 && --v.left <= 0) v.held = false; }
        for (int k = 0; k < kGrains; ++k)
        {
            auto& g = grains[(size_t) k]; if (! g.on || g.voice != i) continue; ++ng; const int w = jmin (n, g.wait); g.wait -= w; for (int j = w; j < n; ++j) { if (g.age >= g.len) { g.on = false; break; } const int x = (int) g.pos; if (x < 1 || x + 2 >= size) { g.on = false; break; } const float f = (float) (g.pos - x), e = tables->at (g.shape, (float) g.age / (float) g.len); auto rd = [&] (const float* q) { const float c0 = q[x], c1 = .5f * (q[x + 1] - q[x - 1]), c2 = q[x - 1] - 2.5f * q[x] + 2 * q[x + 1] - .5f * q[x + 2], c3 = .5f * (q[x + 2] - q[x - 1]) + 1.5f * (q[x] - q[x + 1]); return ((c3 * f + c2) * f + c1) * f + c0; }; a[j] += rd (sl) * e * g.l; b[j] += rd (sR) * e * g.r; g.pos += g.step; ++g.age; }
        }
        const float rise = 1 - std::exp (-1 / (.004f * (float) sr)), fall = std::exp (-1 / (.25f * (float) sr)), slow = 1 - std::exp (-1 / (.09f * (float) sr)), most = v.id < 1000 ? .13f * std::pow ((float) jmax (1, live.voices.load()), -.4f) : .13f;      // grains that fall on the same spot add up; the voice stays as loud as its sound
        const float d = (p[kFilter] - .5f) * 2, cut = d < 0 ? 18000 * std::pow (.006f, -d) : 20 * std::pow (400.0f, d), gg = std::tan (3.14159265f * jmin (cut, (float) sr * .45f) / (float) sr); const bool lowp = d < -.03f, highp = d > .03f; const float send = p[kSpace] * p[kSpace] * .9f, dr = 1 - p[kSpace] * .35f;
        for (int j = 0; j < n; ++j) { if (j >= j0) { if (v.held) v.env += (1.02f - v.env) * up; else v.env *= down; if (v.env > 1) v.env = 1; } const float top = jmax (std::abs (a[j]), std::abs (b[j])); v.peak = top > v.peak ? v.peak + (top - v.peak) * rise : v.peak * fall; const float pw = .5f * (a[j] * a[j] + b[j] * b[j]); v.power += (pw - v.power) * (pw > v.power ? slow * 3 : slow); const float lim = most * v.vel, body = v.power > lim * lim ? lim / std::sqrt (v.power) : 1.0f; const float tame = jmin (body, v.peak > .62f * v.vel ? .62f * v.vel / v.peak : 1.0f); float x = a[j] * v.env * tame, y = b[j] * v.env * tame; if (lowp || highp) { float l1, h1, l2, h2; v.f[0].run (x, gg, .9f, l1, h1); v.f[1].run (y, gg, .9f, l2, h2); x = lowp ? l1 : h1; y = lowp ? l2 : h2; } dry[0][(size_t) j] += x * dr; dry[1][(size_t) j] += y * dr; wet[0][(size_t) j] += x * send; wet[1][(size_t) j] += y * send; }
        if (! v.held && v.env < .0004f) { v.on = false; for (int k = 0; k < kGrains; ++k) if (grains[(size_t) k].voice == i) grains[(size_t) k].on = false; } if (live.last == v.slice) live.where = (float) (v.pos / size);
    }
    const Set gl = mixed (s, jlimit (0, kMost - 1, live.last.load())); const float sp = jmax (bigSpace, gl[kSpace]); room->run (wet[0].data(), wet[1].data(), out[0].data(), out[1].data(), n, .6f + 7 * sp * sp, .25f + .35f * (1 - sp), sr); const float want = s.volume * s.volume * 2.6f; float pk = 0;
    for (int j = 0; j < n; ++j) { gain += (want - gain) * .002f; auto soft = [] (float v) { const float a = std::abs (v); return a < .7f ? v : std::copysign (.7f + .27f * std::tanh ((a - .7f) / .27f), v); }; L[j] = soft ((dry[0][(size_t) j] + out[0][(size_t) j]) * gain); R[j] = soft ((dry[1][(size_t) j] + out[1][(size_t) j]) * gain); if (! std::isfinite (L[j]) || ! std::isfinite (R[j])) { std::fill (L, L + n, 0.0f); std::fill (R, R + n, 0.0f); prepare (sr, (int) dry[0].size()); return; } pk = jmax (pk, std::abs (L[j]), std::abs (R[j])); }
    live.loud = jmax (pk, live.loud * .86f); live.voices = nv; live.grains = (float) ng;
}
// ---------------------------------------------------------------- the raw material
File Engine::shelf() { return File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("Flawless"); }
float Engine::pitchOf (const AudioBuffer<float>& b, double rate, int from, int to)
{
    const int dec = jmax (1, (int) (rate / 11025)), win = 1600; from = jlimit (0, b.getNumSamples(), from); to = jlimit (from, b.getNumSamples(), to); const int n = (to - from) / dec; if (n < win + 260) return 0; const double r = rate / dec; std::vector<float> x ((size_t) n); for (int i = 0; i < n; ++i) { float v = 0; for (int j = 0; j < dec; ++j) v += b.getSample (0, from + i * dec + j) + b.getSample (1, from + i * dec + j); x[(size_t) i] = v / (float) dec; }
    const int hi = jmin (n - win - 2, (int) (r / 45)), lo = (int) (r / 1100); int at = 0; double most = 0; for (int i = 0; i + win + hi + 2 <= n; i += win / 3) { double e = 0; for (int j = 0; j < win; ++j) e += x[(size_t) (i + j)] * x[(size_t) (i + j)]; if (e > most) { most = e; at = i; } } if (most < 1e-5) return 0;
    std::vector<double> d ((size_t) hi + 2); double sum = 0; for (int t = 1; t <= hi + 1; ++t) { double q = 0; for (int j = 0; j < win; ++j) { const double e = x[(size_t) (at + j)] - x[(size_t) jmin (n - 1, at + j + t)]; q += e * e; } sum += q; d[(size_t) t] = q * t / (sum + 1e-12); } int best = lo; for (int t = lo; t <= hi; ++t) { if (d[(size_t) t] < .16 && d[(size_t) t] <= d[(size_t) t + 1]) { best = t; break; } if (d[(size_t) t] < d[(size_t) best]) best = t; }
    if (d[(size_t) best] > .45 || best < 2) return 0; const double a = d[(size_t) best - 1], m = d[(size_t) best], c = d[(size_t) best + 1], off = std::abs (a - 2 * m + c) > 1e-12 ? .5 * (a - c) / (a - 2 * m + c) : 0; return (float) jlimit (12.0, 108.0, 69 + 12 * std::log2 (r / (best + off) / 440));
}
Cut Engine::cut (const AudioBuffer<float>& b, double rate, int way)
{
    Cut c; const int n = b.getNumSamples(); auto grid = [&] (int k) { c.n = k; for (int i = 0; i <= k; ++i) c.at[(size_t) i] = (int) ((juce::int64) n * i / k); }; if (way != kTransients) { grid (way == kFour ? 4 : way == kEight ? 8 : 16); return c; }
    // where something new begins: the rise of every part of the spectrum, seen in 5 ms steps. That also finds a soft chord that no peak in the level gives away
    const int hop = jmax (1, (int) (rate * .005)), order = rate > 60000 ? 11 : 10, win = 1 << order, m = (n - win) / hop; if (m < 24) { grid (4); return c; } dsp::FFT fft (order); std::vector<float> w ((size_t) win * 2), o ((size_t) m); constexpr int kBands = 40; std::vector<std::array<float, kBands>> e ((size_t) m); std::array<int, kBands + 1> edge; for (int i = 0; i <= kBands; ++i) edge[(size_t) i] = i;
    { int last = 1; for (int i = 0; i <= kBands; ++i) { last = jmax (i ? last + 1 : 1, (int) (60 * std::pow (180.0, (double) i / kBands) * win / rate)); edge[(size_t) i] = jmin (last, win / 2); } }
    for (int i = 0; i < m; ++i) { std::fill (w.begin(), w.end(), 0.0f); for (int j = 0; j < win; ++j) w[(size_t) j] = .5f * (b.getSample (0, i * hop + j) + b.getSample (1, i * hop + j)) * (.5f - .5f * std::cos (tau * (float) j / (float) win)); fft.performFrequencyOnlyForwardTransform (w.data(), true); for (int q = 0; q < kBands; ++q) { float a = 0; for (int x = edge[(size_t) q]; x < edge[(size_t) q + 1]; ++x) a = jmax (a, w[(size_t) x]); e[(size_t) i][(size_t) q] = std::log10 (1 + a * 40 * 1024 / (float) win); } }
    for (int i = 4; i < m; ++i) for (int q = 0; q < kBands; ++q) { float back = 0; for (int j = 3; j <= 5; ++j) for (int x = -1; x <= 1; ++x) if (q + x >= 0 && q + x < kBands && i >= j) back = jmax (back, e[(size_t) (i - j)][(size_t) (q + x)]); o[(size_t) i] += jmax (0.0f, e[(size_t) i][(size_t) q] - back); }
    std::vector<std::pair<float, int>> k; const int apart = 14; for (int i = 4; i < m; ++i) { bool top = o[(size_t) i] > .5f; for (int j = -5; j <= 5 && top; ++j) if (i + j >= 0 && i + j < m && (o[(size_t) (i + j)] > o[(size_t) i] || (j < 0 && o[(size_t) (i + j)] == o[(size_t) i]))) top = false; if (top) k.push_back ({ o[(size_t) i], i }); }
    if (! k.empty()) { auto v = o; std::nth_element (v.begin(), v.begin() + m / 2, v.end()); auto z = k; std::sort (z.begin(), z.end(), [] (auto& p, auto& q) { return p.first > q.first; }); const float least = jmax (v[(size_t) m / 2] * 3, z[(size_t) jmin (4, (int) z.size() - 1)].first * .3f); k.erase (std::remove_if (k.begin(), k.end(), [&] (auto& p) { return p.first < least; }), k.end()); }
    for (auto& q : k) { int at = q.second * hop; float most = -1; int best = at + win / 2; const int step = jmax (1, (int) (rate * .001)); float was[4] { 1, 1, 1, 1 }; for (int x = at - 4 * step; x + 2 * step < jmin (n, at + win); x += step) { if (x < 0) continue; float a = 0; for (int j = 0; j < 2 * step; ++j) a += std::abs (b.getSample (0, x + j) + b.getSample (1, x + j)); const float base = jmax (was[0], jmax (was[1], jmax (was[2], was[3]))); if (x > at && a - base > most) { most = a - base; best = x + step; } was[0] = was[1]; was[1] = was[2]; was[2] = was[3]; was[3] = a; } q.second = best / hop; }
    std::sort (k.begin(), k.end(), [] (auto& p, auto& q) { return p.first > q.first; }); std::vector<int> t { 0 }; for (auto& q : k) { if ((int) t.size() >= kMost) break; bool ok = q.second >= apart; for (int x : t) if (std::abs (x - q.second) < apart) ok = false; if (ok) t.push_back (q.second); } if (t.size() < 3) { grid (n / rate > 3 ? 8 : 4); return c; } std::sort (t.begin(), t.end()); c.n = (int) t.size(); for (int i = 0; i < c.n; ++i) c.at[(size_t) i] = i == 0 ? 0 : jmax (0, t[(size_t) i] * hop - (int) (rate * .002)); c.at[(size_t) c.n] = n; return c;
}
static void finish (Sound& s) { const int n = s.b.getNumSamples(); for (int i = 0; i < s.cut.n; ++i) { const int a = s.cut.at[(size_t) i], z = s.cut.at[(size_t) i + 1]; s.roots[(size_t) i] = Engine::pitchOf (s.b, s.rate, a, z); if (s.roots[(size_t) i] <= 0) s.roots[(size_t) i] = s.root; s.loud[(size_t) i] = s.b.getMagnitude (a, jmax (1, z - a)); } for (int i = 0; i < 512; ++i) { const int a = (int) ((juce::int64) n * i / 512), z = (int) ((juce::int64) n * (i + 1) / 512); s.peak[(size_t) i] = roundToInt (1000 * s.b.getMagnitude (a, jmax (1, z - a))); } }
Sound::Ptr Engine::make (AudioBuffer<float> b, double rate, const String& name, int way)
{
    Sound::Ptr s = new Sound; s->b = std::move (b); s->rate = rate; s->name = name; const int n = s->b.getNumSamples(); const float pk = s->b.getMagnitude (0, n); if (pk > 1e-5f) s->b.applyGain (.8f / pk); const int fade = jmin (n / 8, (int) (rate * .002)); for (int c = 0; c < 2; ++c) s->b.applyGainRamp (c, n - fade, fade, 1, 0); s->root = pitchOf (s->b, rate, 0, n); s->cut = cut (s->b, rate, way); finish (*s); return s;
}
/** Puts several samples one behind the other, each as loud as the others, and makes one slice of each. */
String Engine::openAll (const Array<File>& files)
{
    AudioFormatManager fm; fm.registerBasicFormats(); constexpr double rate = 48000; std::vector<AudioBuffer<float>> all; String first; int sum = 0; for (auto& f : files)
    {
        if ((int) all.size() >= kMost) break; std::unique_ptr<AudioFormatReader> r (fm.createReaderFor (f)); if (! r || r->lengthInSamples < 500 || r->numChannels == 0) continue; const int n = (int) jmin (r->lengthInSamples, (int64) (r->sampleRate * 8)); AudioBuffer<float> b (2, n + 8); b.clear(); r->read (&b, 0, n, 0, true, true); if (r->numChannels == 1) b.copyFrom (1, 0, b, 0, 0, n); const float pk = b.getMagnitude (0, n); if (pk < 1e-4f) continue; b.applyGain (.8f / pk);
        const double ratio = r->sampleRate / rate; const int m = jmax (jmax (1, (int) (rate * .05)), (int) (n / ratio)); AudioBuffer<float> o (2, m); o.clear(); for (int c = 0; c < 2; ++c) { if (std::abs (ratio - 1) < 1e-9) o.copyFrom (c, 0, b, c, 0, jmin (m, n)); else { LagrangeInterpolator q; q.process (ratio, b.getReadPointer (c), o.getWritePointer (c), jmin (m, (int) (n / ratio))); } const int fade = jmin (m / 8, 96); o.applyGainRamp (c, m - fade, fade, 1, 0); }
        if (first.isEmpty()) first = f.getFileNameWithoutExtension(); sum += m; all.push_back (std::move (o));
    }
    if (all.empty()) return "These files cannot be read. WAV, AIFF, FLAC, OGG and MP3 work."; AudioBuffer<float> b (2, sum); Cut c; c.n = (int) all.size(); int at = 0; for (size_t i = 0; i < all.size(); ++i) { c.at[i] = at; for (int k = 0; k < 2; ++k) b.copyFrom (k, at, all[i], k, 0, all[i].getNumSamples()); at += all[i].getNumSamples(); } c.at[(size_t) c.n] = sum;
    const String name = first + (all.size() > 1 ? " + " + String (all.size() - 1) : String()); auto d = shelf().getChildFile ("Sounds"); d.createDirectory(); auto t = d.getNonexistentChildFile (name, ".wav"); { auto o = t.createOutputStream(); WavAudioFormat w; std::unique_ptr<AudioFormatWriter> x (o ? w.createWriterFor (o.release(), rate, 2, 24, {}, 0) : nullptr); if (! x || ! x->writeFromAudioSampleBuffer (b, 0, sum)) return "The samples could not be saved in Documents/Flawless."; }
    auto s = make (std::move (b), rate, name, kFour); s->file = t; s->cut = s->parts = c; finish (*s); take (s); return {};
}
String Engine::open (const File& f, int way)
{
    AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<AudioFormatReader> r (fm.createReaderFor (f)); if (! r || r->lengthInSamples < 2000 || r->numChannels == 0) return "This file cannot be read. WAV, AIFF, FLAC, OGG and MP3 work."; const int n = (int) jmin (r->lengthInSamples, (juce::int64) (r->sampleRate * 60)); AudioBuffer<float> b (2, n); b.clear(); r->read (&b, 0, n, 0, true, true); if (r->numChannels == 1) b.copyFrom (1, 0, b, 0, 0, n);
    if (b.getMagnitude (0, n) < 1e-4f) return "This file is silent."; auto s = make (std::move (b), r->sampleRate, f.getFileNameWithoutExtension(), way); s->file = f; if (! f.isAChildOf (shelf())) { auto d = shelf().getChildFile ("Sounds"); d.createDirectory(); auto t = d.getChildFile (f.getFileName()); if (t.existsAsFile() && t.getSize() != f.getSize()) t = d.getNonexistentChildFile (f.getFileNameWithoutExtension(), f.getFileExtension()); if (t.existsAsFile() || f.copyFileTo (t)) s->file = t; } s->file.setLastAccessTime (Time::getCurrentTime()); take (s); return {};
}
void Engine::take (Sound::Ptr s) { for (int i = bin.size(); --i >= 0;) if (bin[i]->getReferenceCount() == 1) bin.remove (i); if (s) bin.add (s); const SpinLock::ScopedLockType sl (lock); mine = s; }
static Sound::Ptr copyOf (const Sound& o) { Sound::Ptr s = new Sound; s->b.makeCopyOf (o.b); s->rate = o.rate; s->root = o.root; s->file = o.file; s->name = o.name; s->cut = o.cut; s->parts = o.parts; return s; }
void Engine::recut (int way) { if (auto o = sound()) { auto s = copyOf (*o); s->cut = way == kBySample && s->parts.n > 0 ? s->parts : cut (s->b, s->rate, way); finish (*s); take (s); } }
void Engine::setParts (const Cut& c) { if (auto o = sound()) { auto s = copyOf (*o); s->parts = c; finish (*s); take (s); } }
void Engine::setCut (const Cut& c) { if (auto o = sound()) { auto s = copyOf (*o); s->cut = c; finish (*s); take (s); } }
void Engine::moveCut (int k, int x) { if (auto o = sound()) if (k > 0 && k < o->cut.n) { auto s = copyOf (*o); const int least = (int) (s->rate * .03); s->cut.at[(size_t) k] = jlimit (s->cut.at[(size_t) k - 1] + least, jmax (s->cut.at[(size_t) k - 1] + least, s->cut.at[(size_t) k + 1] - least), x); finish (*s); take (s); } }
AudioBuffer<float> Engine::bounce (Sound::Ptr x, Settings s, double rate, double bpm, bool loop)
{
    Engine e; e.prepare (rate, 256); e.take (x); s.play = loop; s.hold = false; Clock c; c.bpm = bpm; c.known = c.playing = true; const int once = loop ? roundToInt (bars (*x, bpm, s.bars) * 240 / bpm * rate) : (int) (rate * 3), n = loop ? once : once + (int) (rate * 4), skip = loop ? once : 0; AudioBuffer<float> o (2, n + skip), b (2, 256); o.clear(); MidiBuffer m;
    for (int i = 0; i < n + skip; i += 256) { const int k = jmin (256, n + skip - i); c.beats = i / rate * bpm / 60; m.clear(); if (! loop && i == 0) m.addEvent (MidiMessage::noteOn (1, s.oneShot ? 60 : kFirst + s.slice, (uint8) 110), 0); if (! loop && i <= once && i + 256 > once) m.addEvent (MidiMessage::noteOff (1, s.oneShot ? 60 : kFirst + s.slice), 0); e.process (b.getWritePointer (0), b.getWritePointer (1), k, s, c, m); for (int q = 0; q < 2; ++q) o.copyFrom (q, i, b, q, 0, k); }
    AudioBuffer<float> r (2, n); for (int q = 0; q < 2; ++q) r.copyFrom (q, 0, o, q, skip, n); if (! loop) { int z = n; while (z > 2000 && r.getMagnitude (z - 1000, 1000) < 3e-4f) z -= 1000; r.setSize (2, z, true); for (int q = 0; q < 2; ++q) r.applyGainRamp (q, jmax (0, z - 480), jmin (z, 480), 1, 0); } return r;      // the first round only fills the room, the second is the loop
}
}

#include "systems/SfxHeavy.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace elymon::sfx::heavy {

namespace {
constexpr float kTwoPi = 6.2831853f;
float Seconds(std::size_t i) { return static_cast<float>(i) / static_cast<float>(kRate); }
std::size_t Index(float seconds) { return static_cast<std::size_t>(std::max(0.0f, seconds) * static_cast<float>(kRate)); }
}  // namespace

float Coef(float hz) { return 1.0f - std::exp(-kTwoPi * std::clamp(hz, 1.0f, 16000.0f) / static_cast<float>(kRate)); }

Buffer Seg(float seconds) { return Buffer(Index(std::max(0.01f, seconds)), 0.0f); }

void PeakTo(Buffer& s, float peak) {
    float m = 0.0f;
    for (float v : s) m = std::max(m, std::fabs(v));
    if (m < 1e-7f) return;
    const float k = peak / m;
    for (float& v : s) v *= k;
}

void MixIn(Buffer& b, float start, const Buffer& s, float gain) {
    const std::size_t i0 = Index(start);
    for (std::size_t i = 0; i < s.size() && i0 + i < b.size(); ++i) b[i0 + i] += s[i] * gain;
}

void Drive(Buffer& b, float gain) {
    if (gain <= 0.0f) return;
    float m = 0.0f;
    for (float v : b) m = std::max(m, std::fabs(v));
    if (m < 1e-7f) return;
    const float k = gain / m, n = std::tanh(gain);
    for (float& v : b) v = std::tanh(v * k) / n;
}

void HighPass(Buffer& b, float hz) {
    const float c = Coef(hz);
    float lp = 0.0f;
    for (float& v : b) {
        lp += c * (v - lp);
        v -= lp;
    }
}

Buffer BandNoise(Rng& rng, float seconds, float lo, float hi) {
    Buffer s = Seg(seconds);
    const float ch = Coef(hi), cl = Coef(lo);
    float h1 = 0.0f, h2 = 0.0f, h3 = 0.0f, h4 = 0.0f, l1 = 0.0f, l2 = 0.0f;
    for (float& v : s) {
        const float w = rng.Signed();
        h1 += ch * (w - h1);  // 4 poles above: the top falls away fast (no hiss on a rumble)
        h2 += ch * (h1 - h2);
        h3 += ch * (h2 - h3);
        h4 += ch * (h3 - h4);
        l1 += cl * (h4 - l1);
        l2 += cl * (l1 - l2);
        v = h4 - l2;
    }
    PeakTo(s);
    return s;
}

void Shape(Buffer& s, float attack, float tau) {
    for (std::size_t i = 0; i < s.size(); ++i) {
        const float t = Seconds(i);
        const float a = attack > 0.0f ? std::min(1.0f, t / attack) : 1.0f;
        s[i] *= a * std::exp(-std::max(0.0f, t - attack) / std::max(0.005f, tau));
    }
}

void Thump(Buffer& b, float start, float volume, float f0, float f1, float decay, float h) {
    const std::size_t i0 = Index(start);
    const std::size_t n = Index(decay * 6.0f + 0.05f);
    const float norm = 1.0f + h + 0.6f * h * h + 0.35f * h * h * h;
    float ph = 0.0f;
    for (std::size_t i = 0; i < n && i0 + i < b.size(); ++i) {
        const float t = Seconds(i);
        const float f = f1 + (f0 - f1) * std::exp(-t / std::max(0.01f, decay * 0.35f));
        ph += kTwoPi * f / static_cast<float>(kRate);
        if (ph > kTwoPi * 64.0f) ph -= kTwoPi * 64.0f;
        const float v = std::sin(ph) + h * std::sin(2.0f * ph) + 0.6f * h * h * std::sin(3.0f * ph) +
                        0.35f * h * h * h * std::sin(4.0f * ph);
        const float env = std::min(1.0f, t / 0.004f) * std::exp(-t / decay);
        b[i0 + i] += volume * env * v / norm;
    }
}

void Boom(Buffer& b, Rng& rng, float start, float volume, float size, float pitch, float edge) {
    size = std::max(0.2f, size);
    if (edge > 0.0f) {  // the first instant: dull, not a snap ("Đ")
        Buffer e = Seg(0.3f * size + 0.1f);
        float l1 = 0.0f, l2 = 0.0f;
        for (std::size_t i = 0; i < e.size(); ++i) {
            const float t = Seconds(i);
            const float c = Coef(150.0f * pitch + 1250.0f * std::exp(-t / 0.028f));
            l1 += c * (rng.Signed() - l1);
            l2 += c * (l1 - l2);
            e[i] = l2 * std::min(1.0f, t / 0.0015f) * std::exp(-t / (0.075f * size));
        }
        PeakTo(e);
        MixIn(b, start, e, volume * edge);
    }
    Buffer body = BandNoise(rng, 2.6f * size, 55.0f, 330.0f * pitch);  // "ÙNG": the body dying slowly
    Shape(body, 0.006f, 0.34f * size);
    MixIn(b, start, body, volume);
    Thump(b, start, volume * 0.5f, 96.0f * pitch, 44.0f * pitch, 0.3f * size);  // and the pitched boom under it
}

void Rumble(Buffer& b, Rng& rng, float start, float length, float volume, float lo, float hi, float spacing, bool thumps) {
    struct Swell { float t, amp, rise, tau; bool heavy; };
    std::vector<Swell> swells;
    float top = 0.0f;
    for (float t = 0.0f; t < length; t += std::max(0.06f, spacing * rng.Range(0.6f, 1.5f))) {
        const bool heavy = rng.Uniform() < 0.3f;
        const float amp = rng.Range(0.35f, 1.0f) * (heavy ? 1.6f : 1.0f) * std::exp(-t / std::max(0.1f, length * 0.45f));
        swells.push_back({t, amp, rng.Range(0.02f, heavy ? 0.05f : 0.18f), rng.Range(0.2f, 0.6f), heavy});
        top = std::max(top, amp);
    }
    if (swells.empty() || top < 1e-6f) return;
    Buffer s = BandNoise(rng, length, lo, hi);
    Buffer env(s.size(), 0.0f);
    for (const Swell& w : swells) {
        for (std::size_t i = Index(w.t); i < env.size(); ++i) {
            const float x = Seconds(i) - w.t;
            if (x > w.rise + w.tau * 6.0f) break;
            env[i] = std::max(env[i], (w.amp / top) * std::min(1.0f, x / w.rise) * std::exp(-std::max(0.0f, x - w.rise) / w.tau));
        }
        if (thumps && w.heavy) Thump(b, start + w.t, volume * 0.35f * w.amp / top, 82.0f, 46.0f, 0.24f);
    }
    for (std::size_t i = 0; i < s.size(); ++i) s[i] *= env[i] * std::min(1.0f, Seconds(i) / 0.04f);
    MixIn(b, start, s, volume);
}

void Roar(Buffer& b, Rng& rng, float start, float length, float volume, float lo, float hi, float attack) {
    Buffer s = BandNoise(rng, length, lo, hi);
    float g = 0.7f, target = 0.7f;
    int count = 0;
    const float smooth = 1.0f / (0.06f * static_cast<float>(kRate));
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (--count <= 0) {  // slow gusts: a new level every 0.08-0.3 s, glided into
            target = rng.Range(0.45f, 1.0f);
            count = static_cast<int>(rng.Range(0.08f, 0.3f) * static_cast<float>(kRate));
        }
        g += (target - g) * smooth;
        const float t = Seconds(i);
        const float a = attack > 0.0f ? std::min(1.0f, t / attack) : 1.0f;
        const float rel = std::clamp((length - t) / std::max(0.05f, length * 0.35f), 0.0f, 1.0f);
        s[i] *= g * a * rel;
    }
    MixIn(b, start, s, volume);
}

void Rocks(Buffer& b, Rng& rng, float start, float length, float density, float volume) {
    const int n = std::max(1, static_cast<int>(density * length));
    for (int k = 0; k < n; ++k) {
        const float u = std::pow(rng.Uniform(), 1.6f);  // more early, thinning out
        const float t = start + length * u;
        const float size = rng.Range(0.3f, 1.0f);
        const float level = volume * size * (1.0f - 0.6f * u);
        Buffer knock = Seg(rng.Range(0.02f, 0.05f));
        const float c = Coef(rng.Range(600.0f, 2000.0f));
        const float tau = rng.Range(0.004f, 0.011f);
        float l1 = 0.0f, l2 = 0.0f;
        for (std::size_t i = 0; i < knock.size(); ++i) {
            l1 += c * (rng.Signed() - l1);
            l2 += c * (l1 - l2);
            knock[i] = l2 * std::exp(-Seconds(i) / tau);
        }
        PeakTo(knock);
        MixIn(b, t, knock, level * 0.55f);
        const float f = rng.Range(130.0f, 260.0f);
        Thump(b, t, level * 0.45f, f, f * 0.7f, rng.Range(0.025f, 0.06f), 0.3f);
    }
}

void Glugs(Buffer& b, Rng& rng, float start, float length, float density, float volume, float f0, float f1) {
    const int n = std::max(1, static_cast<int>(density * length));
    for (int k = 0; k < n; ++k) {
        const float t = start + rng.Range(0.0f, std::max(0.01f, length - 0.12f));
        const float f = rng.Range(f0, f1), len = rng.Range(0.07f, 0.15f), rise = rng.Range(1.8f, 2.6f);
        const std::size_t i0 = Index(t), m = Index(len);
        float ph = 0.0f;
        for (std::size_t i = 0; i < m && i0 + i < b.size(); ++i) {
            const float x = Seconds(i) / len;
            ph += kTwoPi * f * (1.0f + (rise - 1.0f) * x * x) / static_cast<float>(kRate);
            const float env = std::min(1.0f, x / 0.08f) * (1.0f - x) * (1.0f - x);
            b[i0 + i] += volume * rng.Range(0.6f, 1.0f) * env * (std::sin(ph) + 0.3f * std::sin(2.0f * ph));
        }
    }
}

void LowPass1(Buffer& b, float hz) {
    const float c = Coef(hz);
    float lp = 0.0f;
    for (float& v : b) {
        lp += c * (v - lp);
        v = lp;
    }
}

Buffer Finish(Buffer b, float peak, float fade, float drive, float highPass, float lowPass) {
    if (highPass > 0.0f) {
        HighPass(b, highPass);
        HighPass(b, highPass);
    }
    Drive(b, drive);
    if (lowPass > 0.0f) {  // the drive's harmonics above it would make the boom crunchy
        LowPass1(b, lowPass);
        LowPass1(b, lowPass);
    }
    FadeOut(b, fade);
    Normalize(b, peak);
    return b;
}

}  // namespace elymon::sfx::heavy

// Bodies of energy (VFX Overhaul, 2026-12-22): blasts, torn pressure fronts, breaths, claw arcs, plumes... Every shape
// is a density field built from noise that keeps moving and is eaten away with age, then cut into four flat tones: the
// cartoon look of the game with the life of a simulated flame. One shader, one batch per layer.
#include "render/FieldRenderer.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/MathUtils.h"
#include "rlgl.h"

namespace elymon {

using namespace elymon::math;

namespace {

constexpr const char* kFieldVs = R"(#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal;
in vec4 vertexColor;
uniform mat4 mvp;
out vec2 uv;
out vec4 par;
flat out vec3 info;
void main() {
    uv = vertexTexCoord;
    par = vertexColor;
    info = vertexNormal;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)";

// info = (age 0..1, seed, shape + 16 * ramp + glow / 2). par = (a, b, c, alpha).
constexpr const char* kFieldFs = R"(#version 330
in vec2 uv;
in vec4 par;
flat in vec3 info;
uniform sampler2D texture0;   // r soft noise, g ridges, b cells, a fine noise; repeats
uniform sampler2D rampMap;    // 4 tones per row
uniform float time;
out vec4 finalColor;
const float PI = 3.14159265;

vec4 nz(vec2 p) { return textureLod(texture0, p, 0.0); }
float out3(float x) { x = 1.0 - clamp(x, 0.0, 1.0); return 1.0 - x * x * x; }

void main() {
    float t = info.x, s = info.y;
    float code = floor(info.z);
    float glow = fract(info.z) * 2.0;
    int shape = int(mod(code, 16.0));
    int row = int(code / 16.0);
    float a = par.x, b = par.y, c = par.z;
    float r = length(uv), an = atan(uv.y, uv.x), ang = an / (2.0 * PI);
    float v = -1.0;       // density: below 0 nothing, above it the four tones
    float soft = 0.30;    // how far the light reaches past the body
    float fade = 1.0;
    vec2 o = vec2(s * 7.31, s * 3.17);

    if (shape == 0) {                                   // Blast
        float g = out3(t * 1.25 + 0.08);
        float front = mix(0.30, 0.86, g);
        vec2 q = uv / (0.45 + 0.75 * g);
        float n = nz(q * 0.30 + o).r, m = nz(q * 0.75 - o - uv * t * 0.10).r;
        float spike = nz(vec2(ang, s)).g;
        front *= 1.0 + (n - 0.5) * (0.5 + 0.9 * b) + (spike - 0.45) * a * 0.9;
        v = (front - r) / front * 1.7 + (m - 0.5) * 1.1;
        float gone = smoothstep(0.18, 1.0, t);
        v -= gone * (1.5 + (n - 0.5) * 2.2 + 0.9 * (1.0 - r / front));   // the middle burns out first
        v -= 0.35 * smoothstep(0.0, 0.35, t);
    } else if (shape == 1) {                            // Front
        float g = out3(t);
        float n = nz(vec2(ang, s + t * 0.12)).r, m = nz(vec2(ang * 4.0, r * 0.55 - t * 0.55 + s)).r;
        float ridge = nz(vec2(ang * 2.0, s * 2.0)).g;
        float tongue = nz(vec2(ang * 5.0 + s, r * 0.25 - t * 0.35 + s)).r, gap = nz(vec2(ang * 2.0 - s, s * 3.0 + t * 0.10)).r;
        float edge = mix(b * 0.9, 0.95, g) * (0.86 + 0.30 * (n - 0.35) + 0.20 * (tongue - 0.6) * (0.4 + t)) - 0.05 * ridge;
        float th = mix(0.14 + 0.36 * a, 0.05 + 0.16 * a, t) * (0.65 + 0.8 * n);
        float d = (edge - r) / th;
        v = d < 0.0 ? d * 6.0 : 1.15 - d * 1.05 + (m - 0.5) * 1.5 * min(1.0, d * 2.0 + 0.3);
        v -= smoothstep(0.30, 1.0, t) * 0.6 + smoothstep(0.48, 0.80, gap) * smoothstep(0.05, 0.7, t) * 2.0;   // open in places: never a closed ring
        fade = 1.0 - smoothstep(0.32, 0.72, t);          // gone before it can lie on the ground as ribbons
        if (b < 0.5) fade *= smoothstep(0.0, 0.55, d);   // no outline
        if (c > 0.0) v -= smoothstep(c * PI * 0.72, c * PI * (0.92 + 0.16 * n), abs(an)) * 2.4;
        soft = 0.22;
    } else if (shape == 2) {                            // Breath
        float lim = max(0.05, a * PI), g = out3(t * 1.35);
        float n = nz(vec2(an * 0.42 + s, r * 0.55 - t * 1.15 + s)).r;
        float m = nz(vec2(an * 1.15 - s, r * 1.10 - t * 1.90)).r;
        float side = (1.0 - abs(an) / (lim * (0.86 + 0.30 * n))) * (1.6 + r);
        float tip = (g * (0.86 + 0.26 * (n - 0.4)) - r) * 3.4;
        v = min(min(side, tip), 1.15 - 0.35 * r) + (m - 0.5) * (1.3 - 0.7 * b) + (n - 0.5) * 0.8;
        v = min(v, (r - 0.02) * 14.0);
        v -= smoothstep(0.30, 1.0, t) * (2.4 - 1.5 * r + m * 0.6);       // lets go at the mouth first
    } else if (shape == 3) {                            // Claw
        float lim = max(0.1, a * PI), head = mix(-lim, lim * 1.25, out3(t * 2.1));
        float x = clamp((an + lim) / (2.0 * lim), 0.0, 1.0);
        float taper = pow(max(0.0, sin(PI * pow(x, 0.75))), 0.8);
        float n = nz(vec2(r * 1.3 + s, an * 0.16 - t * 0.22 + s)).r;
        int cuts = max(1, int(c * 8.0 + 0.5));
        for (int i = 0; i < cuts; ++i) {
            float k = cuts == 1 ? 0.0 : float(i) / float(cuts - 1);
            float w = b * 0.85 * taper * (cuts == 1 ? 1.0 : 0.62 - 0.18 * abs(k - 0.5));
            float mid = cuts == 1 ? 0.88 : mix(0.90, 0.42, k);
            float late = head - 0.16 * k;
            float edge = (mid - r) / max(0.01, w * 0.22), inner = (r - (mid - w)) / max(0.01, w);
            float q = min(edge, inner * 1.5) + (n - 0.5) * 1.4 * (1.0 - clamp(edge * 0.25, 0.0, 1.0));
            q = min(q, 1.25);
            // One broad sweep is a brush stroke, not a slab: bands of it run along the arc behind the bright edge.
            if (cuts == 1) q -= smoothstep(0.25, 0.8, w) * smoothstep(0.6, 2.6, edge) * (2.1 * nz(vec2(r * 2.6 + s, an * 0.09 - t * 0.30 + s)).r - 0.15);
            q -= smoothstep(-0.02, 0.10, an - late) * 3.0 + smoothstep(lim * 0.96, lim, abs(an)) * 3.0;
            v = max(v, q);
        }
        v -= smoothstep(0.35, 1.0, t) * (1.5 + (1.0 - x) * 1.1 + n * 0.8);
        soft = 0.45;
    } else if (shape == 4) {                            // Streak
        float x = uv.x * 0.5 + 0.5;
        float n = nz(vec2(x * 0.9 - t * 0.9 + s, uv.y * 0.16 + s * 2.0)).r;
        float m = nz(vec2(x * 2.2 - t * 1.6 - s, uv.y * 0.34 + s)).r;
        float w = smoothstep(0.0, 0.85, x) * sqrt(max(0.0, 1.0 - smoothstep(0.90, 1.0, x) * 1.02)) * 0.80;
        v = (w - abs(uv.y)) / max(0.10, w) * 1.35 + (m - 0.5) * (0.7 + 1.1 * b) * (1.35 - x) + (n - 0.5) * 0.9 * (1.2 - x);
        v = min(v, 0.45 + x);
        v -= smoothstep(0.10, 1.0, t) * (2.4 - 1.1 * x + n * 0.5);
    } else if (shape == 5) {                            // Plume
        float h = uv.x * 0.5 + 0.5;
        float top = out3(t * 1.7) * (0.80 + 0.3 * nz(vec2(uv.y * 0.35 + s, s)).r);
        float sway = (nz(vec2(h * 0.35 - t * 0.5 + s, s * 3.0)).r - 0.5) * 0.5 * h;
        float w = mix(0.10 + 0.5 * a, 0.92, pow(h, 0.8)) * 0.85;
        float n = nz(vec2(h * 0.55 - t * 0.95 + s, uv.y * 0.30 - s)).r, m = nz(vec2(h * 1.3 - t * 1.7, uv.y * 0.7 + s)).r;
        v = (w - abs(uv.y - sway)) / w * 1.5 + (n - 0.5) * (0.5 + 1.2 * b) * (0.4 + h) + (m - 0.5) * 0.9 * (0.3 + h);
        v = min(v, (top - h) * 5.0);
        v = min(v, h * 9.0 - uv.y * uv.y * 1.6 + 0.05);
        v = min(v, 1.25 - 0.55 * h);
        v -= smoothstep(0.32, 1.0, t) * (2.3 - 1.2 * h + n * 0.6);
    } else if (shape == 6) {                            // Rays
        float k = floor(a * 32.0 + 5.5), cell = floor((ang + 0.5) * k), f = fract((ang + 0.5) * k) - 0.5;
        vec4 h = nz(vec2((cell + 0.5) * 0.137 + s, s * 5.0 + cell * 0.071));
        float L = out3(t * 2.4) * (0.35 + 0.62 * h.a), w = (0.10 + 0.55 * b * h.r) * (1.0 - r / max(0.01, L));
        v = r > L ? -1.0 : (w - abs(f + (h.g - 0.5) * 0.3)) / max(0.02, w) * 1.3;
        v -= smoothstep(0.0, 0.8, t) * max(0.0, 1.35 - r / max(0.05, L) * 1.1);   // they leave the middle
        v = max(v, (0.30 * (1.0 - t * 3.2) - r) * 7.0);
        v -= smoothstep(0.35, 1.0, t) * 1.6;
        soft = 0.6;
    } else if (shape == 7) {                            // Swirl
        float arms = max(1.0, floor(b * 8.0 + 0.5));
        float turn = an + log(r + 0.04) * (0.6 + a * 4.0) - t * 5.0 - time * 1.2;
        float n = nz(uv * 0.55 / (0.7 + 0.3 * r) + o - vec2(t * 0.2)).r, m = nz(vec2(turn / (2.0 * PI) * arms, r * 0.5 + s)).r;
        float g = out3(t * 1.6);
        v = cos(turn * arms) * 0.75 + (n - 0.5) * 1.4 + (m - 0.5) * 0.7 + 0.12;
        v = min(v, (g * (0.80 + 0.28 * n) - r) * 4.0);
        v -= (1.0 - smoothstep(c * 0.8, c * 0.8 + 0.18, r)) * 2.0;
        v -= smoothstep(0.55, 1.0, t) * (1.5 + n);
    } else if (shape == 8) {                            // Cloud
        float g = out3(t * 1.1);
        float n = nz(uv * 0.32 + o).r, m = nz(uv * 0.85 - o + vec2(t * 0.10, -t * 0.06)).r;
        float front = mix(0.42, 0.90, g);
        v = (front * (1.0 + (n - 0.5) * (0.6 + b)) - r) / front * 1.25 + (m - 0.5) * 0.42;
        float puff = smoothstep(-0.15, 1.05, v) * (1.0 - smoothstep(0.25, 1.0, t)) * par.w;   // soft all through: smoke and powder, never a liquid
        vec3 lit = mix(texelFetch(rampMap, ivec2(2, row), 0).rgb, texelFetch(rampMap, ivec2(3, row), 0).rgb, 0.4);
        lit = mix(texelFetch(rampMap, ivec2(1, row), 0).rgb, lit, smoothstep(0.20, 1.10, v + (n - 0.5) * 0.5));
        finalColor = vec4(lit, 1.0 - 0.4 * glow) * puff * (1.0 - smoothstep(0.86, 1.0, max(abs(uv.x), abs(uv.y))));
        if (puff < 0.004) discard;
        return;
    } else if (shape == 9) {                            // Stain: one still, soft tone; the ground shows through it
        vec2 q = mat2(0.80, 0.60, -0.60, 0.80) * uv;    // turned, so the texture's own rows never show
        float n = nz(uv * 0.42 + o).r, grain = 0.6 * nz(q * 0.9 - o).r + 0.4 * nz(q.yx * 2.1 + o).r;
        float edge = 0.84 + (nz(vec2(ang, s)).r - 0.5) * 0.36 * a;
        float cover = smoothstep(0.0, 0.42, (edge - r) / edge + (n - 0.5) * 0.30);
        cover *= 1.0 - c * smoothstep(0.34, 0.70, grain) * (1.1 - 0.6 * cover);
        cover *= smoothstep(0.0, 0.05, t) * (1.0 - smoothstep(0.62, 1.0, t)) * par.w;
        float k = b * 4.0;                              // char, then the four tones of the ramp
        vec3 tone = texelFetch(rampMap, ivec2(0, row), 0).rgb;
        tone = mix(mix(tone * 0.16, vec3(0.075, 0.055, 0.050), 0.6), tone, clamp(k, 0.0, 1.0));
        for (int i = 1; i < 4; ++i) tone = mix(tone, texelFetch(rampMap, ivec2(i, row), 0).rgb, clamp(k - float(i), 0.0, 1.0));
        finalColor = vec4(tone * cover, cover);
        if (cover < 0.004) discard;
        return;
    } else if (shape == 10) {                           // Comet
        float x = uv.x, flow = time * 2.3 + s * 9.0;
        float n = nz(vec2(x * 0.35 + flow * 0.45, uv.y * 0.30 + s)).r, m = nz(vec2(x * 0.85 + flow * 0.95, uv.y * 0.65 - s)).r;
        float head = (0.40 - length(vec2(x - 0.52, uv.y))) / 0.40 * 1.7;
        float k = clamp((0.52 - x) / (0.25 + 1.25 * a), 0.0, 1.0);
        float w = 0.42 * (1.0 - k);
        float tail = x < 0.52 && k < 1.0 ? (w - abs(uv.y + (n - 0.5) * 0.35 * k)) / max(0.06, w) * 1.2 - k * 0.55 + (m - 0.5) * 1.6 * k : -1.0;
        v = max(head + (m - 0.5) * 0.5, tail);
        soft = 0.45;
    } else {                                            // Dome
        float n = nz(uv * 0.5 + o + vec2(time * 0.06, time * 0.03)).r, m = nz(uv * 0.9 - o - vec2(time * 0.09, 0.0)).g;
        float g = out3(t * 5.0), edge = 0.88 * g;
        v = r > edge ? (edge - r) * 14.0 : smoothstep(0.62, 1.0, r / edge) * 1.15 + (m - 0.62) * 0.75 + (n - 0.62) * 0.8;
        v -= smoothstep(0.72, 1.0, t) * (1.2 + n);
    }

    if (shape == 7 || (shape == 1 && b < 0.5)) {        // pressure and wind: soft light, no bands of liquid (a wave that is a projectile stays solid)
        float w = smoothstep(-0.10, 1.10, v) * par.w * fade * (1.0 - smoothstep(0.88, 1.0, max(abs(uv.x), abs(uv.y)))) * 0.85;
        vec3 lit = mix(texelFetch(rampMap, ivec2(1, row), 0).rgb, texelFetch(rampMap, ivec2(3, row), 0).rgb, smoothstep(0.35, 1.25, v));
        finalColor = vec4(lit, 1.0 - 0.6 * glow) * w;
        if (w < 0.004) discard;
        return;
    }

    float aa = fwidth(v) * 0.7 + 0.012;
    vec3 c0 = texelFetch(rampMap, ivec2(0, row), 0).rgb, c1 = texelFetch(rampMap, ivec2(1, row), 0).rgb;
    vec3 c2 = texelFetch(rampMap, ivec2(2, row), 0).rgb, c3 = texelFetch(rampMap, ivec2(3, row), 0).rgb;
    float body = smoothstep(-aa, aa, v);
    vec3 col = mix(c0, c1, smoothstep(0.16 - aa, 0.16 + aa, v));
    col = mix(col, c2, smoothstep(0.52 - aa, 0.52 + aa, v));
    col = mix(col, c3, smoothstep(0.92 - aa, 0.92 + aa, v));
    // Bright tones are light (added), the rim is matter (covers): the shape reads on snow as well as at night.
    float hot = smoothstep(0.10, 1.0, v) * glow;
    float halo = v < 0.0 ? smoothstep(-soft, 0.0, v) : 1.0;
    halo *= halo * (1.0 - body) * glow * 0.42;
    float cut = 1.0 - smoothstep(0.90, 1.0, max(abs(uv.x), abs(uv.y)));   // never a square edge
    float al = par.w * cut * fade;
    vec3 rgb = col * body + c1 * halo;
    finalColor = vec4(rgb, body * (1.0 - 0.55 * hot)) * al;
    if (finalColor.a + max(rgb.r, max(rgb.g, rgb.b)) * al < 0.004) discard;
}
)";

constexpr int kNoiseSize = 256;

unsigned int Mix32(unsigned int h) {
    h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16;
    return h;
}
float Lattice(int x, int y, int period, unsigned int seed) {
    x = ((x % period) + period) % period;
    y = ((y % period) + period) % period;
    return static_cast<float>(Mix32(static_cast<unsigned int>(x) * 73856093u ^ static_cast<unsigned int>(y) * 19349663u ^ seed) & 0xffffu) / 65535.0f;
}
float ValueNoise(float x, float y, int period, unsigned int seed) {
    const int ix = static_cast<int>(std::floor(x)), iy = static_cast<int>(std::floor(y));
    float fx = x - static_cast<float>(ix), fy = y - static_cast<float>(iy);
    fx = fx * fx * (3.0f - 2.0f * fx);
    fy = fy * fy * (3.0f - 2.0f * fy);
    return Lerp(Lerp(Lattice(ix, iy, period, seed), Lattice(ix + 1, iy, period, seed), fx),
                Lerp(Lattice(ix, iy + 1, period, seed), Lattice(ix + 1, iy + 1, period, seed), fx), fy);
}

// Tiles without a seam: every octave's lattice repeats with the texture. The soft channel is stretched to use 0..1.
Texture2D MakeNoise() {
    std::vector<unsigned char> px(static_cast<std::size_t>(kNoiseSize * kNoiseSize * 4));
    auto byte = [](float v) { return static_cast<unsigned char>(std::clamp(v, 0.0f, 1.0f) * 255.0f); };
    for (int y = 0; y < kNoiseSize; ++y) {
        for (int x = 0; x < kNoiseSize; ++x) {
            const float u = static_cast<float>(x) / kNoiseSize, w = static_cast<float>(y) / kNoiseSize;
            float soft = 0.0f, ridge = 0.0f, amp = 0.5f, sum = 0.0f;
            for (int o = 0; o < 4; ++o) {
                const int period = 6 << o;
                const float n = ValueNoise(u * static_cast<float>(period), w * static_cast<float>(period), period, 11u + static_cast<unsigned int>(o) * 7u);
                const float m = ValueNoise(u * static_cast<float>(period), w * static_cast<float>(period), period, 97u + static_cast<unsigned int>(o) * 5u);
                soft += n * amp;
                ridge += (1.0f - std::fabs(m * 2.0f - 1.0f)) * amp;
                sum += amp;
                amp *= 0.5f;
            }
            soft = (soft / sum - 0.5f) * 1.75f + 0.5f;
            ridge = (ridge / sum - 0.35f) * 1.7f;
            float cell = 1.0f;  // distance to the nearest of 8 x 8 scattered points
            const float cx = u * 8.0f, cy = w * 8.0f;
            for (int j = -1; j <= 1; ++j) {
                for (int i = -1; i <= 1; ++i) {
                    const int gx = static_cast<int>(cx) + i, gy = static_cast<int>(cy) + j;
                    const float dx = static_cast<float>(gx) + Lattice(gx, gy, 8, 5u) - cx, dy = static_cast<float>(gy) + Lattice(gx, gy, 8, 6u) - cy;
                    cell = std::min(cell, std::sqrt(dx * dx + dy * dy));
                }
            }
            const std::size_t i = static_cast<std::size_t>((y * kNoiseSize + x) * 4);
            px[i] = byte(soft);
            px[i + 1] = byte(ridge);
            px[i + 2] = byte(cell);
            px[i + 3] = byte(Lattice(x, y, kNoiseSize, 41u));
        }
    }
    Image img{px.data(), kNoiseSize, kNoiseSize, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    Texture2D tex = LoadTextureFromImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(tex, TEXTURE_WRAP_REPEAT);
    return tex;
}

Texture2D MakeRamps() {
    const int rows = static_cast<int>(VfxRamp::Count);
    std::vector<Color> px;
    for (int r = 0; r < rows; ++r) {
        for (int t = 0; t < 4; ++t) px.push_back(RampTone(static_cast<VfxRamp>(r), t));
    }
    Image img{px.data(), 4, rows, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    return LoadTextureFromImage(img);
}

}  // namespace

FieldRenderer::~FieldRenderer() { Unload(); }

void FieldRenderer::Unload() {
    if (IsWindowReady()) {
        if (shader_.id != 0) UnloadShader(shader_);
        if (noise_.id != 0) UnloadTexture(noise_);
        if (ramps_.id != 0) UnloadTexture(ramps_);
    }
    shader_ = {};
    noise_ = ramps_ = {};
}

void FieldRenderer::Init() {
    Unload();
    shader_ = LoadShaderFromMemory(kFieldVs, kFieldFs);
    if (!IsShaderValid(shader_) || shader_.id == rlGetShaderIdDefault()) {
        TraceLog(LOG_WARNING, "VFX: the energy field shader did not compile, skills use particles only");
        shader_ = {};
        return;
    }
    timeLoc_ = GetShaderLocation(shader_, "time");
    rampLoc_ = GetShaderLocation(shader_, "rampMap");
    noise_ = MakeNoise();
    ramps_ = MakeRamps();
}

void FieldRenderer::Begin(float time) const {
    const float t = std::fmod(time, 600.0f);
    rlDrawRenderBatchActive();
    rlSetBlendMode(RL_BLEND_ALPHA_PREMULTIPLY);
    BeginShaderMode(shader_);
    SetShaderValue(shader_, timeLoc_, &t, SHADER_UNIFORM_FLOAT);
    SetShaderValueTexture(shader_, rampLoc_, ramps_);
    rlSetTexture(noise_.id);
    rlBegin(RL_QUADS);
}

void FieldRenderer::Put(const VfxField& f) const {
    const float t = std::clamp(f.age / std::max(0.001f, f.life), 0.0f, 0.999f);
    const float k = f.size * Lerp(1.0f, f.sizeEnd, t);
    const Vector2 x = Scale(FromAngle(f.rotation), k * f.aspect), y = Scale(Vector2{-std::sin(f.rotation), std::cos(f.rotation)}, k);
    const float code = static_cast<float>(static_cast<int>(f.shape) + 16 * static_cast<int>(f.ramp)) + std::clamp(f.glow, 0.0f, 0.98f) * 0.5f;
    auto byte = [](float v) { return static_cast<unsigned char>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f); };
    const float side = f.mirror ? -1.0f : 1.0f;
    static constexpr Vector2 kCorner[4] = {{-1.0f, -1.0f}, {-1.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, -1.0f}};
    rlNormal3f(t, f.seed, code);
    rlColor4ub(byte(f.a), byte(f.b), byte(f.c), byte(f.alpha));
    for (const Vector2& c : kCorner) {
        rlTexCoord2f(c.x, c.y * side);
        rlVertex2f(f.position.x + x.x * c.x + y.x * c.y, f.position.y + x.y * c.x + y.y * c.y);
    }
}

void FieldRenderer::End() const {
    rlEnd();
    rlSetTexture(0);
    EndShaderMode();
    rlSetBlendMode(RL_BLEND_ALPHA);
}

void FieldRenderer::Draw(const std::vector<VfxField>& fields, int layer, Rectangle view, float time) const {
    if (!Ready()) return;
    bool open = false;
    for (const VfxField& f : fields) {
        if (f.layer != layer || f.delay > 0.0f) continue;
        const float reach = f.size * std::max(1.0f, f.sizeEnd) * std::sqrt(1.0f + f.aspect * f.aspect);
        if (!RectsOverlap(view, {f.position.x - reach, f.position.y - reach, reach * 2.0f, reach * 2.0f})) continue;
        if (!open) Begin(time);
        open = true;
        Put(f);
    }
    if (open) End();
}

}  // namespace elymon

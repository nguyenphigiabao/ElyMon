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

vec2 hash2(vec2 p) { return fract(sin(vec2(dot(p, vec2(127.1, 311.7)), dot(p, vec2(269.5, 183.3)))) * 43758.5453); }
// Plates that jostle: x = distance to the nearest crack, yz = the way to it, w = the plate's own number.
vec4 plates(vec2 x, float drift) {
    vec2 n = floor(x), f = fract(x), home = vec2(0.0), mr = vec2(8.0);
    for (int k = 0; k < 9; ++k) {
        vec2 g = vec2(k % 3 - 1, k / 3 - 1), q = g + 0.5 + 0.40 * sin(drift + 6.2831 * hash2(n + g)) - f;
        if (dot(q, q) < dot(mr, mr)) { mr = q; home = g; }
    }
    vec4 best = vec4(8.0, 0.0, 0.0, hash2(n + home + 17.0).x);
    float sum = 0.0;                                    // a soft minimum: corners are worn round, so the fire pools where cracks meet
    for (int k = 0; k < 9; ++k) {
        if (k == 4) continue;
        vec2 g = home + vec2(k % 3 - 1, k / 3 - 1), q = g + 0.5 + 0.40 * sin(drift + 6.2831 * hash2(n + g)) - f, e = normalize(q - mr);
        float near = dot(0.5 * (mr + q), e);
        if (near < best.x) best.xyz = vec3(near, e);
        sum += exp(-13.0 * near);
    }
    best.x = -log(sum) / 13.0;
    return best;
}

// A saw of straight edges round the circle: random heights at n corners, joined by lines.
float broken(float turn, float n, float seed) {
    float u = turn * n, i = floor(u);
    return mix(hash2(vec2(mod(i, n), seed)).x, hash2(vec2(mod(i + 1.0, n), seed)).x, u - i);
}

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
        if (b < 0.89) fade *= smoothstep(0.0, 0.55, d);  // no outline (the wave of a shot, b = 0.9, keeps its lip)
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
    } else if (shape == 12) {                           // Lava (owner's picture, 2026-12-23): black crust broken into plates, fire in the cracks between them
        float px = c * 600.0, big = 21.0 + px * 0.048;  // everything inside is in world units, so a puddle and a lake have one grain
        float open = clamp(t / max(a, 0.004), 0.0, 1.0), cool = smoothstep(1.0 - b, 1.0, t);
        float sn = sin(s * 40.0), cs = cos(s * 40.0);
        mat2 spin = mat2(cs, sn, -sn, cs);              // no two pools show the same plates
        vec2 p = spin * uv * px, light = spin * vec2(-0.55, -0.83);
        vec2 w = p / big + o + 0.9 * (vec2(nz(p / (big * 9.0) + o).r, nz(p.yx / (big * 9.0) - o).r) - 0.5) + 0.26 * (vec2(nz(p / (big * 3.6) - o).r, nz(p.yx / (big * 3.6) + o).r) - 0.5);
        float wob = 0.60 * sin(an * 2.0 + s * 17.0) + 0.40 * sin(an * 3.0 - s * 29.0);
        float d = ((0.76 + 0.07 * wob) * out3(open) * (1.0 + 0.08 * sin(PI * open)) * (1.0 - 0.10 * cool) - r) * px;
        if (d < -0.10 * px - 6.0 - big * 0.4) discard;  // more than half of the square lies outside: the plates are the costly part
        vec4 A = plates(w, time * 0.40), B = plates(w * 2.15 + 5.0, time * 0.55);
        d += (A.w - 0.5) * big * 0.75;                  // whole plates stick out of the shore
        // Heat wanders below: wide yellow rivers where it is hot, hairline cracks in heavy slabs where it is not.
        float heat = smoothstep(0.30, 0.74, nz(p / (big * 13.0) - o + vec2(time * 0.012, -time * 0.009)).r);
        heat = clamp(0.92 * heat + 0.6 * (1.0 - smoothstep(0.0, a + 0.20, t)), 0.0, 1.0) + 0.34 * (1.0 - smoothstep(0.10, 0.62, r));   // hottest in the middle, where a black beast often stands
        heat = min(heat, 1.0) * (1.0 - cool) * smoothstep(-2.0, big * 0.9, d);
        float h = min(A.x * big - mix(1.0, big * 0.115, heat), B.x * big / 2.15 - mix(-1.8, big * 0.040, heat));   // height over the fire
        float flow = nz(p / (big * 7.0) + vec2(time * 0.06, -time * 0.045)).r;
        float hot = -h / (big * 0.085) * (0.75 + 0.5 * flow) + (heat - 0.45) * 0.5 + (flow - 0.5) * 0.9 - 1.6 * cool;
        vec3 ember = mix(texelFetch(rampMap, ivec2(0, row), 0).rgb, vec3(0.50, 0.05, 0.02), 0.6);   // lava first, the pet's own colour second
        vec3 red = mix(texelFetch(rampMap, ivec2(1, row), 0).rgb, vec3(0.93, 0.20, 0.02), 0.7);
        vec3 orange = mix(texelFetch(rampMap, ivec2(2, row), 0).rgb, vec3(1.00, 0.46, 0.01), 0.85);
        vec3 yellow = mix(texelFetch(rampMap, ivec2(3, row), 0).rgb, vec3(1.00, 0.80, 0.06), 0.90);   // next to no blue: it stays gold under the blue light of night
        vec3 fire = mix(ember, red, smoothstep(-0.35, 0.05, hot));
        fire = mix(fire, orange, smoothstep(0.22, 0.42, hot));
        fire = mix(fire, yellow, smoothstep(0.72, 1.00, hot));
        // The crust: charred rock in three flat tones, each plate lit along its upper left edge, still red where the fire licks it.
        bool large = A.x * big < B.x * big / 2.15 + 2.0;
        float face = dot(large ? A.yz : B.yz, light), grain = 0.65 * nz(p / 62.0 + o).g + 0.35 * nz(p.yx / 27.0 - o).r + (B.w - 0.5) * 0.22;
        vec3 rock = mix(vec3(0.085, 0.055, 0.055), vec3(0.165, 0.112, 0.102), smoothstep(0.40, 0.46, grain));
        rock = mix(rock, vec3(0.27, 0.195, 0.175), smoothstep(0.66, 0.72, grain + 0.30 * face * (1.0 - smoothstep(big * 0.10, big * 0.26, h))));
        rock *= 1.0 - 0.45 * smoothstep(0.1, 0.5, -face) * (1.0 - smoothstep(big * 0.08, big * 0.20, h));
        rock = mix(rock, ember, 0.85 * (0.35 + 0.65 * heat) * (1.0 - cool) * (1.0 - smoothstep(0.0, 1.6 + big * 0.10, h)));
        vec3 col = mix(fire, rock, smoothstep(-0.7, 0.7, h));
        col = mix(col, vec3(0.075, 0.040, 0.038), 1.0 - smoothstep(1.6, 3.0, d));
        float cover = smoothstep(-0.8, 0.8, d) * (1.0 - cool * cool * cool) * par.w;
        float out1 = 1.0 - smoothstep(-0.8, 0.8, d), char1 = smoothstep(-0.10 * px - 6.0, 0.0, d) * out1 * (1.0 - cool) * par.w;   // the ground round it is singed and lit
        finalColor = vec4(col * cover + red * 0.30 * glow * char1 * char1, cover + 0.50 * char1);
        if (finalColor.a + finalColor.r < 0.004) discard;
        return;
    } else if (shape == 13) {                           // Ice (owner, 2026-12-24): one frozen sheet, great slabs with white cracks through them; it lies still
        float px = c * 1200.0, big = 104.0;             // world units: the grain does not depend on the size
        float open = clamp(t / max(a, 0.004), 0.0, 1.0), gone = smoothstep(1.0 - b, 1.0, t);
        float sn = sin(s * 40.0), cs = cos(s * 40.0);
        mat2 spin = mat2(cs, sn, -sn, cs);
        vec2 p = spin * uv * px, light = spin * vec2(-0.55, -0.83);
        vec2 w = p / big + o + 0.55 * (vec2(nz(p / 560.0 + o).r, nz(p.yx / 560.0 - o).r) - 0.5) + 0.12 * (vec2(nz(p / 130.0 - o).r, nz(p.yx / 130.0 + o).r) - 0.5);
        float wob = 0.6 * sin(an * 3.0 + s * 17.0) + 0.4 * sin(an * 5.0 - s * 29.0);
        float d = ((0.80 + 0.02 * wob) * out3(open) - r) * px;
        d += 58.0 * (broken(ang + 0.5, 31.0, s * 91.0) - 0.5) + 20.0 * (broken(ang + 0.5, 97.0, s * 53.0) - 0.5);   // a rim snapped off in straight lines
        if (d < -70.0) discard;
        vec4 A = plates(w, 1.7), B = plates(w * 2.7 + 5.0, 4.1);
        float slab = A.x * big, chip = B.x * big / 2.7;
        // Three flat tones of ice, deep where it is thick; every slab a little different.
        float deep = 0.62 * nz(p / 640.0 + o).r + 0.24 * nz(p.yx / 210.0 - o).r + 0.30 * (A.w - 0.5) + 0.10 * (B.w - 0.5);
        vec3 c0 = texelFetch(rampMap, ivec2(0, row), 0).rgb, c1 = texelFetch(rampMap, ivec2(1, row), 0).rgb;
        vec3 c2 = texelFetch(rampMap, ivec2(2, row), 0).rgb, c3 = texelFetch(rampMap, ivec2(3, row), 0).rgb;
        vec3 ice = mix(mix(c0, c1, 0.42), mix(c0, c1, 0.80), smoothstep(0.30, 0.33, deep));
        ice = mix(ice, mix(c1, c2, 0.38), smoothstep(0.50, 0.53, deep));
        // Slabs have an edge: lit towards the light, shaded away from it, as if cut from thick glass.
        float face = dot(A.yz, light);
        float bevel = 1.0 - smoothstep(7.0, 9.0, slab);
        ice = mix(ice, c2, 0.75 * bevel * smoothstep(0.15, 0.35, face));
        ice = mix(ice, c0, 0.50 * bevel * smoothstep(0.15, 0.35, -face));
        // Cracks: long white ones between the slabs, hairlines inside some of them. They gape when it breaks up.
        float hair = smoothstep(0.52, 0.60, nz(p / 300.0 - o).g + 0.25 * (A.w - 0.5));
        float wide = 2.6 + 7.0 * gone;
        float crack = max(1.0 - smoothstep(wide - 0.9, wide + 0.9, slab), hair * (1.0 - smoothstep(0.3, 1.9, chip)));
        ice = mix(ice, mix(c2, c3, 0.8), crack);
        // Gloss: short slanting strokes of light.
        vec2 g = vec2(dot(p, spin * vec2(0.80, 0.60)), dot(p, spin * vec2(-0.60, 0.80)));
        float gloss = smoothstep(0.70, 0.73, nz(vec2(g.x / 150.0, g.y / 900.0) + o).r) * smoothstep(0.52, 0.56, nz(p / 420.0 + 3.0 * o).r) * (1.0 - crack);
        ice = mix(ice, c3, 0.55 * gloss);
        // Rime grows on the rim and where it has only just frozen.
        float fresh = 1.0 - smoothstep(0.0, a * 2.2 + 0.01, t);
        float fine = nz(p / 90.0 + o).r;
        float rime = 1.0 - smoothstep(10.0, 13.0, d - 34.0 * fine - 120.0 * fresh * fine);
        ice = mix(ice, mix(c2, c3, 0.75), rime * 0.92);
        ice = mix(ice, mix(c0, vec3(0.05, 0.12, 0.24), 0.35), 1.0 - smoothstep(2.6, 4.2, d));   // the drawn outline
        // It breaks up slab by slab.
        float rest = 1.0 - smoothstep(0.0, 0.22, gone * 1.22 - A.w);
        float cover = smoothstep(-0.8, 0.8, d) * rest * par.w;
        float frost = smoothstep(-58.0, 0.0, d + 30.0 * (fine - 0.5)) * (1.0 - smoothstep(-0.8, 0.8, d)) * (1.0 - gone) * 0.55 * par.w;   // hoar on the ground round it
        finalColor = vec4(ice * cover + c3 * frost, cover + frost);
        if (finalColor.a < 0.004) discard;
        return;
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

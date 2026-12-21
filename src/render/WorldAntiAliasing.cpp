#include "render/WorldAntiAliasing.h"

#include "rlgl.h"

namespace elymon {

namespace {
#if defined(_WIN32)
#define ELYMON_GLAPI __stdcall
#else
#define ELYMON_GLAPI
#endif
using GlGetIntegerv = void(ELYMON_GLAPI*)(unsigned int, int*);
using GlToggle = void(ELYMON_GLAPI*)(unsigned int);
constexpr unsigned int kGlSamples = 0x80A9;
constexpr unsigned int kGlMultisample = 0x809D;

// FXAA 3.11 (quality variant, after T. Lottes). Subpixel blending is kept at 0.5 instead of
// the usual 0.75 so fine VFX sparks and creature details stay crisp.
constexpr const char* kFxaaFs = R"(#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
uniform vec2 texel;
out vec4 finalColor;

const float EDGE_MIN = 0.0312;
const float EDGE_MAX = 0.125;
const float SUBPIX = 0.5;
const float QUALITY[12] = float[](1.0, 1.0, 1.0, 1.0, 1.0, 1.5, 2.0, 2.0, 2.0, 2.0, 4.0, 8.0);

float luma(vec3 c) { return sqrt(dot(c, vec3(0.299, 0.587, 0.114))); }
float lumaAt(vec2 p) { return luma(texture(texture0, p).rgb); }

void main() {
    vec2 uv = fragTexCoord;
    vec3 colorCenter = texture(texture0, uv).rgb;
    float lumaC = luma(colorCenter);
    float lumaD = luma(textureOffset(texture0, uv, ivec2(0, -1)).rgb);
    float lumaU = luma(textureOffset(texture0, uv, ivec2(0, 1)).rgb);
    float lumaL = luma(textureOffset(texture0, uv, ivec2(-1, 0)).rgb);
    float lumaR = luma(textureOffset(texture0, uv, ivec2(1, 0)).rgb);
    float lumaMin = min(lumaC, min(min(lumaD, lumaU), min(lumaL, lumaR)));
    float lumaMax = max(lumaC, max(max(lumaD, lumaU), max(lumaL, lumaR)));
    float range = lumaMax - lumaMin;
    if (range < max(EDGE_MIN, lumaMax * EDGE_MAX)) {
        finalColor = vec4(colorCenter, 1.0);
        return;
    }
    float lumaDL = luma(textureOffset(texture0, uv, ivec2(-1, -1)).rgb);
    float lumaUR = luma(textureOffset(texture0, uv, ivec2(1, 1)).rgb);
    float lumaUL = luma(textureOffset(texture0, uv, ivec2(-1, 1)).rgb);
    float lumaDR = luma(textureOffset(texture0, uv, ivec2(1, -1)).rgb);
    float lumaDU = lumaD + lumaU;
    float lumaLR = lumaL + lumaR;
    float cornersL = lumaDL + lumaUL;
    float cornersD = lumaDL + lumaDR;
    float cornersR = lumaDR + lumaUR;
    float cornersU = lumaUR + lumaUL;
    float edgeH = abs(-2.0 * lumaL + cornersL) + abs(-2.0 * lumaC + lumaDU) * 2.0 + abs(-2.0 * lumaR + cornersR);
    float edgeV = abs(-2.0 * lumaU + cornersU) + abs(-2.0 * lumaC + lumaLR) * 2.0 + abs(-2.0 * lumaD + cornersD);
    bool horizontal = edgeH >= edgeV;

    float luma1 = horizontal ? lumaD : lumaL;
    float luma2 = horizontal ? lumaU : lumaR;
    float gradient1 = luma1 - lumaC;
    float gradient2 = luma2 - lumaC;
    bool steepest1 = abs(gradient1) >= abs(gradient2);
    float gradientScaled = 0.25 * max(abs(gradient1), abs(gradient2));
    float stepLength = horizontal ? texel.y : texel.x;
    float lumaLocal;
    if (steepest1) {
        stepLength = -stepLength;
        lumaLocal = 0.5 * (luma1 + lumaC);
    } else {
        lumaLocal = 0.5 * (luma2 + lumaC);
    }
    vec2 edgeUv = uv;
    if (horizontal) edgeUv.y += stepLength * 0.5; else edgeUv.x += stepLength * 0.5;

    vec2 offset = horizontal ? vec2(texel.x, 0.0) : vec2(0.0, texel.y);
    vec2 uv1 = edgeUv - offset;
    vec2 uv2 = edgeUv + offset;
    float end1 = lumaAt(uv1) - lumaLocal;
    float end2 = lumaAt(uv2) - lumaLocal;
    bool reached1 = abs(end1) >= gradientScaled;
    bool reached2 = abs(end2) >= gradientScaled;
    if (!reached1) uv1 -= offset;
    if (!reached2) uv2 += offset;
    for (int i = 2; i < 12 && !(reached1 && reached2); ++i) {
        if (!reached1) end1 = lumaAt(uv1) - lumaLocal;
        if (!reached2) end2 = lumaAt(uv2) - lumaLocal;
        reached1 = abs(end1) >= gradientScaled;
        reached2 = abs(end2) >= gradientScaled;
        if (!reached1) uv1 -= offset * QUALITY[i];
        if (!reached2) uv2 += offset * QUALITY[i];
    }
    float distance1 = horizontal ? (uv.x - uv1.x) : (uv.y - uv1.y);
    float distance2 = horizontal ? (uv2.x - uv.x) : (uv2.y - uv.y);
    bool direction1 = distance1 < distance2;
    float pixelOffset = -min(distance1, distance2) / (distance1 + distance2) + 0.5;
    bool centerSmaller = lumaC < lumaLocal;
    bool correct = ((direction1 ? end1 : end2) < 0.0) != centerSmaller;
    float finalOffset = correct ? pixelOffset : 0.0;

    float lumaAverage = (1.0 / 12.0) * (2.0 * (lumaDU + lumaLR) + cornersL + cornersR);
    float sub1 = clamp(abs(lumaAverage - lumaC) / range, 0.0, 1.0);
    float sub2 = (-2.0 * sub1 + 3.0) * sub1 * sub1;
    finalOffset = max(finalOffset, sub2 * sub2 * SUBPIX);

    vec2 finalUv = uv;
    if (horizontal) finalUv.y += finalOffset * stepLength; else finalUv.x += finalOffset * stepLength;
    finalColor = vec4(texture(texture0, finalUv).rgb, 1.0);
}
)";
}  // namespace

WorldAntiAliasing::~WorldAntiAliasing() { Unload(); }

void WorldAntiAliasing::Init() {
    if (auto getInt = reinterpret_cast<GlGetIntegerv>(rlGetProcAddress("glGetIntegerv"))) getInt(kGlSamples, &msaaSamples_);
    fxaa_ = LoadShaderFromMemory(nullptr, kFxaaFs);
    if (!IsShaderValid(fxaa_)) {
        TraceLog(LOG_WARNING, "RENDER: FXAA shader failed to compile, FXAA disabled");
        fxaa_ = Shader{};
    } else {
        texelLoc_ = GetShaderLocation(fxaa_, "texel");
    }
    TraceLog(LOG_INFO, "RENDER: framebuffer MSAA samples = %d, FXAA %s", msaaSamples_, FxaaAvailable() ? "ready" : "unavailable");
}

AntiAliasing WorldAntiAliasing::Effective(AntiAliasing wanted) const {
    if (wanted == AntiAliasing::Msaa && !MsaaAvailable()) wanted = AntiAliasing::Fxaa;
    if (wanted == AntiAliasing::Fxaa && !FxaaAvailable()) wanted = AntiAliasing::Off;
    return wanted;
}

void WorldAntiAliasing::SetMultisample(bool on) {
    if (!MsaaAvailable()) return;
    static const auto enable = reinterpret_cast<GlToggle>(rlGetProcAddress("glEnable"));
    static const auto disable = reinterpret_cast<GlToggle>(rlGetProcAddress("glDisable"));
    rlDrawRenderBatchActive();  // what is already batched keeps the old state
    if (on && enable) enable(kGlMultisample);
    if (!on && disable) disable(kGlMultisample);
}

void WorldAntiAliasing::Begin(AntiAliasing wanted) {
    active_ = Effective(wanted);
    begun_ = true;
    if (active_ == AntiAliasing::Off) {
        SetMultisample(false);
    } else if (active_ == AntiAliasing::Fxaa) {
        const int w = GetScreenWidth();
        const int h = GetScreenHeight();
        if (target_.id == 0 || target_.texture.width != w || target_.texture.height != h) {
            if (target_.id != 0) UnloadRenderTexture(target_);
            target_ = LoadRenderTexture(w, h);  // only when the window size changes
            SetTextureFilter(target_.texture, TEXTURE_FILTER_BILINEAR);
            SetTextureWrap(target_.texture, TEXTURE_WRAP_CLAMP);
        }
        BeginTextureMode(target_);
    }
}

void WorldAntiAliasing::End() {
    if (!begun_) return;
    begun_ = false;
    if (active_ == AntiAliasing::Off) {
        SetMultisample(true);
    } else if (active_ == AntiAliasing::Fxaa) {
        EndTextureMode();
        const float w = static_cast<float>(target_.texture.width);
        const float h = static_cast<float>(target_.texture.height);
        const Vector2 texel{1.0f / w, 1.0f / h};
        BeginShaderMode(fxaa_);
        SetShaderValue(fxaa_, texelLoc_, &texel, SHADER_UNIFORM_VEC2);
        rlSetBlendFactors(RL_ONE, RL_ZERO, RL_FUNC_ADD);  // plain copy: the shader writes alpha 1
        BeginBlendMode(BLEND_CUSTOM);
        DrawTextureRec(target_.texture, {0.0f, 0.0f, w, -h}, {0.0f, 0.0f}, WHITE);  // render textures are upside down
        EndBlendMode();
        EndShaderMode();
    }
}

void WorldAntiAliasing::Unload() {
    if (target_.id != 0) UnloadRenderTexture(target_);
    target_ = RenderTexture2D{};
    if (fxaa_.id != 0) UnloadShader(fxaa_);
    fxaa_ = Shader{};
}

}  // namespace elymon

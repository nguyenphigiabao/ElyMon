#include "render/WorldPost.h"

#include "core/Profiler.h"

#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "rlgl.h"

#if defined(_WIN32)
#define ELYMON_GLAPI __stdcall
#else
#define ELYMON_GLAPI
#endif

namespace elymon {

using namespace elymon::math;

namespace {

constexpr unsigned int kGlTexture2D = 0x0DE1;
using GlCopyTexSubImage2D = void(ELYMON_GLAPI*)(unsigned int, int, int, int, int, int, int, int);

// Pixels that are bright AND stand in a light: snow, sand and white fur never glow by themselves.
constexpr const char* kBrightFs = R"(#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
uniform sampler2D lightMap;
uniform vec2 texel;
uniform float cut;
uniform vec3 ambient;
out vec4 finalColor;
void main() {
    vec3 c = vec3(0.0);
    for (int y = 0; y < 2; ++y) for (int x = 0; x < 2; ++x) c += texture(texture0, fragTexCoord + (vec2(x, y) - 0.5) * texel * 2.0).rgb;
    c *= 0.25;
    vec3 l = texture(lightMap, fragTexCoord).rgb;
    float lit = smoothstep(0.06, 0.60, max(l.r, max(l.g, l.b)));
    c *= min(ambient + l, vec3(1.0));                           // as bright as it will be seen
    float peak = max(c.r, max(c.g, c.b));
    float sat = peak - min(c.r, min(c.g, c.b));                 // coloured light glows more than plain white
    float keep = smoothstep(cut, 1.0, peak) * lit * (0.22 + 0.78 * smoothstep(0.08, 0.45, sat));
    finalColor = vec4(c * keep, 1.0);
}
)";

constexpr const char* kBlurFs = R"(#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
uniform vec2 stepUv;
out vec4 finalColor;
void main() {
    vec3 c = texture(texture0, fragTexCoord).rgb * 0.227027;
    c += (texture(texture0, fragTexCoord + stepUv * 1.384615).rgb + texture(texture0, fragTexCoord - stepUv * 1.384615).rgb) * 0.316216;
    c += (texture(texture0, fragTexCoord + stepUv * 3.230769).rgb + texture(texture0, fragTexCoord - stepUv * 3.230769).rgb) * 0.070270;
    finalColor = vec4(c, 1.0);
}
)";

constexpr const char* kCompositeFs = R"(#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;   // the world, unlit
uniform sampler2D lightMap;
uniform sampler2D bloomMap;
uniform vec2 screen;          // pixels
uniform vec4 view;            // world rectangle on screen
uniform float time;
uniform vec3 ambient;
uniform vec3 gains;           // lights, bloom, cloud shadows
uniform vec4 fog;             // colour, density
uniform vec2 drift;
uniform vec2 focus;           // 0..1, y down
uniform vec4 grade;           // saturation, warmth, vignette, lightning
uniform vec4 wash;            // biome tint
uniform vec2 heat;            // everywhere, over hot lights
uniform vec4 rings[6];        // screen position (px, y down), radius (px), push (px)
out vec4 finalColor;

float hash(vec2 p) {
    p = fract(mod(p, 512.0) * vec2(0.12334, 0.45621) * 7.0);
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}
float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x), mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);
}
float cloud(vec2 p) { return noise(p) * 0.55 + noise(p * 2.03 + 5.1) * 0.29 + noise(p * 4.11 + 9.7) * 0.16; }

void main() {
    vec2 suv = vec2(fragTexCoord.x, 1.0 - fragTexCoord.y);      // y down, like the world
    vec2 wp = view.xy + suv * view.zw;
    vec2 px = vec2(0.0);

    // Hot air: a small shimmer rising in patches, and over fire and lava.
    if (heat.x + heat.y > 0.004) {
        vec3 hot = texture(lightMap, fragTexCoord).rgb;
        float h = heat.x * smoothstep(0.50, 0.72, noise(wp / 420.0 + 2.0)) + heat.y * clamp((hot.r - hot.b * 1.3 - hot.g * 0.4) * 2.2, 0.0, 1.0);
        px += vec2(noise(vec2(wp.x / 34.0, wp.y / 20.0 + time * 2.6)) - 0.5, (noise(vec2(wp.x / 40.0 + 7.0, wp.y / 24.0 + time * 2.1)) - 0.5) * 0.7) * h * 6.5;
    }
    // Shockwaves push the picture outwards along their rim.
    for (int i = 0; i < 6; ++i) {
        if (rings[i].w < 0.05) continue;
        vec2 d = suv * screen - rings[i].xy;
        float r = max(length(d), 1.0);
        float rim = 1.0 - clamp(abs(r - rings[i].z) / 42.0, 0.0, 1.0);
        px -= d / r * rim * rim * rings[i].w;
    }
    vec2 uv = clamp(fragTexCoord + vec2(px.x, -px.y) / screen, 0.5 / screen, 1.0 - 0.5 / screen);
    vec3 col = texture(texture0, uv).rgb;

    // Light: the sky's plus every lamp, never more than a quarter brighter than the art.
    vec3 lamps = texture(lightMap, uv).rgb;
    lamps *= 1.0 - 0.60 * smoothstep(0.62, 0.95, min(col.r, min(col.g, col.b)));   // snow and sand need less to look lit
    lamps /= 1.0 + 0.55 * max(lamps.r, max(lamps.g, lamps.b));  // many lamps together never burn out
    vec3 sky = ambient;
    if (gains.z > 0.004) sky *= 1.0 - gains.z * smoothstep(0.50, 0.66, cloud(wp / 1150.0 + drift / 1600.0));
    col *= min(sky + lamps * gains.x, vec3(1.24));
    col += lamps * lamps * gains.x * 0.07;
    col = 1.0 - (1.0 - min(col, vec3(1.0))) * (1.0 - min(texture(bloomMap, uv).rgb * gains.y, vec3(1.0)));

    // Fog lies in slow banks and stays thin round the player.
    if (fog.a > 0.004) {
        vec2 off = (suv - focus) * vec2(screen.x / screen.y, 1.0);
        float away = smoothstep(0.10, 0.70, length(off));
        float bank = cloud(wp / 560.0 + drift / 560.0) * 0.6 + cloud(wp / 230.0 - drift / 700.0 + 3.7) * 0.4;
        float d = fog.a * (0.30 + 1.05 * smoothstep(0.34, 0.68, bank)) * mix(0.40, 1.0, away);
        col = mix(col, fog.rgb * (min(ambient, vec3(1.0)) * 0.92 + lamps * gains.x * 0.35), min(d, 0.62));
    }

    // Colour grading.
    col = mix(col, wash.rgb, wash.a);
    col = mix(vec3(dot(col, vec3(0.299, 0.587, 0.114))), col, grade.x);
    col *= mix(vec3(1.0), vec3(1.05, 1.0, 0.93), grade.y);
    col += (col * 0.55 + 0.05) * vec3(0.80, 0.88, 1.0) * grade.w;
    float corner = length((suv - 0.5) * vec2(1.25, 1.15));
    col *= 1.0 - grade.z * smoothstep(0.42, 0.92, corner);
    col += (hash(gl_FragCoord.xy) - 0.5) / 255.0;               // hides banding in the soft gradients
    finalColor = vec4(col, 1.0);
}
)";

RenderTexture2D MakeTarget(int w, int h) {
    RenderTexture2D t = LoadRenderTexture(std::max(1, w), std::max(1, h));
    SetTextureFilter(t.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(t.texture, TEXTURE_WRAP_CLAMP);
    return t;
}

void Free(RenderTexture2D& t) {
    if (t.id != 0) UnloadRenderTexture(t);
    t = RenderTexture2D{};
}

// Fills the current target with `src` under the current shader (render textures are upside down).
void Fill(const Texture2D& src, float w, float h) {
    DrawTexturePro(src, {0.0f, 0.0f, static_cast<float>(src.width), -static_cast<float>(src.height)}, {0.0f, 0.0f, w, h}, {0.0f, 0.0f}, 0.0f, WHITE);
}

void ReplaceBlend() {
    rlSetBlendFactors(RL_ONE, RL_ZERO, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM);
}

}  // namespace

WorldPost::~WorldPost() { Unload(); }

void WorldPost::Init(const EnvironmentConfig& config) {
    Unload();
    config_ = config;
    composite_ = LoadShaderFromMemory(nullptr, kCompositeFs);
    bright_ = LoadShaderFromMemory(nullptr, kBrightFs);
    blur_ = LoadShaderFromMemory(nullptr, kBlurFs);
    const unsigned int fallback = rlGetShaderIdDefault();
    for (const Shader* s : {&composite_, &bright_, &blur_}) {
        if (!IsShaderValid(*s) || s->id == fallback) {
            TraceLog(LOG_WARNING, "RENDER: a lighting shader failed to compile, dynamic lighting and post-processing disabled");
            Unload();
            return;
        }
    }
    auto at = [&](const char* name) { return GetShaderLocation(composite_, name); };
    loc_ = {at("lightMap"), at("bloomMap"), at("screen"), at("view"), at("time"), at("ambient"), at("gains"),
            at("fog"), at("drift"), at("focus"), at("grade"), at("wash"), at("heat"), at("rings")};
    brightLight_ = GetShaderLocation(bright_, "lightMap");
    brightTexel_ = GetShaderLocation(bright_, "texel");
    brightCut_ = GetShaderLocation(bright_, "cut");
    brightAmbient_ = GetShaderLocation(bright_, "ambient");
    blurStep_ = GetShaderLocation(blur_, "stepUv");

    Image img = GenImageColor(128, 128, BLANK);
    auto* px = static_cast<Color*>(img.data);
    for (int y = 0; y < 128; ++y) {
        for (int x = 0; x < 128; ++x) {
            const float d = std::hypot((x - 63.5f) / 63.5f, (y - 63.5f) / 63.5f);
            const float a = std::max(0.0f, 1.0f - d * d);  // bright heart, long soft skirt, exactly zero at the rim
            px[y * 128 + x] = Color{255, 255, 255, static_cast<unsigned char>(a * a * 255.0f + 0.5f)};
        }
    }
    glow_ = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(glow_, TEXTURE_FILTER_BILINEAR);
    ready_ = rlGetProcAddress("glCopyTexSubImage2D") != nullptr && glow_.id != 0;
    TraceLog(LOG_INFO, "RENDER: dynamic lighting and post-processing %s", ready_ ? "ready" : "unavailable");
}

void WorldPost::Unload() {
    ready_ = false;
    quality_ = -1;
    if (!IsWindowReady()) return;
    for (Shader* s : {&composite_, &bright_, &blur_}) {
        if (s->id != 0 && s->id != rlGetShaderIdDefault()) UnloadShader(*s);
        *s = Shader{};
    }
    if (glow_.id != 0) UnloadTexture(glow_);
    glow_ = Texture2D{};
    for (RenderTexture2D* t : {&scene_, &light_, &bloomA_, &bloomB_}) Free(*t);
}

bool WorldPost::Resize(int quality) {
    const int w = GetScreenWidth(), h = GetScreenHeight();
    if (scene_.id != 0 && quality == quality_ && scene_.texture.width == w && scene_.texture.height == h) return true;
    for (RenderTexture2D* t : {&scene_, &light_, &bloomA_, &bloomB_}) Free(*t);
    static constexpr int kLightDiv[4] = {8, 6, 4, 2};
    static constexpr int kBloomDiv[4] = {8, 6, 4, 4};
    scene_ = MakeTarget(w, h);
    light_ = MakeTarget(w / kLightDiv[quality], h / kLightDiv[quality]);
    bloomA_ = MakeTarget(w / kBloomDiv[quality], h / kBloomDiv[quality]);
    bloomB_ = MakeTarget(w / kBloomDiv[quality], h / kBloomDiv[quality]);
    quality_ = quality;
    if (scene_.id == 0 || light_.id == 0 || bloomA_.id == 0 || bloomB_.id == 0) {
        TraceLog(LOG_WARNING, "RENDER: could not make the lighting render textures, dynamic lighting disabled");
        Unload();
        return false;
    }
    return true;
}

void WorldPost::DrawLights(const PostFrame& f) {
    BeginTextureMode(light_);
    ClearBackground(BLACK);
    if (f.options.lighting && f.lights != nullptr) {
        const float k = static_cast<float>(light_.texture.width) / static_cast<float>(GetScreenWidth());
        Camera2D cam = f.camera;
        cam.offset = {cam.offset.x * k, cam.offset.y * k};
        cam.zoom *= k;
        BeginMode2D(cam);
        BeginBlendMode(BLEND_ADDITIVE);
        for (const WorldLight& l : *f.lights) {
            DrawTexturePro(glow_, {0.0f, 0.0f, 128.0f, 128.0f}, {l.position.x, l.position.y, l.radius * 2.0f, l.radius * 2.0f},
                           {l.radius, l.radius}, 0.0f, l.color);
        }
        EndBlendMode();
        EndMode2D();
    }
    EndTextureMode();
}

void WorldPost::DrawBloom(const EnvironmentState& env) {
    const float w = static_cast<float>(bloomA_.texture.width), h = static_cast<float>(bloomA_.texture.height);
    const Vector2 texel{1.0f / static_cast<float>(scene_.texture.width) * 2.0f, 1.0f / static_cast<float>(scene_.texture.height) * 2.0f};
    BeginTextureMode(bloomA_);
    BeginShaderMode(bright_);
    ReplaceBlend();  // before the texture uniforms: a blend change flushes the batch and forgets them
    SetShaderValue(bright_, brightTexel_, &texel, SHADER_UNIFORM_VEC2);
    SetShaderValue(bright_, brightCut_, &config_.bloomThreshold, SHADER_UNIFORM_FLOAT);
    SetShaderValue(bright_, brightAmbient_, &env.ambient, SHADER_UNIFORM_VEC3);
    SetShaderValueTexture(bright_, brightLight_, light_.texture);
    Fill(scene_.texture, w, h);
    EndBlendMode();
    EndShaderMode();
    EndTextureMode();
    static constexpr int kPasses[4] = {1, 1, 2, 3};
    for (int i = 0; i < kPasses[quality_]; ++i) {
        const float spread = config_.bloomRadius * (1.0f + 1.1f * static_cast<float>(i));
        for (int axis = 0; axis < 2; ++axis) {
            const Vector2 step = axis == 0 ? Vector2{spread / w, 0.0f} : Vector2{0.0f, spread / h};
            BeginTextureMode(axis == 0 ? bloomB_ : bloomA_);
            BeginShaderMode(blur_);
            SetShaderValue(blur_, blurStep_, &step, SHADER_UNIFORM_VEC2);
            ReplaceBlend();
            Fill(axis == 0 ? bloomA_.texture : bloomB_.texture, w, h);
            EndBlendMode();
            EndShaderMode();
            EndTextureMode();
        }
    }
}

void WorldPost::Apply(const PostFrame& f) {
    if (!ready_ || f.env == nullptr || !Resize(static_cast<int>(f.options.quality))) return;
    static const auto copy = reinterpret_cast<GlCopyTexSubImage2D>(rlGetProcAddress("glCopyTexSubImage2D"));
    const GraphicsOptions& o = f.options;
    const EnvironmentState& env = *f.env;
    const int w = scene_.texture.width, h = scene_.texture.height;

    ELYMON_PROF_DRAW(Resolve);
    // The finished world, straight off the frame buffer (this also resolves MSAA).
    rlDrawRenderBatchActive();
    rlActiveTextureSlot(0);
    rlEnableTexture(scene_.texture.id);
    copy(kGlTexture2D, 0, 0, 0, 0, 0, w, h);
    rlDisableTexture();

    const bool low = o.quality == VfxQuality::Low;
    const bool bloom = o.bloom && o.lighting;
    ELYMON_PROF_DRAW(Light);
    DrawLights(f);
    ELYMON_PROF_DRAW(Bloom);
    if (bloom) DrawBloom(env);
    ELYMON_PROF_DRAW(Composite);

    // Lamps matter in the dark; by day they only tint what they touch.
    const float dark = Clamp((1.0f - (env.ambient.x + env.ambient.y + env.ambient.z) / 3.0f) / 0.42f, 0.0f, 1.0f);
    const Vector3 gains{o.lighting ? Lerp(0.26f, 1.05f, dark) : 0.0f,
                        bloom ? config_.bloomIntensity * (low ? 0.6f : 1.0f) * Lerp(0.62f, 1.0f, dark) : 0.0f,
                        o.post && !low ? 0.13f * (1.0f - env.night) * (1.0f - env.weather.gloom) * env.weather.dust : 0.0f};
    Vector4 fog = env.fog;
    fog.w = o.fog ? fog.w * (low ? 0.7f : 1.0f) : 0.0f;
    const Vector4 grade{o.post ? 1.04f - 0.12f * env.night - 0.14f * env.weather.gloom : 1.0f, o.post ? env.golden : 0.0f,
                        o.post ? config_.vignette * (1.0f + 0.35f * env.night) : 0.0f, o.weather ? env.flash * 0.42f : 0.0f};
    const Vector4 wash = o.post ? f.wash : Vector4{0.0f, 0.0f, 0.0f, 0.0f};
    const Vector2 heat = o.post && !low ? Vector2{f.heat, f.hotLights} : Vector2{0.0f, 0.0f};
    const Vector2 screen{static_cast<float>(w), static_cast<float>(h)};
    const Vector2 corner = GetScreenToWorld2D({0.0f, 0.0f}, f.camera);
    const Vector4 view{corner.x, corner.y, screen.x / f.camera.zoom, screen.y / f.camera.zoom};
    const float t = std::fmod(f.time, 600.0f);
    std::array<Vector4, 6> rings{};
    if (o.post && o.quality >= VfxQuality::High) {
        for (std::size_t i = 0; i < rings.size(); ++i) {
            const Vector2 at = GetWorldToScreen2D({f.rings[i].x, f.rings[i].y}, f.camera);
            rings[i] = {at.x, at.y, f.rings[i].z * f.camera.zoom, f.rings[i].w};
        }
    }

    BeginShaderMode(composite_);
    ReplaceBlend();
    SetShaderValueTexture(composite_, loc_.light, light_.texture);
    SetShaderValueTexture(composite_, loc_.bloom, bloomA_.texture);
    SetShaderValue(composite_, loc_.screen, &screen, SHADER_UNIFORM_VEC2);
    SetShaderValue(composite_, loc_.view, &view, SHADER_UNIFORM_VEC4);
    SetShaderValue(composite_, loc_.time, &t, SHADER_UNIFORM_FLOAT);
    SetShaderValue(composite_, loc_.ambient, &env.ambient, SHADER_UNIFORM_VEC3);
    SetShaderValue(composite_, loc_.gains, &gains, SHADER_UNIFORM_VEC3);
    SetShaderValue(composite_, loc_.fog, &fog, SHADER_UNIFORM_VEC4);
    SetShaderValue(composite_, loc_.drift, &f.drift, SHADER_UNIFORM_VEC2);
    SetShaderValue(composite_, loc_.focus, &f.focus, SHADER_UNIFORM_VEC2);
    SetShaderValue(composite_, loc_.grade, &grade, SHADER_UNIFORM_VEC4);
    SetShaderValue(composite_, loc_.wash, &wash, SHADER_UNIFORM_VEC4);
    SetShaderValue(composite_, loc_.heat, &heat, SHADER_UNIFORM_VEC2);
    SetShaderValueV(composite_, loc_.rings, rings.data(), SHADER_UNIFORM_VEC4, 6);
    Fill(scene_.texture, screen.x, screen.y);
    EndBlendMode();
    EndShaderMode();
}

}  // namespace elymon

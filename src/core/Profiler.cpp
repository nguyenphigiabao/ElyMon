#include "core/Profiler.h"

#if defined(ELYMON_PROFILER)

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <type_traits>
#include <unordered_map>
#include <vector>

#include "raylib.h"
#include "rlgl.h"

#if defined(_WIN32)
#define ELYMON_GLAPI __stdcall
#else
#define ELYMON_GLAPI
#endif

// Every C++ allocation of the profiled build goes through these (raylib's own malloc calls are not seen).
namespace {
std::atomic<long long> g_news{0}, g_bytes{0};
}  // namespace

void* operator new(std::size_t size) {
    g_news.fetch_add(1, std::memory_order_relaxed);
    g_bytes.fetch_add(static_cast<long long>(size), std::memory_order_relaxed);
    if (void* p = std::malloc(size == 0 ? 1 : size)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

namespace elymon::prof {
namespace {

constexpr int kCpu = static_cast<int>(Cpu::Count);
constexpr int kDraw = static_cast<int>(Draw::Count);
constexpr const char* kCpuNames[kCpu] = {"update", "gameplay", "pet_ai", "wild_ai", "bosses", "units", "combat", "collision", "particles",
                                         "resources", "audio", "environment", "render", "light_list", "hud", "minimap", "quest_tracker", "present"};
constexpr const char* kDrawNames[kDraw] = {"ground", "props", "weather", "bodies", "vfx", "resolve", "light", "bloom", "composite", "overlays", "ui"};
enum Extra { kFrame, kNews, kNewBytes, kDraws, kElements, kPrograms, kBinds, kTargets, kGpuTotal, kFragments, kExtra };
constexpr const char* kExtraNames[kExtra] = {"frame_ms", "allocations", "alloc_bytes", "draw_calls", "indices", "program_switches", "texture_binds",
                                             "target_binds", "gpu_total_ms", "fragments_per_pixel"};

// One recorded frame. The rows are reserved up front, so recording never allocates.
struct Row {
    std::array<float, kCpu> cpu{};
    std::array<float, kDraw> submit{};
    std::array<float, kDraw> gpu{};
    std::array<float, kDraw> draws{};
    std::array<float, kExtra> extra{};
};
constexpr std::size_t kMaxRows = 60000;  // shortcut: later frames are not recorded; raise it for runs longer than ~2 minutes uncapped

bool g_on = false;
std::vector<Row> g_rows;
Row g_now;
double g_frameStart = 0.0;
long long g_lastNews = 0, g_lastBytes = 0;
int g_section = 0;
double g_sectionStart = -1.0;

// --- GL calls: raylib loads its function table through a loader; ours hands out counting wrappers. ---
struct Calls {
    int draws = 0, programs = 0, binds = 0, targets = 0;
    long long elements = 0;
    std::array<int, kDraw> sectionDraws{};
};
Calls g_calls;

using DrawElementsFn = void(ELYMON_GLAPI*)(unsigned int, int, unsigned int, const void*);
using DrawArraysFn = void(ELYMON_GLAPI*)(unsigned int, int, int);
using UseProgramFn = void(ELYMON_GLAPI*)(unsigned int);
using BindFn = void(ELYMON_GLAPI*)(unsigned int, unsigned int);
DrawElementsFn g_drawElements = nullptr;
DrawArraysFn g_drawArrays = nullptr;
UseProgramFn g_useProgram = nullptr;
BindFn g_bindTexture = nullptr, g_bindFramebuffer = nullptr;

void CountDraw(int count) {
    ++g_calls.draws;
    ++g_calls.sectionDraws[static_cast<std::size_t>(g_section)];
    g_calls.elements += count;
}
void ELYMON_GLAPI DrawElementsHook(unsigned int mode, int count, unsigned int type, const void* at) { CountDraw(count); g_drawElements(mode, count, type, at); }
void ELYMON_GLAPI DrawArraysHook(unsigned int mode, int first, int count) { CountDraw(count); g_drawArrays(mode, first, count); }
void ELYMON_GLAPI UseProgramHook(unsigned int id) { g_calls.programs += id != 0 ? 1 : 0; g_useProgram(id); }
void ELYMON_GLAPI BindTextureHook(unsigned int target, unsigned int id) { g_calls.binds += id != 0 ? 1 : 0; g_bindTexture(target, id); }
void ELYMON_GLAPI BindFramebufferHook(unsigned int target, unsigned int id) { ++g_calls.targets; g_bindFramebuffer(target, id); }

// raylib keeps the loader it was given, so rlGetProcAddress() itself comes back here once the table is loaded:
// the real addresses are remembered while loading and answered from this list afterwards.
std::unordered_map<std::string, void*> g_real;
bool g_loading = false;

void* CountingLoader(const char* name) {
    if (!g_loading) {
        const auto it = g_real.find(name);
        return it != g_real.end() ? it->second : nullptr;
    }
    void* real = rlGetProcAddress(name);
    g_real[name] = real;
    auto hook = [&](const char* wanted, auto& slot, auto* wrapper) -> void* {
        if (real == nullptr || std::strcmp(name, wanted) != 0) return nullptr;
        slot = reinterpret_cast<std::remove_reference_t<decltype(slot)>>(real);
        return reinterpret_cast<void*>(wrapper);
    };
    if (void* f = hook("glDrawElements", g_drawElements, &DrawElementsHook)) return f;
    if (void* f = hook("glDrawArrays", g_drawArrays, &DrawArraysHook)) return f;
    if (void* f = hook("glUseProgram", g_useProgram, &UseProgramHook)) return f;
    if (void* f = hook("glBindTexture", g_bindTexture, &BindTextureHook)) return f;
    if (void* f = hook("glBindFramebuffer", g_bindFramebuffer, &BindFramebufferHook)) return f;
    return real;
}

// --- GPU time: one timestamp at every section change, read four frames later so the CPU never waits for the GPU. ---
constexpr unsigned int kTimestamp = 0x8E28, kResult = 0x8866, kFragmentInvocations = 0x82F4;
constexpr int kLag = 4, kMaxMarks = 96;
using GenQueriesFn = void(ELYMON_GLAPI*)(int, unsigned int*);
using QueryCounterFn = void(ELYMON_GLAPI*)(unsigned int, unsigned int);
using GetResultFn = void(ELYMON_GLAPI*)(unsigned int, unsigned int, std::uint64_t*);
using BeginQueryFn = void(ELYMON_GLAPI*)(unsigned int, unsigned int);
using EndQueryFn = void(ELYMON_GLAPI*)(unsigned int);
using GetErrorFn = unsigned int(ELYMON_GLAPI*)();
GenQueriesFn g_genQueries = nullptr;
QueryCounterFn g_queryCounter = nullptr;
GetResultFn g_getResult = nullptr;
BeginQueryFn g_beginQuery = nullptr;
EndQueryFn g_endQuery = nullptr;
bool g_timers = false, g_fragments = false;

struct GpuFrame {
    std::array<unsigned int, kMaxMarks> queries{};
    std::array<int, kMaxMarks> sections{};
    unsigned int fragments = 0;
    int used = 0;
    std::size_t row = kMaxRows;
};
std::array<GpuFrame, kLag> g_gpu;
int g_gpuFrame = 0;

void Stamp(int section) {
    GpuFrame& f = g_gpu[static_cast<std::size_t>(g_gpuFrame)];
    if (!g_timers || f.used >= kMaxMarks) return;
    f.sections[static_cast<std::size_t>(f.used)] = section;
    g_queryCounter(f.queries[static_cast<std::size_t>(f.used)], kTimestamp);
    ++f.used;
}

void Collect(GpuFrame& f) {
    if (f.used > 1 && f.row < g_rows.size()) {
        Row& row = g_rows[f.row];
        std::uint64_t last = 0, first = 0;
        for (int i = 0; i < f.used; ++i) {
            std::uint64_t t = 0;
            g_getResult(f.queries[static_cast<std::size_t>(i)], kResult, &t);
            if (i == 0) first = t;
            else row.gpu[static_cast<std::size_t>(f.sections[static_cast<std::size_t>(i - 1)])] += static_cast<float>(static_cast<double>(t - last) / 1.0e6);
            last = t;
        }
        row.extra[kGpuTotal] = static_cast<float>(static_cast<double>(last - first) / 1.0e6);
        if (g_fragments) {
            std::uint64_t n = 0;
            g_getResult(f.fragments, kResult, &n);
            row.extra[kFragments] = static_cast<float>(static_cast<double>(n) / std::max(1.0, static_cast<double>(GetRenderWidth()) * GetRenderHeight()));
        }
    }
    f.used = 0;
    f.row = kMaxRows;
}

}  // namespace

double NowMs() {
    if (!g_on) return 0.0;
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

void Add(Cpu section, double ms) {
    if (g_on) g_now.cpu[static_cast<std::size_t>(section)] += static_cast<float>(ms);
}

namespace {
void CloseSection() {
    rlDrawRenderBatchActive();  // what is queued belongs to the section that ends here
    const double now = NowMs();
    if (g_sectionStart >= 0.0) g_now.submit[static_cast<std::size_t>(g_section)] += static_cast<float>(now - g_sectionStart);
    g_sectionStart = now;
}
}  // namespace

void Mark(Draw section) {
    if (!g_on || (static_cast<int>(section) == g_section && g_sectionStart >= 0.0)) return;
    CloseSection();
    g_section = static_cast<int>(section);
    Stamp(g_section);
}

void FrameDrawn() {
    if (!g_on) return;
    CloseSection();
    g_sectionStart = -1.0;
    Stamp(g_section);
}

void Enable() {
    if (g_on) return;
    g_rows.reserve(kMaxRows);
    g_genQueries = reinterpret_cast<GenQueriesFn>(rlGetProcAddress("glGenQueries"));
    g_queryCounter = reinterpret_cast<QueryCounterFn>(rlGetProcAddress("glQueryCounter"));
    g_getResult = reinterpret_cast<GetResultFn>(rlGetProcAddress("glGetQueryObjectui64v"));
    g_beginQuery = reinterpret_cast<BeginQueryFn>(rlGetProcAddress("glBeginQuery"));
    g_endQuery = reinterpret_cast<EndQueryFn>(rlGetProcAddress("glEndQuery"));
    const auto getError = reinterpret_cast<GetErrorFn>(rlGetProcAddress("glGetError"));
    g_timers = g_genQueries != nullptr && g_queryCounter != nullptr && g_getResult != nullptr;
    if (g_timers) {
        for (GpuFrame& f : g_gpu) {
            g_genQueries(kMaxMarks, f.queries.data());
            g_genQueries(1, &f.fragments);
        }
    }
    // The fragment counter (ARB_pipeline_statistics_query) is optional: a driver without it answers GL_INVALID_ENUM.
    if (g_timers && g_beginQuery != nullptr && g_endQuery != nullptr && getError != nullptr) {
        while (getError() != 0) {}
        g_beginQuery(kFragmentInvocations, g_gpu[0].fragments);
        g_fragments = getError() == 0;
    }
    g_loading = true;
    rlLoadExtensions(reinterpret_cast<void*>(&CountingLoader));
    g_loading = false;
    TraceLog(LOG_INFO, "PROFILER: on (GPU timers %s, fragment counter %s, draw counter %s)", g_timers ? "yes" : "no", g_fragments ? "yes" : "no",
             g_drawElements != nullptr ? "yes" : "no");
    g_on = true;
    g_frameStart = NowMs();
    g_lastNews = g_news.load(std::memory_order_relaxed);
    g_lastBytes = g_bytes.load(std::memory_order_relaxed);
}

void EndFrame() {
    if (!g_on) return;
    const double now = NowMs();
    const long long news = g_news.load(std::memory_order_relaxed), bytes = g_bytes.load(std::memory_order_relaxed);
    g_now.extra[kFrame] = static_cast<float>(now - g_frameStart);
    g_now.extra[kNews] = static_cast<float>(news - g_lastNews);
    g_now.extra[kNewBytes] = static_cast<float>(bytes - g_lastBytes);
    g_now.extra[kDraws] = static_cast<float>(g_calls.draws);
    g_now.extra[kElements] = static_cast<float>(g_calls.elements);
    g_now.extra[kPrograms] = static_cast<float>(g_calls.programs);
    g_now.extra[kBinds] = static_cast<float>(g_calls.binds);
    g_now.extra[kTargets] = static_cast<float>(g_calls.targets);
    for (std::size_t i = 0; i < kDraw; ++i) g_now.draws[i] = static_cast<float>(g_calls.sectionDraws[i]);

    if (g_fragments) g_endQuery(kFragmentInvocations);
    if (g_rows.size() < kMaxRows) {
        g_gpu[static_cast<std::size_t>(g_gpuFrame)].row = g_rows.size();
        g_rows.push_back(g_now);
    }
    g_gpuFrame = (g_gpuFrame + 1) % kLag;
    Collect(g_gpu[static_cast<std::size_t>(g_gpuFrame)]);

    g_now = {};
    g_calls = {};
    g_frameStart = now;
    g_lastNews = news;
    g_lastBytes = bytes;
    if (g_fragments) g_beginQuery(kFragmentInvocations, g_gpu[static_cast<std::size_t>(g_gpuFrame)].fragments);
}

void Report(const std::string& path, const std::string& label) {
    if (!g_on) return;
    g_on = false;
    constexpr std::size_t kWarmUp = 120;
    if (g_rows.size() <= kWarmUp + kLag) return;
    g_rows.resize(g_rows.size() - kLag);  // the last frames never got their GPU results back
    FILE* f = std::fopen(path.c_str(), "a");
    if (f == nullptr) return;
    std::vector<float> v;
    auto put = [&](const char* kind, const char* name, auto&& read) {
        v.clear();
        double sum = 0.0;
        for (std::size_t i = kWarmUp; i < g_rows.size(); ++i) {
            v.push_back(read(g_rows[i]));
            sum += v.back();
        }
        std::sort(v.begin(), v.end());
        auto at = [&](double q) { return v[static_cast<std::size_t>(static_cast<double>(v.size() - 1) * q)]; };
        std::fprintf(f, "%s,%s,%s,%.4f,%.4f,%.4f,%.4f\n", label.c_str(), kind, name, sum / static_cast<double>(v.size()), at(0.5), at(0.99), v.back());
    };
    for (std::size_t i = 0; i < kExtra; ++i) put("total", kExtraNames[i], [i](const Row& r) { return r.extra[i]; });
    for (std::size_t i = 0; i < kCpu; ++i) put("cpu_ms", kCpuNames[i], [i](const Row& r) { return r.cpu[i]; });
    for (std::size_t i = 0; i < kDraw; ++i) put("submit_ms", kDrawNames[i], [i](const Row& r) { return r.submit[i]; });
    for (std::size_t i = 0; i < kDraw; ++i) put("gpu_ms", kDrawNames[i], [i](const Row& r) { return r.gpu[i]; });
    for (std::size_t i = 0; i < kDraw; ++i) put("draws", kDrawNames[i], [i](const Row& r) { return r.draws[i]; });
    // The five slowest frames, section by section: where a spike comes from.
    std::vector<std::size_t> order;
    for (std::size_t i = kWarmUp; i < g_rows.size(); ++i) order.push_back(i);
    const std::size_t slow = std::min<std::size_t>(5, order.size());
    std::partial_sort(order.begin(), order.begin() + static_cast<std::ptrdiff_t>(slow), order.end(),
                      [](std::size_t a, std::size_t b) { return g_rows[a].extra[kFrame] > g_rows[b].extra[kFrame]; });
    for (std::size_t k = 0; k < slow; ++k) {
        const Row& r = g_rows[order[k]];
        std::fprintf(f, "%s,slow,#%d,%.2f", label.c_str(), static_cast<int>(order[k]), r.extra[kFrame]);
        for (std::size_t i = 0; i < kCpu; ++i) {
            if (r.cpu[i] >= 0.3f) std::fprintf(f, " %s=%.2f", kCpuNames[i], r.cpu[i]);
        }
        for (std::size_t i = 0; i < kDraw; ++i) {
            if (r.submit[i] >= 0.3f) std::fprintf(f, " draw.%s=%.2f", kDrawNames[i], r.submit[i]);
        }
        std::fprintf(f, " gpu=%.2f news=%.0f draws=%.0f\n", r.extra[kGpuTotal], r.extra[kNews], r.extra[kDraws]);
    }
    std::fclose(f);
}

}  // namespace elymon::prof

#endif

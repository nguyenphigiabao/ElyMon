#pragma once

// Frame profiler (docs/PERFORMANCE_BENCHMARK.md). Compiled in only with -DELYMON_PROFILER=ON and idle until a
// --bench-* run turns it on; in every other build the macros are empty, so the shipped game pays nothing.
//
//   ELYMON_PROF_CPU(WildAi);   time from here to the end of the scope (sections may nest: each one is inclusive)
//   ELYMON_PROF_DRAW(Vfx);     from here on, submission time, GPU time and draw calls belong to this section
//   ELYMON_PROF_DRAWN();       everything of this frame has been submitted (just before the buffer swap)

#if defined(ELYMON_PROFILER)

#include <string>

namespace elymon::prof {

enum class Cpu {
    Update, Gameplay, PetAi, WildAi, Bosses, Units, Combat, Collision, Particles, Resources, Audio, Environment, Render, LightList, Hud, Minimap, QuestTracker, Present, Count
};
enum class Draw { Ground, Props, Weather, Bodies, Vfx, Resolve, Light, Bloom, Composite, Overlays, Ui, Count };

void Enable();  // the window must be open: hooks the GL call counters and creates the GPU timers
void EndFrame();
void Report(const std::string& path, const std::string& label);  // appends CSV rows: label,kind,section,mean,p50,p99,max

void Add(Cpu section, double ms);
double NowMs();
void Mark(Draw section);
void FrameDrawn();

struct Scope {
    explicit Scope(Cpu section) : section_(section), start_(NowMs()) {}
    ~Scope() { Add(section_, NowMs() - start_); }
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;

private:
    Cpu section_;
    double start_;
};

}  // namespace elymon::prof

#define ELYMON_PROF_JOIN2(a, b) a##b
#define ELYMON_PROF_JOIN(a, b) ELYMON_PROF_JOIN2(a, b)
#define ELYMON_PROF_CPU(section) const ::elymon::prof::Scope ELYMON_PROF_JOIN(prof_, __LINE__)(::elymon::prof::Cpu::section)
#define ELYMON_PROF_DRAW(section) ::elymon::prof::Mark(::elymon::prof::Draw::section)
#define ELYMON_PROF_DRAWN() ::elymon::prof::FrameDrawn()

#else

#define ELYMON_PROF_CPU(section) static_cast<void>(0)
#define ELYMON_PROF_DRAW(section) static_cast<void>(0)
#define ELYMON_PROF_DRAWN() static_cast<void>(0)

#endif

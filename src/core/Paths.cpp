#include "core/Paths.h"

#include <filesystem>
#include <system_error>

#include "core/ProcessStats.h"
#include "raylib.h"

namespace elymon::Paths {
namespace {

namespace fs = std::filesystem;

#if defined(ELYMON_SINGLE_EXE)
std::string g_root;
#else
std::string g_root = "./";
#endif
std::string g_home = "./";  // where saves/ is

std::string WithSlash(std::string path) {
    if (path.empty()) return "./";
    if (path.back() != '/' && path.back() != '\\') path += '/';
    return path;
}

}  // namespace

void Init() {
    const fs::path exe = proc::ExeFolder();
#if defined(ELYMON_SINGLE_EXE)
    g_home = WithSlash(exe.generic_string());
#else
    std::error_code ec;
    for (const fs::path& start : {exe, fs::current_path(ec)}) {
        fs::path candidate = start;
        for (int depth = 0; depth < 5 && !candidate.empty(); ++depth) {
            if (fs::exists(candidate / "data" / "balance.json", ec)) {
                g_root = g_home = WithSlash(candidate.lexically_normal().generic_string());
                TraceLog(LOG_INFO, "PATHS: Project root found at '%s'", g_root.c_str());
                return;
            }
            const fs::path parent = candidate.parent_path();
            if (parent == candidate) break;
            candidate = parent;
        }
    }
    TraceLog(LOG_WARNING, "PATHS: data/balance.json not found, falling back to the working directory");
#endif
}

std::string Data(const std::string& relative) { return g_root + "data/" + relative; }

std::string Assets(const std::string& relative) { return g_root + "assets/" + relative; }

std::string Saves(const std::string& relative) { return g_home + "saves/" + relative; }

}  // namespace elymon::Paths

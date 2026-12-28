#include "core/ProcessStats.h"

#include <system_error>
#include <vector>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#endif

namespace elymon::proc {

Sample Read() {
    Sample s;
#if defined(_WIN32)
    PROCESS_MEMORY_COUNTERS_EX mem{};
    mem.cb = sizeof(mem);
    HANDLE self = GetCurrentProcess();
    if (K32GetProcessMemoryInfo(self, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&mem), sizeof(mem))) {
        constexpr double kMB = 1024.0 * 1024.0;
        s.workingSetMB = static_cast<double>(mem.WorkingSetSize) / kMB;
        s.peakWorkingSetMB = static_cast<double>(mem.PeakWorkingSetSize) / kMB;
        s.privateMB = static_cast<double>(mem.PrivateUsage) / kMB;
        s.ok = true;
    }
    FILETIME created, exited, kernel, user;
    if (GetProcessTimes(self, &created, &exited, &kernel, &user)) {
        auto seconds = [](const FILETIME& t) {
            const unsigned long long v = (static_cast<unsigned long long>(t.dwHighDateTime) << 32) | t.dwLowDateTime;
            return static_cast<double>(v) * 1e-7;  // 100 ns units
        };
        s.cpuSeconds = seconds(kernel) + seconds(user);
    }
#endif
    return s;
}

int LogicalCores() {
#if defined(_WIN32)
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    return static_cast<int>(info.dwNumberOfProcessors);
#else
    return 1;
#endif
}

bool ShowWindowQuietly(void* window) {
#if defined(_WIN32)
    if (window == nullptr) return false;
    ShowWindow(static_cast<HWND>(window), SW_SHOWNA);
    return true;
#else
    (void)window;
    return false;
#endif
}

std::filesystem::path ExeFolder() {
#if defined(_WIN32)
    std::vector<wchar_t> name(32768);  // the longest path Windows knows
    const DWORD length = GetModuleFileNameW(nullptr, name.data(), static_cast<DWORD>(name.size()));
    if (length > 0 && length < name.size()) return std::filesystem::path(name.data()).parent_path();
#endif
    std::error_code ec;
    return std::filesystem::current_path(ec);
}

const unsigned char* EmbeddedResource(const char* name, std::size_t* size) {
#if defined(_WIN32)
    const HRSRC found = FindResourceA(nullptr, name, MAKEINTRESOURCEA(10));  // 10 = RT_RCDATA
    if (found == nullptr) return nullptr;
    const HGLOBAL loaded = LoadResource(nullptr, found);
    if (loaded == nullptr) return nullptr;
    *size = SizeofResource(nullptr, found);
    return static_cast<const unsigned char*>(LockResource(loaded));
#else
    (void)name;
    (void)size;
    return nullptr;
#endif
}

void ShowError(const std::string& text) {
#if defined(_WIN32)
    MessageBoxA(nullptr, text.c_str(), "ELYMON", MB_OK | MB_ICONERROR);
#else
    (void)text;
#endif
}

}  // namespace elymon::proc

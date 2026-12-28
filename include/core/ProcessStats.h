#pragma once

#include <cstddef>
#include <filesystem>
#include <string>

// Everything that needs windows.h, kept apart from raylib (the two clash).
namespace elymon::proc {

// Process-level measurements for the development benchmark (--bench-*). Windows only; on other
// platforms every value stays 0 and `ok` is false.
struct Sample {
    bool ok = false;
    double workingSetMB = 0.0;      // physical RAM in use now
    double peakWorkingSetMB = 0.0;  // highest working set since start
    double privateMB = 0.0;         // committed private memory (heap, driver buffers)
    double cpuSeconds = 0.0;        // user + kernel time of the whole process
};

Sample Read();
int LogicalCores();
// Shows a hidden window without activating it (raylib / GLFW always activate). False: not done, show it the usual way.
bool ShowWindowQuietly(void* window);
// Folder of the running exe, whatever letters its name has (raylib's GetApplicationDirectory loses accents).
std::filesystem::path ExeFolder();
// An RCDATA resource of this exe, mapped for as long as the program runs. nullptr: not there.
const unsigned char* EmbeddedResource(const char* name, std::size_t* size);
// The release has no console: what stops the game from starting is shown in a message box.
void ShowError(const std::string& text);

}  // namespace elymon::proc

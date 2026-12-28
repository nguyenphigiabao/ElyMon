#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <vector>

// Every file the game ships with (data/*.json, assets/**) is read here. Two builds, the same calls:
//   normal build            the files in the project folder, so an edit needs no rebuild
//   ELYMON_SINGLE_EXE build the bundle inside the exe (tools/pack_assets.cpp), never the disk
// Saves and settings are the player's own files and do not come through here.
namespace elymon::files {

struct Bytes {
    const unsigned char* data = nullptr;
    std::size_t size = 0;
    explicit operator bool() const { return data != nullptr; }
};

// Call once, before anything is read. False: the bundle is missing or damaged, the game must not start.
// Afterwards every call below may come from any thread.
bool Open(std::string* error);
bool Exists(const std::string& path);
bool ReadText(const std::string& path, std::string& out);
Bytes View(const std::string& path);  // valid until the program ends: music streams from it
std::vector<std::string> List(const std::string& folder);  // every file below it, sorted

// --- The bundle: a header, one DEFLATE block (index + json, svg, txt), then the music as it is. ---
struct PackedFile {
    std::string path;  // "assets/svg/..."
    std::string bytes;
};
std::string Pack(const std::vector<PackedFile>& files);

class Bundle {
public:
    Bundle() = default;
    ~Bundle();
    Bundle(const Bundle&) = delete;
    Bundle& operator=(const Bundle&) = delete;

    // `blob` must outlive the bundle: music is not copied.
    bool Open(Bytes blob, std::string* error);
    Bytes Find(const std::string& path) const;
    const std::map<std::string, Bytes>& Files() const { return files_; }

private:
    std::map<std::string, Bytes> files_;
    unsigned char* text_ = nullptr;  // the unpacked block, from raylib
};

}  // namespace elymon::files

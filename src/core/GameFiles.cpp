#include "core/GameFiles.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <mutex>

#include "core/ProcessStats.h"
#include "raylib.h"

namespace elymon::files {
namespace {

struct Header {
    char magic[4];
    std::uint32_t version;
    std::uint32_t crc;       // of everything after the header
    std::uint32_t packed;    // size of the DEFLATE block
    std::uint32_t unpacked;
    std::uint32_t count;     // files
};
constexpr char kMagic[4] = {'E', 'L', 'Y', 'M'};
constexpr std::uint32_t kVersion = 1;

// One file: Entry, then its path, both in the unpacked block. `offset` counts from the start of the file contents
// in that block, or from the end of the DEFLATE block when `raw`.
struct Entry {
    std::uint32_t pathSize;
    std::uint32_t raw;
    std::uint32_t offset;
    std::uint32_t size;
};

// Windows finds files whatever their case; so does the bundle, or a typo would only show in the release.
std::string Key(std::string path) {
    for (char& c : path) c = c == '\\' ? '/' : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return path;
}

bool IsText(const std::string& path) {
    const std::string ext = path.substr(std::min(path.size(), path.rfind('.')));
    return ext == ".json" || ext == ".svg" || ext == ".txt";
}

template <typename T>
void Append(std::string& out, const T& value) {
    out.append(reinterpret_cast<const char*>(&value), sizeof(T));
}

bool Fail(std::string* error, const char* why) {
    if (error != nullptr) *error = why;
    return false;
}

}  // namespace

std::string Pack(const std::vector<PackedFile>& files) {
    std::string index, text, raw;
    for (const PackedFile& f : files) {
        const std::string key = Key(f.path);
        const bool asText = IsText(key);
        std::string& block = asText ? text : raw;
        if (!asText) block.append((16 - block.size() % 16) % 16, '\0');
        Append(index, Entry{static_cast<std::uint32_t>(key.size()), asText ? 0u : 1u, static_cast<std::uint32_t>(block.size()),
                            static_cast<std::uint32_t>(f.bytes.size())});
        index += key;
        block += f.bytes;
    }
    index += text;
    int packedSize = 0;
    unsigned char* packed = CompressData(reinterpret_cast<const unsigned char*>(index.data()), static_cast<int>(index.size()), &packedSize);
    std::string body(reinterpret_cast<const char*>(packed), static_cast<std::size_t>(packedSize));
    MemFree(packed);
    body += raw;

    Header h{};
    std::memcpy(h.magic, kMagic, sizeof(kMagic));
    h.version = kVersion;
    h.crc = ComputeCRC32(reinterpret_cast<const unsigned char*>(body.data()), static_cast<int>(body.size()));
    h.packed = static_cast<std::uint32_t>(packedSize);
    h.unpacked = static_cast<std::uint32_t>(index.size());
    h.count = static_cast<std::uint32_t>(files.size());
    std::string out;
    Append(out, h);
    return out + body;
}

Bundle::~Bundle() { MemFree(text_); }

bool Bundle::Open(Bytes blob, std::string* error) {
    files_.clear();
    MemFree(text_);
    text_ = nullptr;

    Header h{};
    if (!blob || blob.size < sizeof(h)) return Fail(error, "the game data is missing");
    std::memcpy(&h, blob.data, sizeof(h));
    const unsigned char* body = blob.data + sizeof(h);
    const std::size_t bodySize = blob.size - sizeof(h);
    if (std::memcmp(h.magic, kMagic, sizeof(kMagic)) != 0 || h.version != kVersion || h.packed > bodySize ||
        ComputeCRC32(body, static_cast<int>(bodySize)) != h.crc) {
        return Fail(error, "the game data is damaged");
    }
    int size = 0;
    text_ = DecompressData(body, static_cast<int>(h.packed), &size);
    if (text_ == nullptr || static_cast<std::uint32_t>(size) != h.unpacked) return Fail(error, "the game data cannot be unpacked");

    // The checksum already vouches for the contents; the bounds are still checked, a bad packer must not crash the game.
    struct Found {
        std::string path;
        Entry entry;
    };
    std::vector<Found> found;
    std::size_t at = 0;
    for (std::uint32_t i = 0; i < h.count; ++i) {
        Entry e{};
        if (h.unpacked - at < sizeof(e)) return Fail(error, "the game data has a bad index");
        std::memcpy(&e, text_ + at, sizeof(e));
        at += sizeof(e);
        if (h.unpacked - at < e.pathSize) return Fail(error, "the game data has a bad index");
        found.push_back({std::string(reinterpret_cast<const char*>(text_ + at), e.pathSize), e});
        at += e.pathSize;
    }
    const Bytes text{text_ + at, h.unpacked - at};
    const Bytes raw{body + h.packed, bodySize - h.packed};
    for (Found& f : found) {
        const Bytes& block = f.entry.raw != 0 ? raw : text;
        if (f.entry.offset > block.size || f.entry.size > block.size - f.entry.offset) {
            files_.clear();
            return Fail(error, "the game data has a bad index");
        }
        files_[std::move(f.path)] = {block.data + f.entry.offset, f.entry.size};
    }
    return true;
}

Bytes Bundle::Find(const std::string& path) const {
    const auto it = files_.find(Key(path));
    return it == files_.end() ? Bytes{} : it->second;
}

#if defined(ELYMON_SINGLE_EXE)

namespace {
Bundle& Shipped() {
    static Bundle bundle;
    return bundle;
}
}  // namespace

bool Open(std::string* error) {
    Bytes blob;
    blob.data = proc::EmbeddedResource("ELYMON_ASSETS", &blob.size);
    if (!Shipped().Open(blob, error)) return false;
    TraceLog(LOG_INFO, "FILES: %d files inside the exe", static_cast<int>(Shipped().Files().size()));
    return true;
}

bool Exists(const std::string& path) { return static_cast<bool>(View(path)); }

Bytes View(const std::string& path) { return Shipped().Find(path); }

bool ReadText(const std::string& path, std::string& out) {
    const Bytes b = View(path);
    if (!b) return false;
    out.assign(reinterpret_cast<const char*>(b.data), b.size);
    return true;
}

std::vector<std::string> List(const std::string& folder) {
    const std::string prefix = Key(folder) + "/";
    std::vector<std::string> out;
    for (auto it = Shipped().Files().lower_bound(prefix); it != Shipped().Files().end() && it->first.compare(0, prefix.size(), prefix) == 0; ++it) {
        out.push_back(it->first);
    }
    return out;
}

#else

bool Open(std::string*) { return true; }

bool Exists(const std::string& path) { return FileExists(path.c_str()); }

bool ReadText(const std::string& path, std::string& out) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    out.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    return true;
}

Bytes View(const std::string& path) {
    // Kept for the whole run, like the mapped exe of the release: the callers hold on to the pointer.
    static std::mutex mutex;
    static std::map<std::string, std::string> kept;
    const std::lock_guard<std::mutex> lock(mutex);
    auto it = kept.find(path);
    if (it == kept.end()) {
        std::string bytes;
        if (!Exists(path) || !ReadText(path, bytes)) return {};
        it = kept.emplace(path, std::move(bytes)).first;
    }
    return {reinterpret_cast<const unsigned char*>(it->second.data()), it->second.size()};
}

std::vector<std::string> List(const std::string& folder) {
    std::vector<std::string> out;
    std::error_code ec;
    for (std::filesystem::recursive_directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
        if (it->is_regular_file(ec)) out.push_back(it->path().generic_string());
    }
    std::sort(out.begin(), out.end());
    return out;
}

#endif

}  // namespace elymon::files

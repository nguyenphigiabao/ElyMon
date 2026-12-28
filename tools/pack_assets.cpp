// Builds the asset bundle of the single-exe release: every data/*.json and every file in assets/, read back and
// compared with the originals before it is written. Run by CMake (cmake/SingleExe.cmake):
//   pack_assets <project folder> <output file>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#include "core/GameFiles.h"

namespace fs = std::filesystem;
using namespace elymon;

namespace {
int Fail(const std::string& why) {
    std::fprintf(stderr, "pack_assets: %s\n", why.c_str());
    return 1;
}
}  // namespace

int main(int argc, char** argv) {
    if (argc != 3) return Fail("usage: pack_assets <project folder> <output file>");
    const std::string root = fs::path(argv[1]).generic_string() + "/";
    std::vector<files::PackedFile> packed;
    for (const std::string folder : {"data", "assets"}) {
        for (const std::string& path : files::List(root + folder)) {
            const fs::path file(path);
            if (file.filename() == ".gitkeep" || (folder == "data" && file.extension() != ".json")) continue;
            files::PackedFile f;
            f.path = path.substr(root.size());
            if (!files::ReadText(path, f.bytes)) return Fail("cannot read " + path);
            packed.push_back(std::move(f));
        }
    }
    if (packed.empty()) return Fail("nothing found in " + root);

    const std::string blob = files::Pack(packed);
    files::Bundle check;
    std::string error;
    if (!check.Open({reinterpret_cast<const unsigned char*>(blob.data()), blob.size()}, &error)) return Fail(error);
    if (check.Files().size() != packed.size()) return Fail("files lost");
    std::size_t total = 0;
    for (const files::PackedFile& f : packed) {
        const files::Bytes back = check.Find(f.path);
        if (!back || std::string(reinterpret_cast<const char*>(back.data), back.size) != f.bytes) return Fail(f.path + " differs");
        total += f.bytes.size();
    }

    std::ofstream out(argv[2], std::ios::binary);
    out.write(blob.data(), static_cast<std::streamsize>(blob.size()));
    out.close();
    if (!out) return Fail(std::string("cannot write ") + argv[2]);
    std::printf("pack_assets: %d files, %.2f MB -> %.2f MB\n", static_cast<int>(packed.size()), static_cast<double>(total) / 1e6,
                static_cast<double>(blob.size()) / 1e6);
    return 0;
}

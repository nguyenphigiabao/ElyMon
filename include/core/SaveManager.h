#pragma once

#include <filesystem>
#include <future>
#include <optional>
#include <string>

#include <nlohmann/json.hpp>

// Demo Save System (Phase 4C-3 Save Foundation, docs/SAVE_SYSTEM.md): one save slot.
// File handling only, no game knowledge. The file is a versioned JSON envelope
//   {"format": "elymon-save", "version": 1, "savedAt": "...", "checksum": "<fnv1a64 of data>", "data": {...}}
// written atomically (temporary file -> replace). The previous valid save is kept as `.bak`;
// damaged or incompatible files are moved aside, never deleted.
namespace elymon {

class SaveManager {
public:
    static constexpr int kFormatVersion = 5;  // v4: pet swap (Phase 4F). v5: biome boss timers and the Heartseed item (Phase 4G).
    static constexpr const char* kFormatTag = "elymon-save";

    enum class LoadStatus { Ok, RestoredFromBackup, Missing, Corrupt, Incompatible };
    struct LoadResult {
        LoadStatus status = LoadStatus::Missing;
        nlohmann::json data;   // the envelope's "data" when Ok / RestoredFromBackup
        std::string message;   // short English text for the player (empty when Ok)
        bool Loaded() const { return status == LoadStatus::Ok || status == LoadStatus::RestoredFromBackup; }
    };

    SaveManager();
    explicit SaveManager(std::filesystem::path directory);
    // %LOCALAPPDATA%/ELYMON/ (Windows), else <project>/saves/.
    static std::filesystem::path DefaultDirectory();
    void SetDirectory(std::filesystem::path directory);
    const std::filesystem::path& Directory() const { return dir_; }
    std::filesystem::path SavePath() const { return dir_ / "slot1.json"; }
    std::filesystem::path BackupPath() const { return dir_ / "slot1.json.bak"; }

    // A save (or its backup) that passes validation. Cached until the next Write / Load.
    bool HasSave() const;
    // Atomic write. The current file, if valid, becomes the backup first.
    bool Write(const nlohmann::json& data, std::string* error = nullptr);
    // The same write on a worker thread (auto-save: the disk must not hold up a frame). Every other call here waits
    // for it first, and so does the destructor, so the files are never touched twice at once and nothing is lost.
    void WriteLater(nlohmann::json data);
    // Once per WriteLater, when it is done: empty = saved, else what went wrong.
    std::optional<std::string> TakeLaterResult();
    // Main file, else the backup. A damaged main file is renamed to `slot1.corrupt.json`, an
    // incompatible one to `slot1.incompatible.json`.
    LoadResult Load();
    LoadResult LoadBackup();  // only the backup (when the main save could not be applied)

    // Envelope check of one file's text: format, version and checksum. Exposed for tests.
    static LoadStatus Validate(const std::string& text, nlohmann::json* data, std::string* detail);
    static std::string Checksum(const nlohmann::json& data);
    static std::string Envelope(const nlohmann::json& data);  // the exact text Write puts on disk

private:
    static LoadStatus ReadFile(const std::filesystem::path& path, nlohmann::json* data, std::string* detail);
    // The whole write, "" or what went wrong. Uses nothing of the object: also runs on the worker.
    static std::string WriteFiles(const std::filesystem::path& dir, const nlohmann::json& data);
    void MoveAside(const std::filesystem::path& from, const char* suffix) const;
    void FinishLater() const;

    std::filesystem::path dir_;
    mutable int hasSave_ = -1;  // -1 unknown
    mutable std::future<std::string> later_;
    mutable std::optional<std::string> laterResult_;
};

}  // namespace elymon

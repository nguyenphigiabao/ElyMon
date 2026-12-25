#include "core/DiscordPresence.h"

#include <algorithm>
#include <cstring>
#include <nlohmann/json.hpp>
#include <utility>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>  // never together with raylib.h (name clashes): this file logs nothing, Game does
#endif

namespace elymon {

using json = nlohmann::json;

PresenceActivity DescribePresence(const PresenceFacts& f) {
    static constexpr const char* kBiomeKeys[] = {"biome_verdant_forest", "biome_frozen_tundra", "biome_shadow_woods",
                                                 "biome_golden_dunes", "biome_azure_coast", "biome_inferno_highlands"};
    using Scene = PresenceFacts::Scene;
    PresenceActivity a;
    a.start = f.start;
    if (f.scene == Scene::MainMenu || f.scene == Scene::StarterSelect) {
        a.details = f.scene == Scene::MainMenu ? "In the Main Menu" : "Choosing a starter pet";
        a.state = "Preparing for an adventure";
        return a;
    }
    const bool known = f.biome < Biome::Count;
    const std::string biome = known ? BiomeDisplayName(f.biome) : "";
    if (known) {
        a.smallImage = kBiomeKeys[static_cast<int>(f.biome)];
        a.smallText = biome;
    }
    const std::string exploring = known ? "Exploring " + biome : "Exploring";
    const std::string level = f.level > 0 ? "Level " + std::to_string(f.level) : "";
    const auto join = [](const std::string& l, const std::string& r) { return l.empty() || r.empty() ? l + r : l + " | " + r; };
    switch (f.scene) {
        case Scene::Break:
            a.details = "Taking a break";
            a.state = exploring;
            return a;
        case Scene::Defeated:
            a.details = "Defeated";
            a.state = known ? "In " + biome : "";
            return a;
        case Scene::AncientCelestial:
            a.details = "Encountering an Ancient Celestial";
            a.state = join(level, biome);
            return a;
        case Scene::BossFight:
            if (f.boss.empty()) break;
            a.details = "Fighting " + f.boss;
            a.state = join(level, biome);
            return a;
        default: break;
    }
    a.details = exploring;
    a.state = join(level, f.pet.empty() ? "" : "Pet: " + f.pet);
    return a;
}

DiscordPresence::DiscordPresence(Options options) : options_(std::move(options)) {}

void DiscordPresence::Set(const PresenceActivity& activity) {
    const std::lock_guard<std::mutex> lock(mutex_);
    latest_ = activity;
}

#if defined(_WIN32)

namespace {

enum Opcode : std::uint32_t { kHandshake = 0, kFrame = 1, kClose = 2, kPing = 3, kPong = 4 };
constexpr const char* kApplicationId = "1585825260585091137";  // public, not a secret
constexpr DWORD kIoMs = 1000;
constexpr int kReadyMs = 30000;  // Discord can take over 6 s when the game was restarted a few times in a row
constexpr std::uint32_t kMaxBody = 64 * 1024;

// Reads or writes exactly `size` bytes. False on an error, after `ms`, or as soon as `stop` is set (null = ignore).
bool Transfer(HANDLE pipe, HANDLE stop, bool write, char* data, std::uint32_t size, DWORD ms) {
    HANDLE done = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (done == nullptr) return false;
    bool ok = true;
    while (ok && size > 0) {
        OVERLAPPED io{};
        io.hEvent = done;
        ResetEvent(done);
        const BOOL started = write ? WriteFile(pipe, data, size, nullptr, &io) : ReadFile(pipe, data, size, nullptr, &io);
        if (!started && GetLastError() != ERROR_IO_PENDING) {
            ok = false;
            break;
        }
        const HANDLE waits[2] = {done, stop};
        if (WaitForMultipleObjects(stop != nullptr ? 2 : 1, waits, FALSE, ms) != WAIT_OBJECT_0) {
            CancelIoEx(pipe, &io);
            ok = false;  // still wait below: `io` and `data` must outlive the operation
        }
        DWORD moved = 0;
        if (!GetOverlappedResult(pipe, &io, &moved, TRUE) || moved == 0) ok = false;
        data += moved;
        size -= std::min<std::uint32_t>(size, moved);
    }
    CloseHandle(done);
    return ok;
}

bool Send(HANDLE pipe, HANDLE stop, std::uint32_t opcode, const std::string& body, DWORD ms = kIoMs) {
    const std::uint32_t head[2] = {opcode, static_cast<std::uint32_t>(body.size())};
    std::string frame(sizeof(head), '\0');
    std::memcpy(&frame[0], head, sizeof(head));
    frame += body;
    return Transfer(pipe, stop, true, &frame[0], static_cast<std::uint32_t>(frame.size()), ms);
}

enum class Got { Nothing, Frame, Broken };
Got Receive(HANDLE pipe, HANDLE stop, std::uint32_t& opcode, std::string& body) {
    DWORD waiting = 0;
    if (!PeekNamedPipe(pipe, nullptr, 0, nullptr, &waiting, nullptr)) return Got::Broken;
    std::uint32_t head[2] = {0, 0};
    if (waiting < sizeof(head)) return Got::Nothing;
    if (!Transfer(pipe, stop, false, reinterpret_cast<char*>(head), sizeof(head), kIoMs) || head[1] > kMaxBody) return Got::Broken;
    opcode = head[0];
    body.assign(head[1], '\0');
    return Transfer(pipe, stop, false, &body[0], head[1], kIoMs) ? Got::Frame : Got::Broken;
}

// Discord takes texts of 2 to 128 characters.
void PutText(json& j, const char* key, std::string text) {
    if (text.size() > 128) {
        std::size_t end = 128;
        while (end > 0 && (static_cast<unsigned char>(text[end]) & 0xC0) == 0x80) --end;  // not inside a UTF-8 character
        text.resize(end);
    }
    if (text.size() >= 2) j[key] = std::move(text);
}

std::string ActivityBody(const PresenceActivity* a, std::uint64_t nonce) {
    json activity;  // null clears it
    if (a != nullptr) {
        activity = {{"type", 0}};
        PutText(activity, "details", a->details);
        PutText(activity, "state", a->state);
        if (a->start > 0) activity["timestamps"]["start"] = a->start;
        json& assets = activity["assets"] = {{"large_image", "elymon_logo"}, {"large_text", "ELYMON"}};
        PutText(assets, "small_image", a->smallImage);
        PutText(assets, "small_text", a->smallText);
    }
    const json body = {{"cmd", "SET_ACTIVITY"},
                       {"args", {{"pid", GetCurrentProcessId()}, {"activity", activity}}},
                       {"nonce", std::to_string(nonce)}};
    return body.dump(-1, ' ', false, json::error_handler_t::replace);
}

}  // namespace

void DiscordPresence::SetEnabled(bool on) {
    if (on == thread_.joinable()) return;
    if (on) {
        stop_ = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (stop_ != nullptr) thread_ = std::thread([this] { Run(); });
        return;
    }
    SetEvent(stop_);
    thread_.join();
    CloseHandle(stop_);
    stop_ = nullptr;
}

void DiscordPresence::Run() {
    do {
        for (int i = 0; i < 10 && WaitForSingleObject(stop_, 0) == WAIT_TIMEOUT; ++i) {
            // Identification only: whoever owns the pipe cannot act with the player's rights.
            const HANDLE pipe = CreateFileA((options_.pipe + std::to_string(i)).c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
                                            FILE_FLAG_OVERLAPPED | SECURITY_SQOS_PRESENT | SECURITY_IDENTIFICATION, nullptr);
            if (pipe == INVALID_HANDLE_VALUE) continue;
            Serve(pipe);
            CloseHandle(pipe);
            if (connected_.exchange(false)) break;  // it was a working Discord; otherwise try the next pipe
        }
    } while (WaitForSingleObject(stop_, static_cast<DWORD>(options_.retryMs)) == WAIT_TIMEOUT);
}

void DiscordPresence::Serve(void* pipe) {
    if (!Send(pipe, stop_, kHandshake, json{{"v", 1}, {"client_id", kApplicationId}}.dump())) return;
    const std::uint64_t opened = GetTickCount64();
    PresenceActivity sent;
    bool ready = false, any = false;
    std::uint64_t nonce = 0;
    std::uint32_t opcode = 0;
    std::string body;
    do {
        Got got;
        while ((got = Receive(pipe, stop_, opcode, body)) == Got::Frame && WaitForSingleObject(stop_, 0) == WAIT_TIMEOUT) {
            if (opcode == kClose) return;
            if (opcode == kPing && !Send(pipe, stop_, kPong, body)) return;
            // READY also names the Discord user: nothing of it is kept or logged.
            if (opcode == kFrame && !ready && body.find("\"READY\"") != std::string::npos) connected_ = ready = true;
        }
        if (got == Got::Broken) break;
        const std::uint64_t now = GetTickCount64();
        if (!ready) {
            if (now - opened > static_cast<std::uint64_t>(kReadyMs)) return;
            continue;
        }
        if (lastSendMs_ != 0 && now - lastSendMs_ < static_cast<std::uint64_t>(options_.gapMs)) continue;
        PresenceActivity next;
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            next = latest_;
        }
        if (next.details.empty() || (any && next == sent)) continue;
        if (!Send(pipe, stop_, kFrame, ActivityBody(&next, ++nonce))) break;
        lastSendMs_ = now;
        sent = std::move(next);
        any = true;
    } while (WaitForSingleObject(stop_, 100) == WAIT_TIMEOUT);
    // Switched off or leaving the game. Discord also drops the activity when the pipe closes.
    if (any && WaitForSingleObject(stop_, 0) == WAIT_OBJECT_0) {
        Send(pipe, nullptr, kFrame, ActivityBody(nullptr, ++nonce), 200);
        lastSendMs_ = GetTickCount64();
    }
}

#else

void DiscordPresence::SetEnabled(bool) {}
void DiscordPresence::Run() {}
void DiscordPresence::Serve(void*) {}

#endif

}  // namespace elymon

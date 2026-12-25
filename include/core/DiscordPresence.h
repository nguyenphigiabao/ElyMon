#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>

#include "world/Biome.h"

// Discord Rich Presence (2026-12-25): the player's Discord profile shows what they are doing in ELYMON. Talks to the
// Discord desktop app over its local pipe (docs.discord.com/developers/topics/rpc), no login and no SDK.
namespace elymon {

// What Discord shows. Empty strings are left out.
struct PresenceActivity {
    std::string details;     // first line
    std::string state;       // second line
    std::string smallImage;  // art asset key of the Developer Portal; Discord ignores a key that is not uploaded
    std::string smallText;
    std::int64_t start = 0;  // Unix seconds, shown as elapsed time

    bool operator==(const PresenceActivity& o) const {
        return details == o.details && state == o.state && smallImage == o.smallImage && smallText == o.smallText && start == o.start;
    }
};

// The game facts the text is made of.
struct PresenceFacts {
    enum class Scene { MainMenu, StarterSelect, Exploring, BossFight, AncientCelestial, Break, Defeated };
    Scene scene = Scene::MainMenu;
    Biome biome = Biome::Count;  // Count = unknown
    int level = 0;
    std::string pet;             // empty = no pet
    std::string boss;
    std::int64_t start = 0;
};
PresenceActivity DescribePresence(const PresenceFacts& facts);

// The connection. Its own thread finds Discord, sends the newest activity and reconnects, so a missing, closed or
// hung Discord never holds up a frame.
class DiscordPresence {
public:
    struct Options {
        std::string pipe = "\\\\.\\pipe\\discord-ipc-";  // + 0..9; tests use their own
        int retryMs = 15000;                              // between two searches for Discord
        int gapMs = 4000;                                 // between two updates (Discord allows 5 in 20 s)
    };
    DiscordPresence() : DiscordPresence(Options{}) {}
    explicit DiscordPresence(Options options);
    ~DiscordPresence() { SetEnabled(false); }
    DiscordPresence(const DiscordPresence&) = delete;
    DiscordPresence& operator=(const DiscordPresence&) = delete;

    void SetEnabled(bool on);  // off clears the activity and closes the connection; cheap when nothing changes
    void Set(const PresenceActivity& activity);
    bool Connected() const { return connected_; }

private:
    void Run();
    void Serve(void* pipe);  // one connection, until it breaks or the thread stops

    Options options_;
    std::thread thread_;
    void* stop_ = nullptr;  // Windows event, set to end the thread
    std::atomic<bool> connected_{false};
    std::mutex mutex_;
    PresenceActivity latest_;       // guarded by mutex_
    std::uint64_t lastSendMs_ = 0;  // kept when switched off and on: Discord's limit still counts
};

}  // namespace elymon

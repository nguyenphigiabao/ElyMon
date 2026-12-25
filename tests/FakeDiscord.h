#pragma once

#include <cstdint>
#include <string>

// A stand-in for the Discord desktop app: the server end of a local pipe (own file: windows.h clashes with raylib.h).
class FakeDiscord {
public:
    explicit FakeDiscord(const std::string& pipeName);
    ~FakeDiscord();
    bool Accept(int ms);                                       // waits for the game to connect
    bool Read(std::uint32_t& opcode, std::string& body, int ms);  // one frame
    void Write(std::uint32_t opcode, const std::string& body);
    void Drop();                                               // Discord closes; Accept can be called again

private:
    void* pipe_;
};
std::string FakeDiscordPipePrefix();  // unique to this test process

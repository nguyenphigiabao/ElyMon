#include "FakeDiscord.h"

#include <cstring>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

// Non-blocking pipe polled every few milliseconds: enough for a test.
FakeDiscord::FakeDiscord(const std::string& name)
    : pipe_(CreateNamedPipeA(name.c_str(), PIPE_ACCESS_DUPLEX, PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_NOWAIT, 1, 65536, 65536, 0, nullptr)) {}
FakeDiscord::~FakeDiscord() { CloseHandle(pipe_); }

bool FakeDiscord::Accept(int ms) {
    for (int t = 0; t <= ms; t += 5) {
        if (ConnectNamedPipe(pipe_, nullptr) == 0 && GetLastError() == ERROR_PIPE_CONNECTED) return true;
        Sleep(5);
    }
    return false;
}

bool FakeDiscord::Read(std::uint32_t& opcode, std::string& body, int ms) {
    for (int t = 0; t <= ms; t += 5) {
        std::uint32_t head[2];
        DWORD n = 0, waiting = 0;
        if (PeekNamedPipe(pipe_, head, sizeof(head), &n, &waiting, nullptr) && n == sizeof(head) && waiting >= sizeof(head) + head[1]) {
            ReadFile(pipe_, head, sizeof(head), &n, nullptr);
            opcode = head[0];
            body.assign(head[1], '\0');
            return head[1] == 0 || (ReadFile(pipe_, &body[0], head[1], &n, nullptr) && n == head[1]);
        }
        Sleep(5);
    }
    return false;
}

void FakeDiscord::Write(std::uint32_t opcode, const std::string& body) {
    const std::uint32_t head[2] = {opcode, static_cast<std::uint32_t>(body.size())};
    std::string f(sizeof(head), '\0');
    std::memcpy(&f[0], head, sizeof(head));
    f += body;
    DWORD n = 0;
    WriteFile(pipe_, f.data(), static_cast<DWORD>(f.size()), &n, nullptr);
}

void FakeDiscord::Drop() { DisconnectNamedPipe(pipe_); }

std::string FakeDiscordPipePrefix() { return "\\\\.\\pipe\\elymon-test-ipc-" + std::to_string(GetCurrentProcessId()) + "-"; }

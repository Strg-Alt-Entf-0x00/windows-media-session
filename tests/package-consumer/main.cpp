#include <media_session/media_session.h>

#include <cstdint>

int main() {
    const auto invalidWindow = reinterpret_cast<HWND>(static_cast<std::uintptr_t>(1));
    const auto session = windows_platform::MediaSession::create(invalidWindow);
    return session ? 1 : 0;
}

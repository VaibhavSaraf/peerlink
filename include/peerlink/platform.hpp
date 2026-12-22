#pragma once

// Platform layer: hides the differences between POSIX sockets and Winsock.
// platform.hpp and platform.cpp are the only files that may use #ifdef _WIN32.

#include <string>

#ifdef _WIN32
// TODO(step 1): include the Winsock headers.
#else
// TODO(step 1): include the POSIX headers needed to create a socket.
#endif

namespace peerlink::platform {

// TODO(step 1): these are placeholders so the project builds.
// Give each OS its own correct socket type and "invalid" value.
using SocketHandle = int;
inline constexpr SocketHandle kInvalidSocket = -1;

// Starts the network library when created and stops it when destroyed.
// Create one in main() before using any socket.
class NetworkInit {
public:
    // Throws std::runtime_error if startup fails.
    NetworkInit();
    ~NetworkInit();

    // TODO(step 1): what would go wrong if this object were copied?
    // Declare the copy operations to match your answer.
};

// Closes a socket. Does nothing if the handle is kInvalidSocket.
void closeSocket(SocketHandle socket) noexcept;

// Returns the error code of the last failed socket call on this thread.
[[nodiscard]] int lastSocketError() noexcept;

// Turns an error code into readable text.
[[nodiscard]] std::string socketErrorMessage(int error);

// True if the error means "nothing to do right now, try again later".
[[nodiscard]] bool isWouldBlock(int error) noexcept;

// Makes calls on this socket return at once instead of waiting.
// Returns false on failure; the caller can then ask lastSocketError() why.
[[nodiscard]] bool setNonBlocking(SocketHandle socket) noexcept;

} // namespace peerlink::platform

#pragma once

// Socket layer: one object owns one socket and closes it automatically.

#include "peerlink/platform.hpp"

namespace peerlink
{
    // Owns one socket. Closes it when the object is destroyed.
    // Can be moved, but not copied.

    /*
    IP Address = The building's street address (which computer/server).
    Port Number = The apartment number (which specific program on that computer).
    Socket = The doorway/phone at IP + Port that your code actually reads from and writes to.
    */
    class Socket
    {
    public:
        // An empty Socket that owns nothing.
        Socket() noexcept = default;

        // Takes ownership of an open handle: from now on, this object closes it.
        explicit Socket(platform::SocketHandle handle) noexcept;

        // Closes the socket, if this object still owns one.
        ~Socket();

        // No copies: two objects would own the same socket and both close it.
        Socket(const Socket &) = delete;
        Socket &operator=(const Socket &) = delete;

        // Moving takes the socket and leaves the other object empty.
        Socket(Socket &&other) noexcept;
        Socket &operator=(Socket &&other) noexcept;

        // True if this object owns a socket.
        [[nodiscard]] bool isValid() const noexcept;

        // Lets you use the handle in system calls. This object still owns it,
        // so the caller must not close it.
        [[nodiscard]] platform::SocketHandle handle() const noexcept;

        // Closes the socket now. Safe to call more than once.
        void close() noexcept;

    private:
        // The socket we own. kInvalidSocket means we own nothing.
        platform::SocketHandle handle_{platform::kInvalidSocket};
    };

} // namespace peerlink

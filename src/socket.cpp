#include "peerlink/socket.hpp"

namespace peerlink
{
    // Just remember the handle. From now on, closing it is our job.
    Socket::Socket(platform::SocketHandle handle) noexcept : handle_{handle}
    {
    }

    // An empty Socket is fine here: closeSocket ignores kInvalidSocket.
    Socket::~Socket()
    {
        platform::closeSocket(handle_);
    }

    // Runs for a new object: Socket b{std::move(a)};
    // Take the socket, then empty the other object so only we close it.
    Socket::Socket(Socket &&other) noexcept : handle_{other.handle_}
    {
        other.handle_ = platform::kInvalidSocket;
    }

    // Runs for an object that already exists: c = std::move(b);
    Socket &Socket::operator=(Socket &&other) noexcept
    {
        // Moving into itself: stop here, or we would close our own socket.
        if (this == &other)
            return *this;

        // We may already own a socket. Close it first, or it leaks.
        platform::closeSocket(handle_);

        // Take the other socket and leave the other object empty.
        handle_ = other.handle_;
        other.handle_ = platform::kInvalidSocket;

        return *this;
    }

    // True while we own a socket. False after close() or after moving away.
    bool Socket::isValid() const noexcept
    {
        return handle_ != platform::kInvalidSocket;
    }

    // Only lends the number, for calls like ::send(). We still own the socket.
    platform::SocketHandle Socket::handle() const noexcept
    {
        return handle_;
    }

    // Forget the number after closing. The system may give it to a new socket,
    // and a second close() must not close that one.
    void Socket::close() noexcept
    {
        platform::closeSocket(handle_);
        handle_ = platform::kInvalidSocket;
    }

} // namespace peerlink

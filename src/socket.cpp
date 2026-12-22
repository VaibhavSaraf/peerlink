#include "peerlink/socket.hpp"

namespace peerlink
{
    Socket::Socket(platform::SocketHandle handle) noexcept : handle_{handle}
    {
    }

    Socket::~Socket()
    {
        platform::closeSocket(handle_);
    }

    Socket::Socket(Socket &&other) noexcept : handle_{other.handle_}
    {
        other.handle_ = platform::kInvalidSocket;
    }

    Socket &Socket::operator=(Socket &&other) noexcept
    {
        if (this == &other)
            return *this;

        platform::closeSocket(handle_);
        handle_ = other.handle_;
        other.handle_ = platform::kInvalidSocket;

        return *this;
    }

    bool Socket::isValid() const noexcept
    {
        return handle_ != platform::kInvalidSocket;
    }

    platform::SocketHandle Socket::handle() const noexcept
    {
        return handle_;
    }

    void Socket::close() noexcept
    {
        platform::closeSocket(handle_);
        handle_ = platform::kInvalidSocket;
    }

} // namespace peerlink

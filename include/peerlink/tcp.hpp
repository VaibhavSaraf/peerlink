#pragma once

// Socket layer: functions that open TCP connections and move bytes.
// All sockets here are blocking for now. Step 5 changes that.
// No #ifdef _WIN32 here. Use the platform layer instead.
//
// If a system call fails, these functions throw std::system_error.

#include "peerlink/socket.hpp"

#include <cstdint>
#include <string>
#include <string_view>

namespace peerlink
{
    // Server: opens a socket that waits for clients on this port.
    // Only programs on this computer can connect for now (127.0.0.1).
    [[nodiscard]] Socket listenOn(std::uint16_t port);

    // Server: waits until a client connects.
    // Returns a new socket for that client; the listener stays open.
    [[nodiscard]] Socket acceptClient(const Socket &listener);

    // Client: connects to a server, for example connectTo("127.0.0.1", 5000).
    // Throws std::invalid_argument if the ip text is not a valid IPv4 address.
    [[nodiscard]] Socket connectTo(const std::string &ip, std::uint16_t port);

    // Sends all of the data, even if it takes several send() calls.
    void sendAll(const Socket &socket, std::string_view data);

    // Waits for some data and returns it. It can be only a part of what the
    // other side sent. An empty string means the other side closed.
    [[nodiscard]] std::string receiveSome(const Socket &socket);

} // namespace peerlink

#include "peerlink/tcp.hpp"

#include <stdexcept>
#include <system_error>
#include <array>
#include <algorithm>
#include <cstddef>

// TODO(step 3): add any other headers you need.

// The bodies below are placeholders so the project builds.
// Remove each [[maybe_unused]] once you use the parameter.
// tcp.hpp says what each function must do and when it must throw.

namespace peerlink
{
    Socket listenOn(std::uint16_t port)
    {
        // std::system_error with platform::lastSocketError().

        // Step 1: create a TCP socket for IPv4 with ::socket().
        //         Put it in a Socket object right away, so it can't leak.
        Socket listener{::socket(AF_INET, SOCK_STREAM, 0)};

        if (!listener.isValid())
        {
            throw std::system_error(platform::lastSocketError(), std::system_category(), "socket");
        }

        // Step 2: call platform::allowPortReuse().
        //         Think: why must this come before step 4?
        if (!platform::allowPortReuse(listener.handle()))
        {
            throw std::system_error(platform::lastSocketError(), std::system_category(), "allowPortReuse");
        }

        // Step 3: fill in a sockaddr_in: the family, the port and the IP.
        //         Use 127.0.0.1 (INADDR_LOOPBACK).
        //         The port and the IP must be in network byte order.
        // sizeof(sockaddr_in) = 16 bytes
        // hton - host to network, s - short, l - long
        // ::htons / ::htonl  = to convert multi-byte integers from host byte order (your CPU's native layout) to network byte order (big-endian, required by TCP/IP)
        sockaddr_in address{};
        address.sin_family = AF_INET;                     // Address family (always AF_INET for IPv4)
        address.sin_port = htons(port);                   // Port number (in network byte order)
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // IPv4 address (32-bit)

        // Step 4: give the socket this address with ::bind().
        //         It wants a sockaddr pointer, so you need a cast.
        if (::bind(listener.handle(), reinterpret_cast<const sockaddr *>(&address), static_cast<socklen_t>(sizeof(address))) != 0)
        {
            throw std::system_error(platform::lastSocketError(), std::system_category(), "bind");
        }

        // Step 5: start waiting for clients with ::listen().
        if (::listen(listener.handle(), SOMAXCONN) != 0)
        {
            throw std::system_error(platform::lastSocketError(), std::system_category(), "listen");
        }

        // Step 6: return the Socket
        return listener;
    }

    Socket acceptClient(const Socket &listener)
    {
        // The program stops here until a client connects.
        // The two nullptr mean: we don't need to know the client's address.
        // What accept() does: it takes the next waiting client from a listening socket and returns a new socket for talking to that client.
        Socket client{::accept(listener.handle(), nullptr, nullptr)};

        if (!client.isValid())
        {
            throw std::system_error(platform::lastSocketError(), std::system_category(), "accept");
        }

        return client;
    }

    Socket connectTo(const std::string &ip, std::uint16_t port)
    {
        sockaddr_in peer{};
        peer.sin_family = AF_INET;
        peer.sin_port = htons(port);
        if (::inet_pton(AF_INET, ip.c_str(), &peer.sin_addr) != 1)
        {
            throw std::invalid_argument("Invalid IP");
        }

        Socket server(::socket(AF_INET, SOCK_STREAM, 0));
        if (!server.isValid())
        {
            throw std::system_error(platform::lastSocketError(), std::system_category(), "socket");
        }

        if (::connect(server.handle(), reinterpret_cast<const sockaddr *>(&peer), static_cast<socklen_t>(sizeof(peer))) != 0)
        {
            throw std::system_error(platform::lastSocketError(), std::system_category(), "connect");
        }
        return server;
    }

    // What: sends all of the data.
    // Why a loop: send() may take only a part, for example 3 of 5 bytes.
    void sendAll(const Socket &socket, std::string_view data)
    {
        // The most we pass to one send() call. Windows takes the size as an int,
        // so a small limit makes sure that a very big size always fits.
        constexpr std::size_t kMaxChunk = 64 * 1024;

        while (!data.empty())
        {
            const std::size_t chunk = std::min(data.size(), kMaxChunk);

            // sent = how many bytes the system really took, or -1 on error.
            const auto sent = ::send(socket.handle(), data.data(), static_cast<int>(chunk), platform::kSendFlags);
            if (sent < 0)
            {
                throw std::system_error(platform::lastSocketError(), std::system_category(), "send");
            }

            // Drop the part that is already sent. The loop sends the rest.
            data.remove_prefix(static_cast<std::size_t>(sent));
        }
    }

    // What: waits for data and returns what has arrived so far.
    // Why only "some": TCP is a stream of bytes, not messages. "hello" can arrive
    // as "hel" and then "lo", so the caller decides if it needs more.
    std::string receiveSome(const Socket &socket)
    {
        // Room for the incoming bytes. We get at most this many per call.
        std::array<char, 4096> buffer{};
        // recv has three kinds of result:
        //   more than 0: that many bytes arrived
        //   0:           the other side closed the connection
        //   less than 0: an error
        const auto received = ::recv(socket.handle(), buffer.data(), static_cast<int>(buffer.size()), 0);
        if (received < 0)
        {
            throw std::system_error(platform::lastSocketError(), std::system_category(), "recv");
        }

        // Copy only the bytes that arrived, not the whole buffer.
        // If the other side closed, received is 0 and the text is empty.
        return std::string(buffer.data(), static_cast<std::size_t>(received));
    }

} // namespace peerlink

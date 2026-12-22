#include "peerlink/tcp.hpp"
#include <algorithm>    // std::min
#include <array>
#include <cstddef>      // std::size_t
#include <stdexcept>    // std::invalid_argument
#include <system_error> // std::system_error: an error code plus readable text

namespace peerlink
{
    // What: opens the server's socket and starts waiting for clients.
    // Why: clients need a fixed port to connect to, like a phone number.
    Socket listenOn(std::uint16_t port)
    {
        // 1. Create the socket. A Socket object owns it, so it can't leak.
        Socket listener{::socket(AF_INET, SOCK_STREAM, 0)};

        if (!listener.isValid())
        {
            throw std::system_error(platform::lastSocketError(), std::system_category(), "socket");
        }

        // 2. Allow port reuse. Must come before bind, or it has no effect.
        if (!platform::allowPortReuse(listener.handle()))
        {
            throw std::system_error(platform::lastSocketError(), std::system_category(), "allowPortReuse");
        }

        // 3. Fill in the address: which computer and which port.
        // htons and htonl change the byte order, because networks send the
        // biggest byte first and most PCs store the smallest byte first.
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(port);
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

        // 4. bind: give the socket this address. Fails if the port is in use.
        if (::bind(listener.handle(), reinterpret_cast<const sockaddr *>(&address), static_cast<socklen_t>(sizeof(address))) != 0)
        {
            throw std::system_error(platform::lastSocketError(), std::system_category(), "bind");
        }

        // 5. listen: start accepting calls. Clients can now wait in line.
        if (::listen(listener.handle(), SOMAXCONN) != 0)
        {
            throw std::system_error(platform::lastSocketError(), std::system_category(), "listen");
        }

        return listener;
    }

    // What: waits for one client and returns a new socket to talk to it.
    // Why a new socket: the listener must stay free to answer other clients.
    Socket acceptClient(const Socket &listener)
    {
        // The program stops here until a client connects.
        // The two nullptr mean: we don't need to know the client's address.
        Socket client{::accept(listener.handle(), nullptr, nullptr)};

        if (!client.isValid())
        {
            throw std::system_error(platform::lastSocketError(), std::system_category(), "accept");
        }

        return client;
    }

    // What: connects to a server, like dialing a phone number.
    // Why no bind here: nobody calls the client, so the system picks a free port.
    Socket connectTo(const std::string &ip, std::uint16_t port)
    {
        // 1. Create the socket, the same way as the server does.
        Socket server{::socket(AF_INET, SOCK_STREAM, 0)};

        if (!server.isValid())
        {
            throw std::system_error(platform::lastSocketError(), std::system_category(), "socket");
        }

        // 2. Fill in the address of the server we want to reach.
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(port);

        // 3. inet_pton: turn text like "127.0.0.1" into a number.
        // Careful: it returns 1 when it works, not 0. Bad text is the user's
        // mistake and not a system error, so there is no error code to read.
        if (::inet_pton(AF_INET, ip.c_str(), &address.sin_addr) != 1)
        {
            throw std::invalid_argument("not a valid IPv4 address: " + ip);
        }

        // 4. connect: call the server. Fails if nobody listens on that port.
        if (::connect(server.handle(), reinterpret_cast<const sockaddr *>(&address), static_cast<socklen_t>(sizeof(address))) != 0)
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

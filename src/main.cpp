#include "peerlink/platform.hpp"
#include "peerlink/tcp.hpp"

#include <charconv>
#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

// Temporary program for step 3. Run it in two terminals:
//   peerlink server 5000
//   peerlink client 127.0.0.1 5000 hello

namespace
{
    // Waits for one client and sends back everything it says, until it disconnects.
    // What: waits for one client and sends back everything it says (an echo).
    // Why: it is the simplest way to see that both directions work.
    void runServer(std::uint16_t port)
    {
        // TODO(step 3): use the functions from tcp.hpp. How many sockets do you need?
        // The listener only waits for clients. It never sends or receives data.
        const peerlink::Socket listener = peerlink::listenOn(port);

        // endl shows the text now, before the program stops and waits.
        std::cout << "waiting for a client on port " << port << std::endl;

        const peerlink::Socket client = peerlink::acceptClient(listener);
        std::cout << "client connected" << std::endl;

        while (true)
        {
            // Waits here until some data arrives.
            const std::string data = peerlink::receiveSome(client);

            // Empty means the client closed the connection, so we are done.
            if (data.empty())
                break;

            std::cout << "received " << data.size() << " bytes" << std::endl;
            peerlink::sendAll(client, data);
        }
        // Both sockets close by themselves when this function ends.
        std::cout << "client disconnected" << std::endl;
    }

    // Sends the text to the server and prints "reply: " and what comes back.
    void runClient(const std::string &ip, std::uint16_t port,
                   const std::string &text)
    {
        const peerlink::Socket server = peerlink::connectTo(ip, port);
        peerlink::sendAll(server, text);

        // The reply can arrive in parts, so collect them until it is complete.
        // An echo is as long as the text we sent, so we know when to stop.
        std::string reply;

        while (reply.size() < text.size())
        {
            const std::string part = peerlink::receiveSome(server);

            // The server closed too early. Without this check we would loop forever.
            if (part.empty())
            {
                throw std::runtime_error("the server closed before the full reply arrived");
            }

            reply += part;
        }

        std::cout << "reply: " << reply << "\n";
    }

    // Turns text like "5000" into a port number. Throws if it is not a valid port.
    std::uint16_t parsePort(std::string_view text)
    {
        std::uint16_t port = 0;
        const char *end = text.data() + text.size();

        // from_chars reads the number and tells us where it stopped.
        const auto result = std::from_chars(text.data(), end, port);

        // Reject: not a number or too big, extra text like "50x", and port 0.
        if (result.ec != std::errc{} || result.ptr != end || port == 0)
        {
            throw std::invalid_argument("the port must be a number from 1 to 65535");
        }
        return port;
    }
}

int main(int argc, char *argv[])
{
    // Any error below throws, and the catch at the end prints it.
    try
    {
        // Must exist before the first socket and outlive all of them.
        peerlink::platform::NetworkInit network;

        // argv[0] is the program name, so our own words start at argv[1].
        const std::string mode = argc > 1 ? argv[1] : "";

        if (mode == "server" && argc == 3)
        {
            runServer(parsePort(argv[2]));
            return 0;
        }
        if (mode == "client" && argc == 5)
        {
            runClient(argv[2], parsePort(argv[3]), argv[4]);
            return 0;
        }

        // The words did not match either mode, so show how to use the program.
        std::cerr << "usage: peerlink server <port>\n"
                  << "       peerlink client <ip> <port> <text>\n";
        return 1;
    }
    catch (const std::exception &error)
    {
        std::cerr << "error: " << error.what() << "\n";
        return 1;
    }
}

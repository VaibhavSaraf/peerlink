#include "peerlink/platform.hpp"

#include <iostream>

namespace platform = peerlink::platform;
int main()
{
    platform::NetworkInit network;
    platform::SocketHandle socket = ::socket(AF_INET, SOCK_STREAM, 0);

    if (socket == platform::kInvalidSocket)
    {
        std::cerr << platform::socketErrorMessage(platform::lastSocketError()) << "\n";
        return 1;
    }

    if (!platform::setNonBlocking(socket))
    {
        std::cerr << platform::socketErrorMessage(platform::lastSocketError()) << "\n";
        platform::closeSocket(socket);
        return 1;
    }
    platform::closeSocket(socket);

    if (!platform::setNonBlocking(socket))
    {
        std::cerr << platform::socketErrorMessage(platform::lastSocketError()) << "\n";
        return 0;
    }

    std::cerr << "expected an error on a closed socket\n";
    return 1;
}

#include "peerlink/platform.hpp"
#include "peerlink/socket.hpp"

#include <iostream>
#include <utility>

namespace platform = peerlink::platform;

int main()
{
    // Created first, so it is destroyed last, after all the sockets.
    platform::NetworkInit network;
    std::cout << std::boolalpha; // print true/false instead of 1/0

    // 1. Create a socket. `a` owns it.
    peerlink::Socket a{::socket(AF_INET, SOCK_STREAM, 0)};
    if (!a.isValid())
    {
        std::cerr << platform::socketErrorMessage(platform::lastSocketError()) << "\n";
        return 1;
    }

    // 2. `b` is new, so this calls the move constructor.
    peerlink::Socket b{std::move(a)};
    std::cout << "a to b: a=" << a.isValid() << " b=" << b.isValid() << "\n";

    // 3. `c` already owns a socket, so this calls move assignment,
    //    which closes the old socket of `c` first.
    peerlink::Socket c{::socket(AF_INET, SOCK_STREAM, 0)};
    if (!c.isValid())
    {
        std::cerr << platform::socketErrorMessage(platform::lastSocketError()) << "\n";
        return 1;
    }
    c = std::move(b);
    std::cout << "b to c: b=" << b.isValid() << " c=" << c.isValid() << "\n";

    // 4. The second close must do nothing.
    c.close();
    c.close();
    std::cout << "closed: c=" << c.isValid() << "\n";

    return 0;
}

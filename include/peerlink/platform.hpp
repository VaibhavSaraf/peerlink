#pragma once

// Platform layer: hides the differences between POSIX sockets and Winsock.
// platform.hpp and platform.cpp are the only files that may use #ifdef _WIN32.

#include <string>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <sys/socket.h> // socket(), bind(), listen(), accept()
#include <netinet/in.h> // sockaddr_in, INADDR_ANY
#include <arpa/inet.h>  // htons(), inet_pton()
#endif

/*
 - Unix: sockets are built into the kernel, the core of the operating system. It's already running before your program starts, so ::socket() just works.
 - Windows: your program uses sockets through a library, ws2_32.dll. Each program must switch it on with WSAStartup, which also says which version you want (2.2), and switch it off with WSACleanup.

 The reason is mostly history. Early Windows had no built-in networking. Different companies sold their own versions, so programs needed a "start up and check the version" step. Windows has networking built in now, but it kept that step so old programs still work.
 */
namespace peerlink::platform
{
#ifdef _WIN32
    /*
    socket() returns INVALID_SOCKET when it fails, not 0. Microsoft's docs say a valid SOCKET can be any value from 0 to INVALID_SOCKET - 1, so 0 is not safe there either.

    SOCKET is unsigned, so it has no negative values. INVALID_SOCKET is -1 converted to that type, which gives the largest possible value. This also means a check like socket < 0 is never true on Windows.
    */
    using SocketHandle = SOCKET;
    inline constexpr SocketHandle kInvalidSocket = INVALID_SOCKET;
#else
    //  a socket is a file descriptor, and those count up from 0. Normally 0 is standard input, 1 is standard output and 2 is standard error.
    using SocketHandle = int;
    inline constexpr SocketHandle kInvalidSocket = -1;
#endif

    // Starts the network library when created and stops it when destroyed.
    // Create one in main() before using any socket.
    class NetworkInit
    {
    public:
        // Throws std::runtime_error if startup fails.
        NetworkInit();
        ~NetworkInit();

        // No copies: a copy would call WSACleanup a second time and
        // turn Winsock off while the first object still needs it.
        NetworkInit(const NetworkInit &) = delete;
        NetworkInit &operator=(const NetworkInit &) = delete;
    };

    // Closes a socket. Does nothing if the handle is kInvalidSocket.
    void closeSocket(SocketHandle socket) noexcept;

    // Returns the error code of the last failed socket call on this thread.
    // Each thread has its own last error, so call this on the thread that failed.
    // To tell another thread, save the number and send it.
    [[nodiscard]] int lastSocketError() noexcept;

    // Turns an error code into readable text.
    [[nodiscard]] std::string socketErrorMessage(int error);

    // True if the error means "nothing to do right now, try again later".
    [[nodiscard]] bool isWouldBlock(int error) noexcept;

    // Makes calls on this socket return at once instead of waiting.
    // Returns false on failure; the caller can then ask lastSocketError() why.
    [[nodiscard]] bool setNonBlocking(SocketHandle socket) noexcept;

    // Lets a server restart on the same port at once.
    // Returns false on failure; the caller can then ask lastSocketError() why.
    [[nodiscard]] bool allowPortReuse(SocketHandle socket) noexcept;

    // What: the flags we pass to every send() call.
    // Why: on Linux, sending to a peer that already closed can kill the whole
    // program. MSG_NOSIGNAL turns that into a normal error we can handle.
    // Windows never does this and has no such flag, so it is 0 there.
#ifdef _WIN32
    inline constexpr int kSendFlags{};
#else
    inline constexpr int kSendFlags = MSG_NOSIGNAL;
#endif

} // namespace peerlink::platform

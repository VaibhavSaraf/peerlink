#include "peerlink/platform.hpp"
#include <stdexcept>
#include <cerrno>
#include <system_error> // to change numeric errors to readable error

#ifndef _WIN32
#include <fcntl.h>  // to control file descriptor flags
#include <unistd.h> // close()
#endif

/*
Both Unix (Linux, macOS, BSD) and Windows implement the Berkeley Sockets API

The primary difference is that Windows requires explicit initialization and teardown of its networking DLL (Ws2_32.dll) via WSAStartup() and WSACleanup(), whereas Unix builds sockets directly into the kernel with no startup call required.

Aspect,"Unix / POSIX (Linux, macOS)",Windows (Winsock 2)
Headers,"<sys/socket.h>, <netinet/in.h>, <arpa/inet.h>, <netdb.h>, <unistd.h>","<winsock2.h>, <ws2tcpip.h>"
Linker Library,Standard C library (none extra),Ws2_32.lib (-lws2_32 on MinGW)
Subsystem Init / Cleanup,None required,WSAStartup() / WSACleanup()
Socket Type,int (file descriptor),"SOCKET (UINT_PTR, unsigned 64-bit on x64)"
Invalid Sentinel,-1,INVALID_SOCKET (~0)
Close Function,close(fd),closesocket(sock)
Error Retrieval,errno (<cerrno>),WSAGetLastError()
*/

namespace peerlink::platform
{

    // Windows: each program must start Winsock (WSAStartup) before using sockets
    // and stop it (WSACleanup) at the end. Unix has sockets in the kernel, so
    // there is nothing to do and both functions are empty.
    NetworkInit::NetworkInit()
    {
#ifdef _WIN32
        WSADATA wsa_data{};
        // Request Winsock version 2.2
        if (int err = ::WSAStartup(MAKEWORD(2, 2), &wsa_data); err != 0)
        {
            throw std::runtime_error("WSAStartup failed with error: " + std::to_string(err));
        }
#endif
    }

    // Runs by itself when main() ends, so nobody can forget the cleanup.
    NetworkInit::~NetworkInit()
    {
#ifdef _WIN32
        ::WSACleanup();
#endif
    }

    // Ignore the result: the caller can't fix a failed close.
    // Never retry on Linux: the descriptor may already be reused.
    void closeSocket(SocketHandle socket) noexcept
    {
        if (socket == kInvalidSocket)
        {
            return;
        }

#ifdef _WIN32
        ::closesocket(socket);
#else
        ::close(socket);
#endif
    }

    // Linux stores the last error in errno; Winsock keeps its own.
    // Call this right after a failure: later calls can overwrite it.
    int lastSocketError() noexcept
    {
#ifdef _WIN32
        return ::WSAGetLastError();
#else
        return errno; // last error
#endif
    }

    // Example: 9 becomes "Bad file descriptor" on Linux.
    // system_category knows the codes of the system we run on, also Winsock ones.
    std::string socketErrorMessage(int error)
    {
        return std::system_category().message(error);
    }

    // "Would block" is not a real failure: there is just no data yet, or no room
    // to send. Keep the connection and try again later.
    bool isWouldBlock(int error) noexcept
    {
#ifdef _WIN32
        return error == WSAEWOULDBLOCK;
#else
        // Two names for the same thing. POSIX allows them to be different numbers.
        return error == EAGAIN || error == EWOULDBLOCK;
#endif
    }

    // A normal socket waits until it has something to do. After this call it
    // returns at once, so one thread can look after many connections.
    bool setNonBlocking(SocketHandle socket) noexcept
    {
#ifdef _WIN32
        u_long mode = 1; // non blocking on;
        return ::ioctlsocket(socket, FIONBIO, &mode) == 0;
#else
        // Flags are on/off settings, all stored in one int. Read them first.
        int flags = ::fcntl(socket, F_GETFL); // get status flag
        if (flags == -1)
            return false;

        // Write them back with O_NONBLOCK added. The | keeps the old ones on.
        return ::fcntl(socket, F_SETFL, flags | O_NONBLOCK) != -1;

#endif
    }

    // What: lets a server use a port again right after it was stopped.
    // Why: Linux can keep the old port busy for about a minute, and bind() then
    // fails with "Address already in use".
    bool allowPortReuse([[maybe_unused]] SocketHandle socket) noexcept
    {
#ifdef _WIN32
        // Do nothing, on purpose. Windows can restart without this, and there
        // SO_REUSEADDR would let another program take our port.
        return true;
#else
        int opt = 1; // 1 = on, 0 = off

        // SOL_SOCKET: the option belongs to the socket itself, not to TCP or IP.
        // We pass the size because options can have different types.
        return ::setsockopt(socket, SOL_SOCKET, SO_REUSEADDR, &opt, static_cast<socklen_t>(sizeof(opt))) == 0;
#endif
    }

} // namespace peerlink::platform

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

    std::string socketErrorMessage(int error)
    {
        return std::system_category().message(error);
    }

    bool isWouldBlock(int error) noexcept
    {
#ifdef _WIN32
        return error == WSAEWOULDBLOCK;
#else
        return error == EAGAIN || error == EWOULDBLOCK;
#endif
    }

    bool setNonBlocking(SocketHandle socket) noexcept
    {
#ifdef _WIN32
        u_long mode = 1; // non blocking on;
        return ::ioctlsocket(socket, FIONBIO, &mode) == 0;
#else
        int flags = ::fcntl(socket, F_GETFL); // get status flag
        if (flags == -1)
            return false;
        return ::fcntl(socket, F_SETFL, flags | O_NONBLOCK) != -1;

#endif
    }

} // namespace peerlink::platform

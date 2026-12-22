# peerlink

Cross-platform peer-to-peer TCP messaging in C++20, using Winsock on Windows
and POSIX sockets on Linux. Each app is both a TCP client and a server.

**Status:** step 3 of 8 (one server, one client echo) is next.

## Build

Needs CMake 3.22+ and a C++20 compiler (g++ 11.4 or Visual Studio 2022).

```
cmake -S . -B build
cmake --build build
```

Run it with `./build/peerlink` on Linux or `build\Debug\peerlink.exe` on Windows.

## Planned commands

| Command | What it does |
| --- | --- |
| `connect <ip> <port>` | Connect to another peer |
| `send <peer> <text>` | Send a message |
| `list` | Show connected peers |
| `quit` | Close everything and exit |

## Layers

```
Platform > Socket > Framing > Connection > Peer > main
```

Each layer uses only the layers to its left. Only Platform may contain
`#ifdef _WIN32`.

One `std::jthread` runs the `poll()` loop (`WSAPoll` on Windows). The main
thread reads commands and passes them over through a mutex-protected queue.

## Steps

- [x] 1. Platform layer
- [x] 2. Move-only RAII Socket class
- [ ] 3. One server, one client echo
- [ ] 4. Framing with a 4-byte length
- [ ] 5. `poll()` loop, many connections
- [ ] 6. Peer: client and server in one app
- [ ] 7. Disconnects, heartbeats, timeouts, clean shutdown
- [ ] 8. Tests and sanitizers

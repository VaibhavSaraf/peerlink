# peerlink

Cross-platform peer-to-peer TCP messaging in C++20, using Winsock on Windows
and POSIX sockets on Linux. Each app is both a TCP client and a server.

**Status:** steps 1 to 3 of 8 are done. For now, the app is a simple echo test:
the client sends a text, and the server sends the same text back.

## Build

You need Git, CMake 3.22 or newer, and a C++20 compiler.

### Linux

On Ubuntu 22.04, install the tools with:

```
sudo apt install git cmake g++
```

Then get the code and build it:

```
git clone https://github.com/VaibhavSaraf/peerlink.git
cd peerlink
cmake -S . -B build
cmake --build build
```

The program is `build/peerlink`.

### Windows

Install Git, CMake and Visual Studio 2022 with the "Desktop development with
C++" workload. Then run this in PowerShell:

```
git clone https://github.com/VaibhavSaraf/peerlink.git
cd peerlink
cmake -S . -B build
cmake --build build --config Debug
```

The program is `build\Debug\peerlink.exe`.

After you change the code, only run the last command (`cmake --build ...`) again.

## Run

Open two terminals in the project folder. Start the server first.

On Linux:

```
./build/peerlink server 5000
./build/peerlink client 127.0.0.1 5000 "hello peer"
```

On Windows:

```
.\build\Debug\peerlink.exe server 5000
.\build\Debug\peerlink.exe client 127.0.0.1 5000 "hello peer"
```

The client prints `reply: hello peer`. The server handles one client and then
exits. It only accepts connections from the same computer.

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
- [x] 3. One server, one client echo
- [ ] 4. Framing with a 4-byte length
- [ ] 5. `poll()` loop, many connections
- [ ] 6. Peer: client and server in one app
- [ ] 7. Disconnects, heartbeats, timeouts, clean shutdown
- [ ] 8. Tests and sanitizers

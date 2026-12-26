# Proto-Engine

A small 2D multiplayer game engine written in C++17 with SDL3 and ZeroMQ. A multithreaded server runs the physics, events, and game state. Each client sends its input to the server and draws the world it gets back.

<!-- put gif here --><img width="800" height="452" alt="proto gameplay gif" src="https://github.com/user-attachments/assets/d989bc5f-3b09-471d-8c0d-e51c51f97570" />


## Background

This is my rewrite of an engine I first built with two classmates as a semester project for a game engine course at NC State.
Teammates: Ryan Topol, Alexander Ternstroem

## Features

- **Client-server multiplayer:** each player gets a dedicated server thread and ZeroMQ connection. The server owns the game state.
- **Event system:** objects subscribe handlers to named events. Events are timestamped and processed in time order from a priority queue.
- **Collision detection:** a quadtree narrows down which objects need to be checked. Collision enter and exit are raised as events.
- **Player physics:** gravity, jumping, floor detection, and swept collision response.
- **Property-based objects:** game objects are sets of properties (position, velocity, sprite, and so on), stored in a custom pool allocator.
- **Input manager:** supports simple, holdable, and multi-key chord bindings.
- **Timelines:** adjustable game time with scaling and pausing.
- **Sprite animation:** frame-based animation driven by events.

## How it works

```mermaid
flowchart LR
    C[Client: input and rendering] -- input events --> W[Client worker thread]
    W -- positions and sprites --> C
    W -- queues input --> E[Event manager]
    P[Physics thread] -- physics and collision events --> E
    T[Event thread] -- runs handlers --> E
    E -- updates --> S[Game object properties]
    P -- reads --> S
    W -- reads --> S
```

1. A client connects to port 5555. The server creates a player and assigns it a port of its own, counting up from 5556.
2. The client sends its input as events and gets back everything it needs to draw the frame.
3. The physics and event threads each run on a 2 ms interval.
4. When a player leaves or times out, a cleanup thread removes the player's objects and events.

## Building

You need a C++17 compiler, CMake 3.10 or newer, pkg-config, and these libraries:

- [SDL3](https://github.com/libsdl-org/SDL)
- [SDL3_image](https://github.com/libsdl-org/SDL_image)
- [libzmq](https://github.com/zeromq/libzmq)
- [cppzmq](https://github.com/zeromq/cppzmq)

### Windows (Visual Studio 2022 and vcpkg)

`pkg-config` must be on your PATH, for example from MSYS2.

```powershell
vcpkg install sdl3 "sdl3-image[png]" cppzmq --triplet x64-windows
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="<path to vcpkg>/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Debug
```

### Linux (GCC)

Install the four libraries, then:

```bash
cmake -S . -B build
cmake --build build
```

## Running

Run both programs from the repository root so the client can find the `media` folder. Start the server first, then one client per player, each in its own terminal. The client connects to `localhost`, so everything runs on one machine for now.

**Windows**

```powershell
.\build\Debug\server.exe
.\build\Debug\client.exe
```

**Linux**

```bash
./build/server
./build/client
```

### Controls

| Key | Action |
| --- | --- |
| A | Move left |
| D | Move right |
| W | Jump |

## Project layout

| Files (in `src/`) | Purpose |
| --- | --- |
| `server.cpp` | Server threads, event handlers, and level setup |
| `client.cpp` | Window, input, networking, and rendering |
| `EventManager`, `Event` | Event queue and subscriptions |
| `physics` | Quadtree and collision detection |
| `properties` | Game object properties |
| `CustomAllocator` | Pool allocator |
| `InputManager` | Key and chord bindings |
| `timeline` | Game time |
| `SpriteMap` | Sprite sheet definitions |

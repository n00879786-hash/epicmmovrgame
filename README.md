# EpicMMO VR

A compiled C++20 MMO RPG prototype with a dedicated authoritative server, a
multiplayer SFML client, OpenXR runtime detection, and stereo/VR presentation
mode. The project has no proprietary engine assets or paid SDK requirements.

## Features

- Dedicated TCP server with player connections, chat, movement, combat, XP,
  leveling, gold, NPC respawning, and periodic world snapshots
- SFML 2.6 multiplayer client with WASD movement, combat, chat, and shared
  world rendering
- Stereo presentation mode for an HMD-compatible window
- OpenXR SDK detection when compiled with `libopenxr-dev`
- CMake/Ninja build, unit tests, Linux release packaging, and GitHub Actions

## Build

Ubuntu/Debian:

```bash
sudo apt-get install cmake ninja-build libsfml-dev libopenxr-dev
./scripts/build_release.sh
```

The package is written to `release/`.

## Run

Start the server:

```bash
./build/epicmmovr_server 7777
```

Start one or more clients:

```bash
./build/epicmmovr_client --host 127.0.0.1 --port 7777 --name Hero
./build/epicmmovr_client --host 127.0.0.1 --port 7777 --name Mage --vr
```

Controls:

| Key | Action |
| --- | --- |
| WASD / arrows | Move |
| Space | Attack nearest enemy within range |
| Enter | Send chat |
| Escape | Quit |

Use `--vr` for a 1920x1080 stereo window. OpenXR is detected automatically; a
native OpenXR compositor swapchain requires platform graphics bindings and is
part of the integration surface for an HMD-specific build.

## Releases

Pushing a `v*` tag starts the GitHub Actions Linux release workflow and creates
a downloadable `.tar.gz` artifact.

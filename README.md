# WinMoBubbles

A copy of one of the best games for the Windows Mobile platform in match-3 style — Crazy Bubbles from Pocket Mind company.

![](CRAZY_BUBBLES_v1.2.gif)

## Build Status

| Build Platform   | Status                                                                                                                                                                            |
| ---------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| MSVC 2022 x64    | [![Windows Build](https://github.com/patapenka-alexey/winmo_bubbles/actions/workflows/windows-build.yml/badge.svg)](https://github.com/patapenka-alexey/winmo_bubbles/actions/workflows/windows-build.yml) |
| Linux x64        | [![Linux Build](https://github.com/patapenka-alexey/winmo_bubbles/actions/workflows/linux-build.yml/badge.svg)](https://github.com/patapenka-alexey/winmo_bubbles/actions/workflows/linux-build.yml)       |

## Dependencies

- CMake 3.16+
- **Windows:** WiX Toolset 3.11

## Build

```bash
mkdir build && cd build
cmake ..                                         # Linux
cmake .. -G "Visual Studio 17 2022"              # Windows
cmake --build . --config Release --parallel
```

### Packaging

```bash
cmake --build . --config Release --parallel --target installer-unix-ALL  # Linux (.zip)
cmake --build . --config Release --parallel --target installer-win-ALL   # Windows (.msi)
```

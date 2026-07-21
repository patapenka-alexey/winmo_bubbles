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
- **Windows:** WiX Toolset 3.11+

## Build

```bash
mkdir build && cd build
cmake ..                                     # Linux
cmake .. -G "Visual Studio 17 2022"          # Windows
cmake --build . --config Release --parallel
```

### Packaging

> **Note:** Add `-DBUILD_INSTALLER_OPTION=ON` to the `cmake ..` configure step to enable the `installer` target.

```bash
cmake --build . --config Release --parallel --target installer
```

### Local VSCode setup

Configure build options and Android toolchain paths in `.vscode/settings.json`:

```json
{
    "build": {
        "type": "Debug",
        "docs": "OFF",
        "installer": "ON"
    },
    "android": {
        "ndk": "/path/to/android-ndk-r27d/",
        "sdk": "/path/to/Sdk",
        "abi": "arm64-v8a",
        "javaHome": "/path/to/jdk"
    }
}
```

| Setting | Description |
|---|---|
| `build.type` | CMake build type: `Debug`, `Release`, or `RelWithDebInfo` |
| `build.docs` | Enable/disable Doxygen docs: `ON` or `OFF` |
| `build.installer` | Enable/disable installer target: `ON` or `OFF` |
| `android.ndk` | Path to Android NDK (contains `build/cmake/android.toolchain.cmake`) |
| `android.sdk` | Path to Android SDK (sets `ANDROID_SDK_ROOT` for Gradle) |
| `android.abi` | Target ABI: `arm64-v8a`, `armeabi-v7a`, or `x86_64` |
| `android.javaHome` | Path to JDK 17+ (sets `JAVA_HOME` for Gradle) |

Settings are referenced in `.vscode/tasks.json` via `${config:...}` variables. Run the **APK (Android)** task (`Ctrl+Shift+B`) to build the full Android APK.

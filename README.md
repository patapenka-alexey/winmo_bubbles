# WinMoBubbles

A copy of one of the best games for the Windows Mobile platform in match-3 style — Crazy Bubbles from Pocket Mind company.

![](CRAZY_BUBBLES_v1.2.gif)

## Build Status

| Build Platform    | Status                                                                                                                                                                            |
| ---------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| MSVC 2022 x64     | [![Windows Build](https://github.com/patapenka-alexey/winmo_bubbles/actions/workflows/windows-build.yml/badge.svg)](https://github.com/patapenka-alexey/winmo_bubbles/actions/workflows/windows-build.yml) |
| Linux x64         | [![Linux Build](https://github.com/patapenka-alexey/winmo_bubbles/actions/workflows/linux-build.yml/badge.svg)](https://github.com/patapenka-alexey/winmo_bubbles/actions/workflows/linux-build.yml)       |
| Android arm64-v8a | [![Android Build](https://github.com/patapenka-alexey/winmo_bubbles/actions/workflows/android-build.yml/badge.svg)](https://github.com/patapenka-alexey/winmo_bubbles/actions/workflows/android-build.yml) |

## Dependencies

- CMake 3.16+
- **Windows:** WiX Toolset 3.11+

## Build with VS Code

Press **`Ctrl+Shift+B`** and pick a task:

| Task | Description |
|------|-------------|
| **Configure CMake** | Run this first — sets up the build system |
| **Configure CMake (Android)** | Sets up the Android NDK build |
| **Build** | Compile the project (lets you pick a target) |
| **Build (Android)** | Build the native library |
| **Installer** | Build an installer package |
| **APK (Android)** | Build the full Android APK |
| **Run** | Launch the compiled executable |
| **Clean Build** | Remove build artifacts |

Configure paths and build options in `.vscode/settings.json` (see [VS Code settings](#local-vscode-setup)).

## Build from Terminal

```bash
mkdir build && cd build
cmake ..                                     # Linux
cmake .. -G "Visual Studio 17 2022"          # Windows
cmake --build . --config Release --parallel
```

### Android

```bash
mkdir -p build/android/arm64-v8a && cd build/android/arm64-v8a
cmake ../../.. \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE=/path/to/android-ndk-r27d/build/cmake/android.toolchain.cmake \
    -DANDROID_ABI=arm64-v8a \
    -DANDROID_PLATFORM=android-21 \
    -DANDROID_STL=c++_shared \
    -DANDROID=TRUE
cmake --build . --target game --config Release --parallel
cmake --build . --target APK --config Release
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

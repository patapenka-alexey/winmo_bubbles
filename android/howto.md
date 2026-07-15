# WinMoBubbles Android Port

## Build Requirements

- Android NDK r27+ (or compatible)
- Android SDK with platform 34 and build-tools 34.0.0
- Java 17+
- CMake 3.16+

## Build

### From command line (via CMake + NDK)

```bash
# Configure with NDK toolchain
cmake -S . -B build/android/arm64-v8a \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE=$ANDROID_HOME/ndk/27.0.12077973/build/cmake/android.toolchain.cmake \
    -DANDROID_ABI=arm64-v8a \
    -DANDROID_PLATFORM=android-21 \
    -DANDROID_STL=c++_shared \
    -DBUILD_INSTALLER_OPTION=ON \
    -DBUILD_DOC_OPTION=OFF

# Build native library
cmake --build build/android/arm64-v8a --target game --parallel
```

### From Gradle (produces APK)

Create `android/android-project/local.properties`:

```ini
sdk.dir=/path/to/Sdk
```

Or set `ANDROID_SDK_ROOT` environment variable.

```bash
cd android/android-project
JAVA_HOME=/path/to/jdk ./gradlew assembleRelease
```

The APK will be at `android/android-project/app/build/outputs/apk/release/app-release.apk`.

### Via cmake installer target (requires JAVA_HOME + ANDROID_SDK_ROOT)

```bash
cmake -S . -B build/android/arm64-v8a \
    ... \
    -DBUILD_INSTALLER_OPTION=ON \
    -DJAVA_HOME=/path/to/jdk \
    -DANDROID_SDK_ROOT=/path/to/Sdk

cmake --build build/android/arm64-v8a --target installer --parallel
# → build/android/arm64-v8a/installer/output/apk/WinMoBubbles-<version>-<abi>.apk
```

## GitHub CI

`.github/workflows/android-build.yml` builds the APK on each push/PR and uploads it as an artifact, and to GitHub Releases on tag pushes.

---

## Resolved Issues

### SDL2 2.0.16 + NDK r27 incompatibilities

SDL2 2.0.16 uses two features that are incompatible with NDK r27+:

| Issue | Symptoms | Fix |
|---|---|---|
| `-Werror=declaration-after-statement` | SDL2 C files fail with C99 declaration errors | `target_compile_options(SDL2/SDL2-static PRIVATE -Wno-error=declaration-after-statement)` in `CMakeLists.txt` |
| `ALooper_pollAll` obsoleted | Hard compile error via `__BIONIC_AVAILABILITY` | `thirdparty/sdl2_android_compat.h` force-included via `-include`; includes `<android/versioning.h>` first (triggers `#pragma once`), then nullifies `__REMOVED_IN` so SDL2's `ALooper_pollAll` call compiles |

SDL2 is a git submodule (`thirdparty/SDL2-2.0.16`) — no submodule files are modified.

### File I/O on Android

Android APK assets are read-only. The game writes `settings.ini` and `field.dat` at runtime.

**Fix** (`utils/file_operations.cxx`):
- **Reads**: try `SDL_GetPrefPath` writable directory first (for previously saved files), fall back to APK assets
- **Writes**: redirect to `SDL_GetPrefPath` writable directory using only the filename (subdirectories like `data/config/` don't exist under the pref path)
- `./` prefix is stripped before constructing paths

### App restart after exit

The static flag `already_exist` in `engine/engine.cxx` was never reset on engine destruction, preventing `create_engine()` on subsequent `nativeRunMain()` calls.

**Fix**: added `already_exist = false;` in `destroy_engine()`.

### Back button minimizes instead of exiting

On Android, the system back button is handled by the OS (minimizes the app) unless SDL traps it.

**Fix** (`engine/engine.cxx:initialize()`): added `SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1")` so the back button reaches the game as `escape_released`, which triggers the exit path.

### Touch coordinates offset from rendered buttons

The game's touch detection used screen fractions (0.0–1.0) that assumed identity scale transform. On modern phones with different aspect ratios, the `engine->scale` transform squishes the NDC rendering, moving buttons to different pixel positions than where touch was detected.

**Fix** (`engine/engine.cxx:is_mouse_clicked_in_coord`): converts touch pixel → NDC → applies inverse scale → compares with NDC values from the vertex buffer, matching exactly where buttons are rendered. Callers now pass the vertex buffer's NDC coordinates directly (`select_mode_state.cxx`).

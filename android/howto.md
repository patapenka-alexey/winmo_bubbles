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

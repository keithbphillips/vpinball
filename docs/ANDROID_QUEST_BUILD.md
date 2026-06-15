# Building the Quest 3 VR APK

This branch (`quest-port`) is a fork of [Visual Pinball X](https://github.com/vpinball/vpinball)
with the standalone Android build adapted for **Meta Quest 3 VR**. This guide is the
zero-guesswork path from a fresh clone to an APK running on a headset.

> The build does **not** include any community tables or PinMAME ROMs — those are
> gitignored and must be supplied by the user at runtime. Nothing here is required
> to build or launch the app; the bundled `src/assets/exampleTable.vpx` ships in the APK.

## Prerequisites

| Tool            | Version                              | Notes                                            |
| --------------- | ------------------------------------ | ------------------------------------------------ |
| Android SDK     | API 35 (`compileSdk`/`targetSdk`)    | `minSdk` is 30                                   |
| Android NDK     | **28.2.13676358** (pinned)           | Must match `ndkVersion` in `app/build.gradle.kts`|
| JDK             | 17 (Temurin recommended)             | Required by the Gradle/AGP toolchain             |
| CMake + Ninja   | 3.x                                  | Used by both phases                              |
| bison           | any recent                           | Needed by the Wine VBScript parser              |
| Host            | Linux x64 or macOS                   | CI builds on `ubuntu-24.04`                      |

Install the SDK/NDK however you like (Android Studio SDK Manager or `sdkmanager`),
e.g.:

```bash
sdkmanager "platforms;android-35" "ndk;28.2.13676358" "cmake;3.22.1"
# Debian/Ubuntu:
sudo apt install bison
```

## Environment

```bash
export ANDROID_HOME=$HOME/Android                       # your SDK location
export ANDROID_NDK_HOME=$ANDROID_HOME/ndk/28.2.13676358
export ANDROID_NDK=$ANDROID_NDK_HOME
export BUILD_TYPE=Release
export PATH=$PATH:$ANDROID_HOME/platform-tools          # for adb
```

## Three-phase build

All commands run from the repository root unless noted. This mirrors
`.github/workflows/vpinball-mobile.yml` (the `build-android` job).

### Phase 1 — external dependencies (~30+ min, needs network)

Builds SDL3, bgfx, PinMAME, OpenXR, FFmpeg, libdmdutil, etc. from source. Sources are
SHA-pinned in `platforms/config.sh`. Outputs land in `external/` and `third-party/`
(both gitignored — they are build artifacts).

```bash
BUILD_TYPE=Release ./platforms/android-arm64-v8a/external.sh
```

A `cache.txt` per dependency lets reruns skip unchanged libraries.

### Phase 2 — build `libvpinball.so`

```bash
cp make/CMakeLists_bgfx_lib.txt CMakeLists.txt
cmake -DPLATFORM=android -DARCH=arm64-v8a -DCMAKE_BUILD_TYPE=Release -B build/android-arm64-v8a
cmake --build build/android-arm64-v8a -- -j$(nproc)
```

### Phase 3 — assemble the APK

```bash
cd standalone/android
./gradlew assembleDebug
```

The debug APK is written to:

```
standalone/android/app/build/outputs/apk/debug/
```

A **debug** build needs no signing keystore (Gradle uses the auto-generated debug key).
A **release** build (`assembleRelease`/`bundleRelease`) expects `app/vpinball.jks` with
`ANDROID_KEYSTORE_PASSWORD`, `ANDROID_KEY_ALIAS`, and `ANDROID_KEY_PASSWORD` set — see the
fork branch of the CI workflow for an example of generating a self-signed keystore.

## Install and run on Quest 3

```bash
adb connect <quest-ip>:5555        # or USB
adb install -r standalone/android/app/build/outputs/apk/debug/VPinball_BGFX-*-debug.apk
adb logcat | grep -i VPinball      # logs
```

The app launches as a 2D panel (table list); selecting a table relaunches into
`VPinballVRActivity` for immersive VR play and back to `VPinballActivity` on exit
(see `VPinballManager.relaunch()`).

### Optional: Meta experimental extensions

Some Quest features require experimental mode (resets on headset reboot):

```bash
adb shell setprop debug.oculus.experimentalEnabled 1
adb logcat | grep "Meta OpenXR"    # extension support status
```

## Notes / gotchas

- **NDK must match.** All three phases must use NDK `28.2.13676358`; a mismatch between
  the NDK that built `external/`/`libvpinball.so` and the one Gradle uses will cause
  link/load failures on device.
- **Same `BUILD_TYPE` everywhere.** Don't mix Release external deps with a Debug
  `libvpinball.so`.
- **Tables and ROMs** are user-supplied. Copy `.vpx` tables (and PinMAME ROM zips for
  ROM-based tables) to the app's storage paths on the device.

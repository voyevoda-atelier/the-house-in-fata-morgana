# Android

Building the app and where it looks for the game. The build is the one of the
Fate port; its
[Android page](https://github.com/voyevoda-atelier/fate-stay-night-hollow-ataraxia/blob/main/docs/port/android.md)
has more detail on each step.

## Building

The steps below are written for macOS (Apple silicon). The `fata` flavor was
built with them from a fresh clone of this repository on 15 December 2026:
exit code 0, about one minute, with all 108 vcpkg packages already in the
binary cache.

1. **Tools**: JDK 17 (Gradle must run with it: `JAVA_HOME`), bison 3.8 or
   later on `PATH` before any older one (macOS's own is 2.3), ninja, yasm,
   python3, git, and a host C/C++ compiler (vcpkg builds a few tools for the
   computer itself).
2. **Android SDK** (command-line tools are enough):

   ```bash
   sdkmanager "platforms;android-34" "ndk;28.0.13004108" "cmake;3.31.1" \
       "build-tools;34.0.0" "platform-tools"
   ```

   `app/build.gradle` asks for exactly CMake 3.31.1 and NDK 28.0.13004108.
   Put the SDK's `cmake/3.31.1/bin` and `platform-tools` on `PATH`.
3. **vcpkg** at the commit this port was built with:

   ```bash
   git clone https://github.com/microsoft/vcpkg.git
   git -C vcpkg checkout 7cc5ff8668babd02224d51af40d32f5e0b07868c
   ./vcpkg/bootstrap-vcpkg.sh
   ```

   Set `VCPKG_ROOT` to that folder and put it on `PATH`.
4. **Environment**: `JAVA_HOME`, `ANDROID_HOME` (and `ANDROID_SDK_ROOT`),
   `ANDROID_NDK` (and `ANDROID_NDK_HOME`), `VCPKG_ROOT`. On macOS with
   Homebrew, `source tools/port/android/android-env.sh` from the repository
   root sets them (set `VCPKG_ROOT` and any path that differs first).
5. **Build**:

   ```bash
   ./platforms/android/gradlew -p ./platforms/android --console=plain \
     -Pkrkr2.androidAbis=arm64-v8a assembleFataDebug
   ```

- APK: `platforms/android/out/android/app/outputs/apk/fata/debug/krkr2-fata-1.5.0-arm64-v8a.apk`.
- The first build has vcpkg build about a hundred libraries; it keeps them in
  its binary cache, so the next builds are much shorter.
- Always check Gradle's exit code; piping its output into another command can
  hide a failure.
- Keep using the same signing key (for debug builds,
  `~/.android/debug.keystore`): an APK signed with another key cannot update
  the installed app, and uninstalling it deletes the app's private data.
- The flavors of the earlier ports are still in the code
  (`assembleFsnDebug`, `assembleFhaDebug`, `assembleMarcoDebug`); they are
  documented in their repositories.

## The flavor

| Flavor | Gradle task | Application id | App name | Data folder |
|---|---|---|---|---|
| `fata` | `assembleFataDebug` | `org.github.krkr2.fata` | The House in Fata Morgana | `FataMorgana/` |

Its resources live in `platforms/android/app/res-fata/` (name, permission
text, launcher icon). The native library is the same for every flavor; it
picks the data folder and the start-up options from the package name. Options
set for `fata` only: `-language`, `-ovr`, `-subwindow=overlay`,
`-shellurl=browser` (see [engine changes](engine-changes.md#a-fata-flavor-data-folder-language-no-steam)).

## Where the app looks for the game

1. `game/data.xp3` in the app's own folder,
   `Android/data/org.github.krkr2.fata/files/game/` (no permission needed;
   files pushed there with `adb` must be made readable with
   `chmod -R a+rwX`).
2. `/sdcard/FataMorgana/data.xp3`. The app then asks for access to all files
   on first start; grant it on the system screen, and the app restarts and
   starts the game. This is the way the
   [getting-started guide](getting-started.md) describes.
3. Otherwise the engine's file browser opens.

`language.txt` and `Override2.tjs` are read from the same folder as
`data.xp3`. The game's saves go to `mangagamer/the house in fata morgana/`
inside that folder (see [the game page](games/the-house-in-fata-morgana.md#saves)).

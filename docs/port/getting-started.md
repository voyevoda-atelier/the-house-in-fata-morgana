# Getting started

How to go from this repository and your own copy of The House in Fata
Morgana to the game running on an Android phone.

There is no ready-made APK: you build the app yourself, once. The app needs an
arm64 device (`arm64-v8a`) with Android 10 or later (`minSdk` 29). The build
steps are written for macOS (Apple silicon).

## What you need

- An Android phone (arm64, Android 10 or later) with about 1 GB free for the
  game files.
- A computer to build the app and prepare the files, with `adb` (Android
  platform tools) and a USB cable.
- Your own copy of the **Steam edition** of the game, installed on a PC
  ([Steam page](https://store.steampowered.com/app/303310/)). This project
  provides no game file and does not say where to get one. The port was made
  with Steam build 26637318.

## 1. Build the app

Follow [Android: building](android.md#building). In short, from a clone of
this repository, with JDK 17, bison 3.8 or later, CMake 3.31.1 and vcpkg set
up:

```bash
source tools/port/android/android-env.sh   # macOS with Homebrew; see android.md otherwise
./platforms/android/gradlew -p ./platforms/android --console=plain \
  -Pkrkr2.androidAbis=arm64-v8a assembleFataDebug
```

The first build has vcpkg build about a hundred libraries and takes long.
The APK is
`platforms/android/out/android/app/outputs/apk/fata/debug/krkr2-fata-1.5.0-arm64-v8a.apk`.

## 2. Install it

Enable USB debugging on the phone, connect it, then:

```bash
adb install -r platforms/android/out/android/app/outputs/apk/fata/debug/krkr2-fata-1.5.0-arm64-v8a.apk
```

The app is called "The House in Fata Morgana".

## 3. Prepare the game folder on the computer

In one folder:

- from the game's folder on the PC: `data.xp3`, the eight language archives
  `data_en.xp3`, `data_fr.xp3`, `data_it.xp3`, `data_jp.xp3`, `data_ko.xp3`,
  `data_pt-br.xp3`, `data_ru.xp3`, `data_zh.xp3`, and the whole `fonts/`
  folder (26 files);
- `Override2.tjs` from this repository (`tools/port/fata/Override2.tjs`), as
  it is: the touch-screen fix
  ([what it does](games/the-house-in-fata-morgana.md#the-touch-screen-fix-override2tjs));
- optionally `language.txt`, see step 5.

That is 36 files, about 0.9 GB. Not needed: `fata.exe`, `fata.cf`,
`plugin/`, `steam_api.dll` (the app never runs or reads them). Your original
files are not modified. Copy all eight language archives.

## 4. Copy it to the phone

The app looks for `/sdcard/FataMorgana/data.xp3`:

```bash
adb shell mkdir -p /sdcard/FataMorgana
adb push <your folder>/. /sdcard/FataMorgana/
```

Check that the sizes on the phone match (`adb shell ls -l /sdcard/FataMorgana`).

## 5. First start and language

Open the app. It asks for access to all files: grant it on the system screen
that opens; the app restarts and starts the game. Grant it yourself on the
phone, not with a script.

The game picks its language when it starts: on Windows the language comes
from Steam. Here it follows the phone's (or the app's) language when the game has it
(Japanese, French, Italian, Korean, Portuguese, Russian, Chinese), English
otherwise. To choose another one, put a file `language.txt` next to
`data.xp3` whose first line is one of `en`, `fr`, `jp`, `it`, `ko`, `pt-br`,
`ru`, `zh` (a plain text file; a UTF-8 byte order mark is ignored), and
restart the app.

Saves are kept per language: after a change of language, the saves made in
the other language are no longer listed. They are still on the phone and
come back when you choose that language again.

## 6. Playing with your fingers

- A tap advances the text.
- The quick menus slide in when the pointer enters their area (the command
  menu at the bottom right). With a finger, **the first tap in that area only
  shows the menu**; tap again to use a button.
- The backlog does not close with a tap (as with a left click on Windows):
  use the phone's Back gesture or button.
- The yes/no boxes are shown over the game, enlarged so that their buttons
  are easy to touch.

## 7. Saves

Saves are written to `/sdcard/FataMorgana/mangagamer/the house in fata morgana/`
(file names `housedata_<language>_…`). With Japanese text the game's scripts
choose another folder, under `/sdcard/FataMorgana/novectacle/`. To keep your saves, copy the
folder (`adb pull "/sdcard/FataMorgana/mangagamer"`). Make a copy before
reinstalling or updating the app with an APK signed by another key (that
requires uninstalling the app).

## Troubleshooting

The rows below follow from how the game and the app are built.

| What you see | What to check |
|---|---|
| The engine's file browser opens instead of the game | `data.xp3` is not in `/sdcard/FataMorgana/`, or file access was not granted (system settings, the app, "All files access"). |
| The game stops with an error at start-up | An archive is missing or incomplete (compare sizes), or `language.txt` names a language whose archive is not there. |
| Text in bold, or in a fallback font | The `fonts/` folder is missing or incomplete. |
| Tapping at the bottom right hides the text, or the screen goes dark after a few taps | `Override2.tjs` is missing from `/sdcard/FataMorgana/`. |
| Text in the wrong language | Put a `language.txt` next to `data.xp3` (step 5). |
| Earlier saves are gone | They were made in another language: switch back with `language.txt`. |
| No achievements, no Steam Cloud | Expected: Steam features are not available on Android. |
| The phone gets too warm | Lower the frame rate: put a file named `Kirikiroid2Preference.xml` next to `data.xp3` (below) and restart the app. |

```xml
<?xml version="1.0" encoding="UTF-8"?>
<GlobalPreference>
    <Item key="fps_limit" value="30"/>
</GlobalPreference>
```

Problems not listed here: open an issue (see the README's "Requests and
feedback").

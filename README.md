# The House in Fata Morgana on Android phones

The House in Fata Morgana is a visual novel by Novectacle, published in
English by MangaGamer: a gothic suspense story set in a cursed mansion and
spanning nearly a thousand years, about 35 hours long according to VNDB. Its
Steam edition holds eight languages, French, Italian, Korean, Brazilian
Portuguese, Russian and Chinese among them.

You need your own copy of the Steam edition and a computer to build the app.

The game runs on Kirikiri 2, an engine created by W.Dee and widely used for
Japanese visual novels. Its scripts, scenarios, images and music are data;
only the engine and its plugins are Windows programs. This project runs that
data on krkr2, an open-source Kirikiri engine that also runs on Android, and
adds what this game was missing: one small plugin, a few window and font
behaviours, and a script that makes its hover menus work with a finger.

> Unofficial fan project, not affiliated with Novectacle or MangaGamer. No APK
> and no game file is provided. The one exception is the launcher icons, made
> from the logos of this game and of the three games whose ports this one
> builds on ([why](docs/port/decisions.md#the-launcher-icon-uses-the-games-logo)).
>
> An official mobile version currently exists: Crunchyroll Game Vault has offered the
> game on iOS and Android since March 2025, for its Mega Fan and Ultimate Fan
> subscribers (in English according to its App Store page). This port is for
> people who own the Steam edition and want to play it, in any of its
> languages, on their phone ([details](docs/port/games/the-house-in-fata-morgana.md#the-official-mobile-version)).

Everything the game uses was checked on an Android 17 emulator set up like a
foldable phone, in French: menus, saves, extras, every visual effect at its
first use, and the start of every scenario file and every ending.

- **Buy the game**: [Steam](https://store.steampowered.com/app/303310/)
  (the port was made with Steam build 26637318).
- **About the game**: [VNDB v12402](https://vndb.org/v12402) (Japanese title
  *Fata Morgana no Yakata*, 2012).
- **Documentation**: [`docs/port/`](docs/port/README.md).

## Contents

- [Getting started](#getting-started)
- [Languages](#languages)
- [How the port works](#how-the-port-works)
- [Building (Android)](#building-android)
- [Known limitations](#known-limitations)
- [Requests and feedback](#requests-and-feedback)
- [Credits and licences](#credits-and-licences)
- [Upstream documentation](#upstream-documentation)
- [How the work was done](#how-the-work-was-done)

## Getting started

There is no ready-made APK: you build the app once, then copy your own game
files to the phone.

1. Build the app (`assembleFataDebug`, see [below](#building-android)) and
   install it with `adb install`.
2. Copy to `/sdcard/FataMorgana/` on the phone: the game's `data.xp3`, its
   eight `data_<language>.xp3` archives, its `fonts/` folder, and this
   repository's `tools/port/fata/Override2.tjs` (the touch-screen fix, used as
   it is). About 0.9 GB. The game's `.exe` and DLLs are not needed.
3. Open the app and grant file access when asked.

The step-by-step guide, with the exact file list, how to play with your
fingers and a troubleshooting table, is
[`docs/port/getting-started.md`](docs/port/getting-started.md); the game's
files, saves and Steam features are described on
[the game page](docs/port/games/the-house-in-fata-morgana.md).

| | |
|---|---|
| Android flavor | `fata` |
| Android package | `org.github.krkr2.fata` |
| Android data folder | `/sdcard/FataMorgana/` |

## Languages

The game picks its language when it starts; on Windows Steam tells it which.
Here the app passes the phone's language when the game has it (English,
French, Italian, Japanese, Korean, Brazilian Portuguese, Russian, Chinese),
English otherwise. To choose another, write its code (`en`, `fr`, `jp`, `it`,
`ko`, `pt-br`, `ru`, `zh`) on the first line of a `language.txt` file next to
`data.xp3` and restart the app. Saves are kept per language by the game
itself: those of another language come back when you switch back to it.

## How the port works

The Steam edition is a Kirikiri 2 executable, unencrypted archives with
plain-text scripts, its own fonts and eight plugin DLLs. krkr2 already ran
the scripts; what was missing, told in [the engine](docs/port/engine.md):

- **Start-up**: a `fata` flavor that reads the game from its own folder, gives
  it its language, and turns Steam off the way the game itself does when its
  Steam plugin cannot load.
- **Yes/no boxes**: the plugin that places them (`AdjustMoni`) rebuilt in the
  engine; the box hidden when it is answered; shown over the game, enlarged
  for fingers, with its shape.
- **Fonts**: the regular face of a family is now chosen, as on Windows (the
  French text came out in bold).
- **Links**: the title banner's link opens the phone's browser.
- **Touch**: menus that appear when the mouse passes over them used to receive
  the tap that revealed them; `Override2.tjs`, a script the game loads by
  itself, makes that first tap only show the menu, and stops the text window
  from vanishing after a few taps. It also fixes one music cue of the French
  script that plays nothing, on Windows too.

One chapter per change, with its commit:
[`docs/port/engine-changes.md`](docs/port/engine-changes.md).

## Building (Android)

Building was only done on macOS (Apple silicon). The tools are those of the
earlier ports: git, JDK 17, the Android SDK with NDK `28.0.13004108` and CMake
exactly `3.31.1`, ninja, bison 3.8 or later, yasm, python3, a host C/C++
compiler and [vcpkg](https://learn.microsoft.com/vcpkg/) at commit
`7cc5ff8668babd02224d51af40d32f5e0b07868c`; see
[`docs/port/android.md`](docs/port/android.md).

```bash
git clone <this repository> && cd <its folder>
# JDK 17, bison >= 3.8, CMake 3.31.1 and vcpkg on PATH; for example on macOS
# with Homebrew (set VCPKG_ROOT first if vcpkg is not in ~/vcpkg):
source tools/port/android/android-env.sh

./platforms/android/gradlew -p ./platforms/android --console=plain \
  -Pkrkr2.androidAbis=arm64-v8a assembleFataDebug
adb install -r platforms/android/out/android/app/outputs/apk/fata/debug/krkr2-fata-1.5.0-arm64-v8a.apk
```

The `fata` flavor was built this way from a fresh clone on 15 December 2026.
The other flavors, still in the code, are documented in their own
repositories.

## Known limitations

- **Steam features**: no achievements and no Steam Cloud.
- **Backlog**: a tap does not close it (as a left click does not on Windows);
  use the phone's Back.
- **Yes/no boxes** are always centred and shown 1.5 times larger than the
  game.
- Changing the language means editing `language.txt`; saves made in one
  language are not listed in another, and come back when you switch back.
- The app is built for arm64 phones (`arm64-v8a`).

More on [the game page](docs/port/games/the-house-in-fata-morgana.md#known-issues).

## Requests and feedback

This is a hobby project, done in spare time, with no promise of support.

- **Something does not work**: open an issue and say which edition of the game
  you have, your phone and Android version, and what you see.
- **Another platform** (iOS, or a desktop build): open an issue. The engine is
  cross-platform, and other targets can be looked at if there is interest.
- **Another visual novel** you would like to play on a phone: requests are
  welcome as issues too. Whether it is feasible depends on the game's engine.
- **Rights holders**: to have something removed from this repository (for
  example the launcher icons), open an issue saying what and why; it will be
  handled promptly.

Please do not post game files, download links or keys in issues. This project
provides no APK and no game file, and will not send any on request.

## Credits and licences

- The House in Fata Morgana is developed by Novectacle (credited as NOVECT)
  and published by MangaGamer. The game, its title and its logo belong to
  their owners; they are named here only to identify the game this port runs.
  The fonts the game ships are not part of this repository.
- Kirikiri engine: W.Dee and contributors; krkr2:
  [2468785842](https://github.com/2468785842/krkr2) and contributors; parts
  come from Kirikiroid2. The Android work this repository builds on is the
  [Fate/stay night & Fate/hollow ataraxia port](https://github.com/voyevoda-atelier/fate-stay-night-hollow-ataraxia)
  and the [Marco & The Galaxy Dragon port](https://github.com/voyevoda-atelier/marco-and-the-galaxy-dragon),
  whose READMEs detail the licences of the files they changed (FFmpeg patch,
  Kodi video player, wamsoft plugins, CxImage). Upstream's
  [`LICENSE`](LICENSE) file is kept unchanged (the Kirikiri licence followed
  by the licences of bundled libraries). The git history inherited from krkr2
  contains upstream's test samples, among them files from a commercial game,
  removed from the tree before this work started
  ([details](https://github.com/voyevoda-atelier/fate-stay-night-hollow-ataraxia/blob/main/docs/port/decisions.md#files-removed-from-the-upstream-tree)).
- This repository's changes follow the licence of the file they modify, in
  most cases the Kirikiri licence. New files (the
  `AdjustMoni` plugin, written from the behaviour of the game's plugin without
  copying its code; `tools/port/fata/`; the documentation; the flavor's string
  resources) are under the Kirikiri licence. The launcher icon is the game's
  artwork (above).

## Upstream documentation

This repository is a fork and keeps upstream's files. For the engine itself
(other platforms, build tools, code formatting, plugins), see the README of
[krkr2](https://github.com/2468785842/krkr2) and the documentation index kept
in this tree, [`docs/README.md`](docs/README.md), most of which is written in
Chinese. For the Android work this repository is built on, see the
[Fate repository](https://github.com/voyevoda-atelier/fate-stay-night-hollow-ataraxia)
and the [Marco & The Galaxy Dragon repository](https://github.com/voyevoda-atelier/marco-and-the-galaxy-dragon).

## How the work was done

A personal hobby project. Its author chose the game, provided the game
files from a Steam copy of the game, chose the launcher icon among the
proposed layouts, and decided when to install the port on the phone.
[About the author](https://voyevoda-atelier.github.io/blog/behind-the-atelier/).

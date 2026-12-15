# The engine

How The House in Fata Morgana came to run on krkr2: what the game asks of the
engine, and what was missing on a phone. Each change is described with its
commit in [engine changes](engine-changes.md).

## Kirikiri 2 and krkr2

Kirikiri is an engine created by W.Dee and widely used for Japanese visual
novels. A Kirikiri game is mostly data: its logic is written in TJS2, the
engine's scripting language, its scenarios (KAG scripts) and images are files
in archives, and only the engine and its plugins are Windows programs.

[krkr2](https://github.com/2468785842/krkr2) is an open-source Kirikiri
engine that also runs on Android. This repository continues a fork of it made
first for Fate/stay night and Fate/hollow ataraxia, then extended for
Marco & The Galaxy Dragon, a Kirikiri Z game. How that fork came about, and
the changes made before this game, are told in the
[Fate repository](https://github.com/voyevoda-atelier/fate-stay-night-hollow-ataraxia/blob/main/docs/port/engine.md)
and the [Marco repository](https://github.com/voyevoda-atelier/marco-and-the-galaxy-dragon/blob/main/docs/port/engine.md).

The House in Fata Morgana is a Kirikiri 2 game, the same family as
Fate/stay night: version 2.31.2013.411 of the executable, KAG 3.26 scripts
modified by the developer, 800×600 picture. Its archives are not encrypted
and its scripts are plain text. No new file format, no video and no
encryption were involved.

## What the game asks of the engine

The game ships eight DLLs in `plugin/`. None is ever loaded on Android; the
table says what the scripts expect from each and how the port answers.

| Plugin | What the scripts use it for | On Android |
|---|---|---|
| `krkrsteam.dll` | Achievements, Steam Cloud, the Steam language | Not built in krkr2. The `fata` flavor sets `Steam` to void, as the game does itself when the plugin cannot load (see [the game page](games/the-house-in-fata-morgana.md#steam)) |
| `AdjustMoni.dll` | Placing the yes/no box on the monitor | **Rewritten** for this port ([chapter](engine-changes.md#adjustmonidll)) |
| `addFont.dll` | `System.addFont` for the fonts in `fonts/` | Built into krkr2 |
| `fstat.dll` | `Storages.dirlist` (listing `fonts/`) | Built into krkr2 |
| `layerExImage.dll` | `Layer.light` (brightness and contrast) | Built into krkr2 |
| `wuvorbis.dll` | Ogg Vorbis sound | The decoder is built into krkr2; the log reports the DLL as "Failed", without consequence |
| `extrans.dll` | Extra transitions | Absent; the scripts only use the transitions built into the engine (`crossfade`, `universal`, `scroll`) |
| `fpslimit.dll` | A 60 frames per second cap | Absent, no visible effect |

The visual effects (blurs, gamma, layer blending, affine moves) are standard
Kirikiri 2 functions that krkr2 already had; each effect the scripts use was
seen working on the emulator.

## What was missing on a phone

The game was started with a new `fata` app on an Android emulator. What was
missing, roughly in the order the game reaches it:

1. **No Steam object.** The start-up script expects linking `krkrsteam.dll`
   to fail when Steam is missing, and then sets `Steam` to void. krkr2's
   `Plugins.link` never fails (it only logs "Failed"), so `Steam` stayed
   undefined and the achievement script stopped the game at start-up.
   The flavor now sets it to void through an option the game already reads
   ([chapter](engine-changes.md#a-fata-flavor-data-folder-language-no-steam)).
2. **No language.** The language archive comes from a `-language` option or
   from Steam; the app now passes the phone's language, or the one written in
   `language.txt`.
3. **The yes/no box raised an exception**: its script calls `AdjustMoni`, the
   only function of a small plugin of the game, which krkr2 did not have. It
   was rebuilt from what the plugin's machine code does.
4. **The French text came out in bold.** The game ships Regular, Bold and
   Italic files of the same font family; krkr2 kept one file per family name,
   the last one listed, so the directory order decided
   ([chapter](engine-changes.md#fonts-keep-the-regular-face)).
5. **After answering the yes/no box, it stayed on screen** and took every
   touch: krkr2 did not hide a modal window when its modal loop ended, which
   the stock KAG dialog never showed because it invalidates its window at once;
   this game keeps and reuses one dialog window.
6. **The box was stretched across a black screen**, with white specks where
   its image is transparent: the port shows any window full screen. Small
   secondary windows are now shown over the game, centred, with their shape.
7. **The title banner's link did nothing**: `System.shellExecute` was a
   no-op. Web addresses now open in the phone's browser.
8. **Touch versus hover.** The quick menus appear when the mouse enters their
   area. On a touch screen a tap arrives as a move, a press and a release all
   at once, and the window's own handler sees them before the layers do, so
   the tap that revealed a menu also pressed the button sliding under the
   finger. This is handled in the game's scripts, by `Override2.tjs`, rather
   than in the engine: the fix needs to know which areas are menus.

Points 6 and 7 change the engine's behaviour, so they only act when the app
sets an option (`-subwindow=overlay`, `-shellurl=browser`); only the `fata`
flavor does. Points 3 to 5 apply to every flavor.

## Notes for other Kirikiri 2 games

- `Plugins.link` never throws in krkr2: a script that tests for a plugin with
  `try { Plugins.link(...) } catch` believes it is there.
- The engine keeps its own data in `<game folder>/savedata/` and ignores
  `-datapath`; a script that writes under `System.appDataPath` itself (this
  game does) writes into the game's folder, and the folder names are put in
  lower case.
- A tap is delivered as move, press, click and release at once; anything that
  appears on hover receives the press of the same tap.
- Every `Window` is shown full screen; with `-subwindow=overlay`, a secondary
  window smaller than the main one stays over it instead.
- Before this port, a font family shipped as several files got whichever face
  the directory listing gave last; now the regular, upright face whose Windows
  family name matches wins.

## Where the code is

| What | Where |
|---|---|
| The flavor's options (data folder, language, Steam, sub-windows, links) | `cpp/core/environ/cocos2d/AppDelegate.cpp` (`ApplyFataOptions`) |
| `AdjustMoni` | `cpp/plugins/AdjustMoni.cpp` |
| Font faces | `cpp/core/visual/FontImpl.cpp` |
| Modal windows, windows over the game, mask regions | `cpp/core/environ/impl/TVPWindow.cpp`, `cpp/core/visual/impl/WindowImpl.cpp` |
| `System.shellExecute` | `cpp/core/base/impl/SystemImpl.cpp` |
| The touch-screen fix | `tools/port/fata/Override2.tjs` |
| The flavor's resources (name, icon) | `platforms/android/app/res-fata/` |

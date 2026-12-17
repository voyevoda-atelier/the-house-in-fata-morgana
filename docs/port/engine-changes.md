# Engine changes

What this repository adds for The House in Fata Morgana, on top of the
Fate/stay night & Fate/hollow ataraxia port and the Marco & The Galaxy Dragon
port (their changes are documented in the
[Fate repository](https://github.com/voyevoda-atelier/fate-stay-night-hollow-ataraxia/blob/main/docs/port/engine-changes.md)
and the [Marco repository](https://github.com/voyevoda-atelier/marco-and-the-galaxy-dragon/blob/main/docs/port/engine-changes.md)).
Eight engine commits made on 15 December 2026, one comment correction, and
the touch-screen fix that sits next to the game's data. Each chapter gives the
symptom, the cause, the fix, the files, the commits in this repository and
how it was checked.

"The emulator" is an Android 17 emulator (arm64) set up like a foldable
phone's inner screen, app language French. The checks below were made
there.

## Contents

1. [A `fata` flavor: data folder, language, no Steam](#a-fata-flavor-data-folder-language-no-steam)
2. [`AdjustMoni.dll`](#adjustmonidll)
3. [Fonts: keep the regular face](#fonts-keep-the-regular-face)
4. [Fonts: the Windows family name first](#fonts-the-windows-family-name-first)
5. [Modal windows are hidden when their loop ends](#modal-windows-are-hidden-when-their-loop-ends)
6. [Small windows over the game, with their shape](#small-windows-over-the-game-with-their-shape)
7. [Web addresses open in the browser](#web-addresses-open-in-the-browser)
8. [The touch-screen fix (`Override2.tjs`)](#the-touch-screen-fix-override2tjs)
9. [60 frames per second by default](#60-frames-per-second-by-default)
10. [Launcher icon](#launcher-icon)

---

## A `fata` flavor: data folder, language, no Steam

Commits `b1e1d79`, then `10ad294` (comments corrected, byte order mark).

- **Symptom**: the game needs its own app and data folder; started, it
  stopped at start-up in its achievement script, on an undefined `Steam`.
- **Cause**: the game's start-up script links `krkrsteam.dll` inside an error
  handler and, when the link fails, sets `Steam` to void so that the rest of
  the game skips Steam. krkr2 builds no Steam plugin and its `Plugins.link`
  never fails, so `Steam` stayed undefined. The same script picks the language
  archive from a `-language` option, or from Steam when its plugin is loaded.
- **Fix**: a Gradle flavor `fata` (application id `org.github.krkr2.fata`,
  data folder `FataMorgana/`, own name and permission text, a neutral
  placeholder icon). For that package only, at start-up:
  - `-language` from the first line of `language.txt` next to `data.xp3`
    if present (a UTF-8 byte order mark is skipped), otherwise from the system's language (ja → `jp`, fr, it, ko,
    pt → `pt-br`, ru, zh; English for anything else); the log says
    "Game language: … (from …)";
  - `-ovr` set to `global.Steam = void`. `-ovr` is the game's own option: its
    start-up script evaluates it as TJS just before the first scenario. The
    result is the state the game reaches on Windows when the Steam plugin
    cannot load;
  - `-subwindow=overlay` and `-shellurl=browser`, used by chapters 6 and 7.

  `10ad294` corrects a comment that said a Steam stand-in answered the
  language question (that stand-in, `cpp/plugins/steam`, is not compiled)
  and two comments on the size of the yes/no box (chapter 6), and skips a
  UTF-8 byte order mark at the start of `language.txt`: some editors write
  one, and the game, not recognising the code, fell back to English.
- **Files**: `cpp/core/environ/cocos2d/AppDelegate.cpp`,
  `platforms/android/app/build.gradle`,
  `platforms/android/app/res-fata/values*/strings.xml`.
- **Checked**: on the emulator, logo, title screen and prologue in French
  from the app's language; title in English with `language.txt`. Other
  flavors do not run this code (package check).

## `AdjustMoni.dll`

Commit `8d93ffa`.

- **Symptom**: opening a yes/no box (saving over a slot, loading, quitting)
  raised a script exception.
- **Cause**: the box's script places it with `AdjustMoni(dictionary)`, the
  one function of the game's `AdjustMoni.dll`, which krkr2 did not have.
- **Fix**: a built-in `AdjustMoni.dll` module, written from what the Windows
  plugin does as read in its machine code. It takes a first rectangle (to
  choose a monitor) and a second one (`window2`, or `left2`/`top2` with
  `right2`/`bottom2` or `width2`/`height2`); it moves the second so that it
  stays on the monitor and returns `%[x, y]`; with no second rectangle it
  returns the monitor's rectangle. krkr2 has one screen, so the monitor is
  always the desktop. No code of the original plugin is copied.
- **Files**: `cpp/plugins/AdjustMoni.cpp`, `cpp/plugins/CMakeLists.txt`.
- **Checked**: on the emulator the yes/no box opens without exception when
  saving, loading, returning to the title and quitting.

## Fonts: keep the regular face

Commit `c6fa935`.

- **Symptom**: the French text came out in Libre Baskerville **Bold**.
- **Cause**: the engine's font table keeps one file per family name, and kept
  the last one added. The game ships Regular, Bold and Italic files of several
  families (Libre Baskerville, Droid Serif, Merriweather), so the order in
  which the directory listing returned them decided the face.
- **Fix**: each face is ranked by its distance from an upright face of normal
  weight (OS/2 weight class, italic flag); the lowest rank is kept, equal
  ranks still let the later file win. Families shipped as a single file are
  unaffected.
- **Files**: `cpp/core/visual/FontImpl.cpp`, `cpp/core/visual/FontImpl.h`.
- **Checked**: on the emulator, the prologue text in the regular face
  (screenshots before and after).

## Fonts: the Windows family name first

Commit `e51c27a`.

- **Symptom**: with the previous change alone, Marco & The Galaxy Dragon's
  "Libre Franklin" would come out in Medium, where Windows uses Bold.
- **Cause**: FreeType reports the typographic family (name ID 16) when a font
  has one, so one name gathers faces that Windows lists as separate families.
  On Windows (name ID 1) "Libre Franklin" is only the Bold and Bold Italic
  files.
- **Fix**: a face registered under a name that is not its Windows family name
  ranks after every face whose Windows family name it is.
- **Files**: `cpp/core/visual/FontImpl.cpp`, `cpp/core/visual/FontImpl.h`.
- **Checked**: on the emulator, the font sample of Marco & The Galaxy Dragon's
  settings is now Libre Franklin Bold, upright, as on Windows (before these
  two commits the listing order gave Bold Italic). The House in Fata
  Morgana's font families have no typographic name and are unaffected. The two
  commits apply to every flavor.

## Modal windows are hidden when their loop ends

Commit `bb822bd`.

- **Symptom**: after answering a yes/no box, the box stayed on screen and took
  every touch.
- **Cause**: on Windows a modal window is hidden when `showModal()` returns,
  and the window below becomes current again; krkr2 left it visible and
  current. KAG's stock dialog invalidates its window right after
  `showModal()`, which hid the difference; this game keeps one dialog window
  and reuses it.
- **Fix**: the window is hidden at the end of its modal loop, as on Windows.
- **Files**: `cpp/core/environ/impl/TVPWindow.cpp`.
- **Checked**: on the emulator, after "yes" the save is written and the game
  goes on; after "no" the box goes away and nothing happens.

## Small windows over the game, with their shape

Commit `e484d92`.

- **Symptom**: the yes/no box, a 317×117 borderless window, was stretched
  across a black screen, with white specks where its image is transparent.
- **Cause**: the port shows the current window full screen, whatever its
  size, and moves the previous one off screen; `Window.setMaskRegion`, which
  gives the box its shape on Windows, did nothing.
- **Fix**: with the `-subwindow=overlay` option (set by the `fata` flavor
  only), a secondary window smaller than the main one stays over it: the main
  window is left on screen and the box is centred on the game at one and a
  half times the game's scale, capped to the game's area, so that its 50×25
  buttons are easy to touch. `setMaskRegion` is implemented for those windows
  with a stencil made from the alpha of the window's primary layer; next to
  the shape, cut-away pixels take the colour of a kept neighbour so that
  smoothing leaves no light outline. The position asked by the script is
  ignored: such windows are always centred.
- **Files**: `cpp/core/environ/impl/TVPWindow.cpp`,
  `cpp/core/environ/impl/TVPWindow.h`, `cpp/core/visual/WindowLayer.h`,
  `cpp/core/visual/impl/WindowImpl.cpp`.
- **Checked**: on the emulator, the box over the game with clean edges when
  saving and loading; its buttons answer the finger. Other flavors keep the
  previous behaviour (`setMaskRegion` still has no visible effect for them).
  Why 1.5: [decisions](decisions.md#yesno-boxes-over-the-game-15-times-larger).

## Web addresses open in the browser

Commit `9a1b80a`.

- **Symptom**: the button of the title screen's banner did nothing.
- **Cause**: it calls `System.shellExecute` with a web address, which Windows
  opens in the default browser; in krkr2 the function was a no-op.
- **Fix**: with the `-shellurl=browser` option (set by the `fata` flavor
  only), an `http` or `https` target is handed to the phone's browser (an
  `ACTION_VIEW` intent through cocos2d's `openURL`); the log says
  "shellExecute: opening …". Other targets, and other flavors, keep the
  no-op.
- **Files**: `cpp/core/base/impl/SystemImpl.cpp`,
  `cpp/core/environ/cocos2d/AppDelegate.cpp`.
- **Checked**: on the emulator the page opens in the browser and Back returns
  to the game.

## The touch-screen fix (`Override2.tjs`)

Commit `7e5f749` (with its two tools).

- **Symptom**: a tap at the bottom right showed the quick menu and, in the
  same tap, pressed the button under the finger (often "hide text"); after a
  few taps on the click-wait mark the text window kept disappearing and
  reappearing, which looked like a black screen; and one music cue of the
  French script played nothing.
- **Cause**: a tap arrives as move, press and release at once, and the window
  handler runs before the layers, so a menu that appears on hover gets the
  press of the tap that revealed it. Every move in a menu's area also
  restarted its slide-in animation, and the menu buttons refuse to hide a
  menu that is "moving"; with a finger the timer never got the chance to see
  there was nothing to do. The music cue names its track by a translated
  title that no file carries; it fails on Windows too.
- **Fix**: a script, `tools/port/fata/Override2.tjs`, copied next to
  `data.xp3`, which the game loads itself after creating its window. It wraps
  the window's mouse handlers and the quick-menu button actions: a tap that
  reveals a menu does nothing else; an animation whose menu is already in
  place is finished at once with the game's own timer handler; the one
  misnamed music title is mapped to its file. Only menus set to appear on
  hover are watched. With a mouse nothing changes, because a move that
  reveals a menu is never followed by a press in the same instant.
  `check_refs.py` (lists the scenario file references no archive holds)
  found the music cue; `make_icons.py` is described in chapter 10.
- **Files**: `tools/port/fata/`.
- **Checked**: on the emulator, first tap shows the menu, second tap acts;
  five taps on the click-wait mark show, hide, restore, show, hide, never
  stuck. The music fix shows in the log ("BGM: … -> …").

## 60 frames per second by default

Commit `f3c70a8`.

- **Cause**: the engine was limited to 30 frames per second, kept with
  `Thread.sleep` (`Cocos2dxRenderer.java`), which does not follow the
  display. The motion looked uneven in another game on this engine.
- **Fix**: `fps_limit` defaults to 60, in every flavor: the sleep is skipped
  and the display sets the pace.
- **Files**: `cpp/core/environ/ConfigManager/PreferenceDefaults.inc`,
  `cpp/core/environ/cocos2d/AppDelegate.cpp`, `cpp/core/environ/cocos2d/MainScene.cpp`.
- **Checked**: on the emulator, the game's opening runs at 60.1 pictures per
  second, one at every refresh. With the old limit, another game on this
  engine ran there at 28.6 to 29.5, unevenly.

## Launcher icon

Commit `1c9f5d5` (the placeholder icon of `b1e1d79` was a light ring on
violet, drawn for this port).

- The `fata` flavor's adaptive icon: the "Fata Morgana" logo of the title
  screen as foreground, on a blurred crop of the title screen's dark
  background (no character art), a monochrome layer made of the logo's light
  parts, and a legacy square icon. Chosen by the author among four layouts.
  It is the game's artwork: see
  [decisions](decisions.md#the-launcher-icon-uses-the-games-logo).
- Made by `tools/port/fata/make_icons.py` from the title screen of the
  player's files; with ffmpeg 9.1 it gives the same bytes as the committed
  icons.
- **Files**: `platforms/android/app/res-fata/mipmap-*/` (20 PNG).
- **Checked**: built into the APK.

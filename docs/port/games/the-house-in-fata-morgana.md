# The House in Fata Morgana

A visual novel (Japanese title *Fata Morgana no Yakata*) developed by
Novectacle (credited as NOVECT on Steam), first released for Windows in Japan
at the end of 2012 and published in English by MangaGamer; the Steam edition
came out in May 2016. Its store page presents it as a gothic suspense story
set in a cursed mansion, spanning nearly a thousand years. VNDB voters put it
at about 35 hours of reading. This page says nothing more about the story.

- Buy it: [Steam](https://store.steampowered.com/app/303310/)
- About it: [VNDB v12402](https://vndb.org/v12402)

This page is about running the **Steam edition** with this port. The port
was made with Steam build 26637318, which holds the main game;
*A Requiem for Innocence* and the additions of the console editions are not
part of it.

## How the game is built

- **Engine**: Kirikiri 2 (version 2.31.2013.411 of the executable), the
  older branch of Kirikiri, with KAG 3.26 scripts modified by the developer.
  32-bit Windows executable; the game draws at **800×600** (4:3).
- **Archives**: `data.xp3` (images, music and sound, system scripts) and one
  archive per language, `data_<code>.xp3`. Unencrypted XP3: the "protected"
  flag some entries carry has no effect, and the scripts are plain text
  (UTF-16).
- **Media**: images in PNG, JPEG and TLG; music and sound in Ogg Vorbis. No
  video.
- **Fonts**: shipped in `fonts/` (Libre Baskerville, Droid Serif,
  Merriweather, Noto CJK…) and registered by the start-up script with
  `System.addFont`.
- **Plugins**: eight Windows DLLs in `plugin/`. On Android they are never
  loaded; see [the engine](../engine.md#what-the-game-asks-of-the-engine) for
  what each one does and how the port answers.
- **Hooks for patches**: the start-up script loads `Override2.tjs` and
  `AfterInit2.tjs` from the game's folder when they exist, and mounts
  `patch.xp3`-style archives. The port uses the first hook only.

## Files you provide

Copy to `/sdcard/FataMorgana/` on the phone:

| File | From |
|---|---|
| `data.xp3` | the game's folder |
| `data_en.xp3`, `data_fr.xp3`, `data_it.xp3`, `data_jp.xp3`, `data_ko.xp3`, `data_pt-br.xp3`, `data_ru.xp3`, `data_zh.xp3` | the game's folder |
| `fonts/` (the whole folder, 26 files) | the game's folder |
| `Override2.tjs` | this repository, `tools/port/fata/Override2.tjs`, unchanged |
| `language.txt` (optional) | written by you, see [Languages](#languages) |

The 35 files from the game's folder total 907,047,081 bytes. Not needed: `fata.exe`, `fata.cf`, `plugin/`,
`steam_api.dll`.

## The touch-screen fix (`Override2.tjs`)

A script written for this port, in ASCII, that the game's own start-up script
loads right after creating its window. No archive is built or changed. It
fixes three things:

1. **The tap that reveals a quick menu does nothing else.** The quick menus
   (commands at the bottom right; save, settings and system menus on the
   other edges when the player turns them on) slide in when the mouse enters
   their area. A finger has no hover: the engine delivers a tap as "move,
   press, release" at once, so the move revealed the menu and the press
   landed on whatever button slid under the finger, typically the one that
   hides the text window. Now the revealing tap is swallowed; the next tap
   acts. With a mouse, nothing changes.
2. **The screen no longer goes dark after a few taps.** The "hide text"
   button's area (132×90 pixels) covers the mark that waits for a click.
   Every move inside a menu's area restarted its slide-in animation, even
   when the menu was already out, and the menu buttons refuse to hide a menu
   that is "moving". With a finger the menu stayed on screen, came back with
   the text, and every later tap on the waiting mark hid the text, then
   restored it. Now an animation with nothing left to do is finished at once.
3. **One music cue of the French script plays again.** In one scene of the
   French script, the music command names its track by its translated title,
   which no file carries; the game logs "not found" and plays nothing, **on
   Windows too**. The fix maps that title to the track's file. The English and
   Japanese scripts do not have this defect. `tools/port/fata/check_refs.py`
   found it by checking every file reference of the scenarios against the
   archives; for the French script it is the only real one.

The touch fixes were found and checked on the emulator; the log says
"Touch: this tap reveals a quick menu…" and "BGM: … -> …" when they act.

## Languages

The Steam edition holds eight languages: English, French, Italian, Japanese,
Korean, Brazilian Portuguese, Russian and Chinese. The game picks its language
archive when it starts, from a `-language` option or, failing that, from
Steam. The app sets that option:

- from `language.txt` next to `data.xp3`, if present (first line: `en`, `fr`,
  `jp`, `it`, `ko`, `pt-br`, `ru` or `zh`; a UTF-8 byte order mark is
  ignored);
- otherwise from the phone's or the app's language (Japanese → `jp`,
  Portuguese → `pt-br`, any language the game lacks → `en`).

The log shows "Game language: fr (from …)".

## Saves

The game's scripts write their saves under the engine's data path, in a
folder named after the publisher: on Android,
`/sdcard/FataMorgana/mangagamer/the house in fata morgana/` (the engine
writes the name in lower case). Files: `housedata_<language>_<n>.bmp`, `housedata_<language>_sc.ksd`, `…_su.ksd`, `record_*.ksd`;
120 slots. With Japanese text the scripts choose a folder under
`novectacle/` instead.

Because the file names carry the language, switching language hides the saves
made in the other one; they stay in the folder and are listed again when
that language is chosen again. This is the game's own naming, not the
port's.

## Steam

On Windows, the start-up script tries to link `krkrsteam.dll`; when that
fails, it sets the global `Steam` object to void and carries on, and the
achievement script then skips Steam. The language comes from Steam only when
the plugin is loaded.

krkr2 builds no Steam plugin (upstream has a stand-in in `cpp/plugins/steam`,
which is not compiled), and its `Plugins.link` never fails, so `Steam` stayed
undefined and the achievement script stopped the game. The `fata` flavor sets
the game's own `-ovr` option, an expression the start-up script evaluates
just before the first scenario, to `global.Steam = void`: the same state as
on Windows when the plugin cannot be loaded.

Nothing else is involved. The app does not run or read `fata.exe`,
`steam_api.dll` or any DLL; it emulates no Steam function; the archives it
reads are not encrypted. Steam features are simply off: no achievements, no
Steam Cloud.

## The official mobile version

The game is not absent from phones, and this port does not replace the
official versions:

- **Crunchyroll Game Vault**, since 26 March 2025, on iOS and Android,
  included in the Mega Fan and Ultimate Fan subscriptions
  ([RPG Site](https://www.rpgsite.net/news/17080-the-house-in-fata-morgana-mobile-release-now-available-crunchyroll-ios-android-iphone-ipad),
  [App Store](https://apps.apple.com/us/app/-/id6740215773)). The App Store
  page lists English only; VNDB lists English, Japanese and traditional
  Chinese for the Android release.
- VNDB also lists an English Android release by MangaGamer from 2018, played
  through MangaGamer's own Android app; the address VNDB gives for it no longer
  answered on 15 December 2026.
- Fans have also made Android versions of the game.

What this port offers besides: the **Steam edition you already own**, with its
eight languages (French, Italian, Korean, Brazilian Portuguese, Russian and
simplified Chinese among them), without a subscription, and saves kept as
plain files you can copy.

## How it was checked

On an Android 17 emulator (arm64) set up like a foldable phone's inner
screen, app language French, on 15 December 2026.

- **Start and text**: logo, title screen, prologue with its text images
  (accented letters correct), text in Libre Baskerville regular, text
  advancing tap by tap; the title in English with `language.txt`.
- **Menus**: quick menu at the bottom right (first tap shows it, second acts);
  save and load screens with the yes/no box over the game, saving, loading,
  answering "no"; settings (slider dragged with a finger, volume set by a tap);
  backlog (opened, scrolled, closed with Back); auto mode (12 lines in 20 s,
  stopped by a tap); skip (read text skipped, stops at unread text); return to
  title; Quit (yes/no box, then the app ends without "not responding").
- **Extras**: gallery (its six pages, an image shown full size), music room (a track
  played), list of endings, chapter selection, bonus scene.
- **Title banner**: its link opens the phone's browser, Back returns to the
  game, its close button hides it.
- **Effects**: one scene for each effect the scripts use (a temporary test
  script jumped to each, then removed), filmed and measured frame by frame:
  heartbeat, screen shakes, falling petals, rain, worn film, motion blur,
  flashes, character movement, sliding images, message window fades, chapter
  title cards, greyscale backgrounds. No exception, no missing image. The
  transitions the game uses are all built into the engine (`crossfade`,
  `universal`, `scroll`).
- **Every scenario file and every ending**: the start of each of the 12
  scenario files and of each of the 8 endings, 45 s each with automatic skip
  and automatic choices: no exception, no engine pause longer than 300 ms
  (600 ms at most when returning to the title); five endings were followed
  back to the title. One exception appeared when jumping straight into an
  ending's file (a character never shown before); reached through the story's
  own path, that ending runs without error.

## Known issues

- **Backlog**: a tap does not close it, as with a left click on Windows; use
  Back.
- **Yes/no boxes** are always centred and shown 1.5 times larger than the
  game's scale (see [decisions](../decisions.md#yesno-boxes-over-the-game-15-times-larger));
  the position the script asks for is ignored.
- **No Steam features** (achievements, Steam Cloud).
- **Saves are kept per language**: switch back to a language to see its saves.

# The House in Fata Morgana port: documentation

This folder explains what was done to make the Steam edition of The House in
Fata Morgana, a visual novel by Novectacle
([VNDB v12402](https://vndb.org/v12402),
[Steam](https://store.steampowered.com/app/303310/)), playable on an Android
phone with the game's own files, and why. It is written for players who want
to install the game, for people who want to port another Kirikiri 2 game, and
for anyone curious about how the game works. The rest of `docs/` belongs to
the upstream engine project and is written in Chinese.

The project is an unofficial fan project. Its tree contains no game files:
every page assumes you have your own copy of the game. The launcher icons are
the exception: The House in Fata Morgana icon is made from the game's title
logo, and the icons inherited from the ports this repository is built on
(Fate/stay night, Fate/hollow ataraxia, Marco & The Galaxy Dragon) from those
games' logos ([decisions](decisions.md#the-launcher-icon-uses-the-games-logo)).

## Status

| Game | Edition | Status |
|---|---|---|
| The House in Fata Morgana | Steam (build 26637318) | Runs on Android, menus, saves and extras included |

**Platform:** Android. The checks made on an Android 17 emulator (arm64) set
up like a foldable phone are listed on
[the game page](games/the-house-in-fata-morgana.md#how-it-was-checked).

## Pages

- [Getting started](getting-started.md): from this repository and your own
  copy of the game to the game running on a phone, step by step.
- [The game](games/the-house-in-fata-morgana.md): how it is built, the files
  to provide, the touch-screen fix, languages, saves, Steam, the official
  mobile version, how it was checked, known issues.
- [The engine](engine.md): what the game asks of the engine, and what was
  missing on a phone.
- [Engine changes](engine-changes.md): one chapter per change, with the
  symptom, the cause, the fix, the files and the commits.
- [Decisions](decisions.md): the choices made along the way, with their
  reasons and consequences.
- [Android](android.md): building the APK, where the app looks for the game.

The work this port is built on is documented in the repositories it comes
from: krkr2 on Android, twenty earlier engine changes and the two Fate apps in
the [Fate repository](https://github.com/voyevoda-atelier/fate-stay-night-hollow-ataraxia/blob/main/docs/port/README.md),
twelve more for Kirikiri Z in the
[Marco & The Galaxy Dragon repository](https://github.com/voyevoda-atelier/marco-and-the-galaxy-dragon/blob/main/docs/port/README.md).

# Decisions

The choices made while porting The House in Fata Morgana, one per entry:
context, options that were considered, the choice, why, and what follows from
it. Where the record does not say which alternatives were weighed, the entry
says so. Decisions common to the engine (krkr2 rather than another engine, one
app per game, the player's files on shared storage, no keys in the code…) are
in the
[Fate repository](https://github.com/voyevoda-atelier/fate-stay-night-hollow-ataraxia/blob/main/docs/port/decisions.md)
and apply here too.

## Port the existing engine

- **Context**: the game is a Kirikiri 2 game, the family of Fate/stay night,
  with unencrypted archives and plain-text scripts; its only Windows programs
  are the executable and eight plugins.
- **Options**: the krkr2 fork already used for three games. Running the
  Windows version on the phone through a Windows compatibility layer is ruled
  out by the author for every game (too much battery drain). No other engine
  is recorded as weighed.
- **Choice**: a `fata` flavor of the krkr2 fork.
- **Why**: krkr2 runs Kirikiri 2 games natively; what this game needed was a
  small plugin, a few window and font behaviours, and start-up options.
- **Consequences**: the game's files are used unchanged; the engine changes
  are available to other games.

## One repository per game, built on the Marco & The Galaxy Dragon port

- **Context**: the work was done on a branch that continues the Marco &
  The Galaxy Dragon branch of the same fork, and each published project is
  named after its game.
- **Options**: a branch of an existing repository; a new repository holding
  only the changes; a new repository built on the published history.
- **Choice**: this repository, which starts from the published history of the
  Marco & The Galaxy Dragon repository (itself built on the Fate repository)
  and adds this game's commits.
- **Why**: one project per game, as the projects are presented to players;
  the shared history keeps every engine change traceable to the commit that
  made it.
- **Consequences**: the Fate and Marco flavors, their tools and their launcher
  icons are still in the tree; their documentation is not repeated here but
  linked.

## Steam stays off, the way the game itself handles it

- **Context**: the game's scripts expect the Steam plugin either to load or
  to fail; krkr2 builds none and never reports a failure.
- **Options**: not recorded beyond the one taken. Upstream's Steam stand-in
  (`cpp/plugins/steam`, not compiled) was not used.
- **Choice**: the `fata` flavor sets `Steam` to void through the game's own
  `-ovr` option, the state the game reaches on Windows when the plugin cannot
  load.
- **Why**: the game already knows how to run without Steam; nothing has to
  pretend to be Steam.
- **Consequences**: no achievements and no Steam Cloud; nothing in the port
  touches the executable or a protection.

## Language from the phone, with a file to override it

- **Context**: the game has eight languages and takes the language from
  Steam, which does not exist on Android.
- **Options**: not recorded beyond the one taken.
- **Choice**: the phone's (or the app's) language when the game has it,
  English otherwise; a `language.txt` file next to the data overrides it.
- **Why**: Steam gives the player's chosen language on Windows; the phone's
  language is the closest equivalent, and the file allows any of the eight.
- **Consequences**: changing language means editing a file and restarting;
  saves made in one language are not listed in another (the game's naming).

## Fix touch in the game's scripts, next to the data

- **Context**: a tap arrives as move, press and release at once, so menus
  that appear on hover also receive the tap that reveals them.
- **Options**: change the engine's event order, or handle it in the scripts.
- **Choice**: a script, `Override2.tjs`, loaded by the game through a hook it
  already has.
- **Why**: only the scripts know which areas are menus and which buttons
  belong to them; the game loads the file itself, so no archive has to be
  built or modified.
- **Consequences**: one more file to copy; the fix is readable and touches
  nothing when a mouse is used.

## Fix the misnamed music cue of the French script

- **Context**: one music command of the French script names a track that no
  file carries; the game plays nothing there, on Windows too.
- **Options**: not recorded beyond the one taken.
- **Choice**: map that title to the track's file in `Override2.tjs`.
- **Why**: the fix costs one line and the intended track is clear from the
  other languages.
- **Consequences**: the French version plays music in a scene where the
  Windows version is silent; the fix holds a two-word track title.

## Engine behaviour changes only where a game asks for them

- **Context**: showing small windows over the game and opening web addresses
  change how the engine behaves for every game.
- **Options**: change it for all flavors, or behind options.
- **Choice**: behind options (`-subwindow=overlay`, `-shellurl=browser`) that
  only the `fata` flavor sets. Fixes that only make krkr2 behave like Windows
  for every game (a modal window hidden when its loop ends, the choice of a
  font face, the `AdjustMoni` plugin) apply to every flavor.
- **Why**: the other apps keep the behaviour they were checked with.
- **Consequences**: another game that needs them has to set the options.

## Yes/no boxes over the game, 1.5 times larger

- **Context**: the yes/no box is 317×117 pixels with buttons of 50×25 at the
  game's scale; on a phone a button that size is under 5 mm.
- **Options**: the game's exact scale, or larger.
- **Choice**: 1.5 times the game's scale, capped to the game's area, centred.
- **Why**: buttons easy to touch.
- **Consequences**: the box does not have the size or position it has on
  Windows.

## The launcher icon uses the game's logo

- **Context**: each app is a launcher for one game. The rule of this project
  is to publish no game content; the Fate and Marco ports made the games'
  title logos their single exception.
- **Options**: upstream's krkr2 icon; the neutral placeholder used during the
  port (a light ring on violet); four layouts made from the game's title
  screen, shown to the author.
- **Choice**: the "Fata Morgana" logo of the title screen on a blurred crop of
  its dark background, chosen by the author, as the single exception to the
  no-game-content rule. No character art or screenshot is included.
- **Why**: the logo is what identifies the game on a phone's home screen.
- **Consequences**: the logo belongs to the game's rights holders and is used
  only to identify the game; this project claims no right over it and will
  replace it with a neutral icon if they ask (see "Requests and feedback" in
  the README). `tools/port/fata/make_icons.py` makes it from the player's own
  copy.

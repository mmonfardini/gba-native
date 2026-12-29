# GBA Native

[Português](README.pt-BR.md)

Turns Game Boy Advance games into Windows programs. Pick a `.gba` file, and it finds the game's code, translates it to C, compiles it and runs it.

![Mega Man Battle Network and Pokémon FireRed running in GBA Native](docs/games.gif)

[![BETA: your games, now in Brazilian Portuguese!](docs/beta.png)](#game-text-in-portuguese-beta)

**No games are included.** Use ROMs dumped from your own cartridges.

## How to use

You need 64-bit Windows 10 or 11 and about 500 MB of free space. There is nothing to install.

1. [Download the zip](https://github.com/mmonfardini/gba-native/releases/latest/download/gba-native-windows-x64.zip) and extract all of it to a normal folder.
2. Put your `.gba` files in the `games` folder. Extract zipped ROMs first.
3. Open `gba-native.exe`, pick a game with the arrow keys and press Enter.

![Starting a game for the first time: game list, preparing the game, then the game running](docs/boot.gif)

*The preparing step is sped up here.*

The first start of each game took 25 to 50 seconds on the test PC. After that it opens right away. Saves go to the `saves` folder.

Windows may warn about an unknown publisher, because the app is not signed. Only continue if you downloaded it from this page. You can also build it yourself, as shown below.

### Game text in Portuguese (beta)

GBA Native can translate the text of games from English to Brazilian Portuguese while you play. It runs on your PC, with no internet, account or cost.

1. Open **Options** and set **Game text** to **Português**. It is off by default.
2. Start a game. The first start takes longer, because the app also learns that game's letters.

A hidden copy of the game plays a little ahead, so the translation is usually ready before the text appears. It uses about 400 MB of extra memory.

This is a beta. It was tested only in the first minutes of the two games listed under [Status](#status):

- Menus and name entry stay in English on purpose.
- Some lines still show in English, mostly very short ones.
- It is a machine translation, so expect some awkward or wrong sentences.
- Brazilian Portuguese is the only language for now.

### Controls

You can change all of these in **Options > Controls**.

| Game button | Keyboard | Xbox | PlayStation |
|---|---|---|---|
| Move | Arrow keys | D-pad or left stick | D-pad or left stick |
| A / B | X / Z | A / B | Cross / Circle |
| L / R | A / S | LB / RB | L1 / R1 |
| Start / Select | Enter / Backspace | Start / Back | Options / Share |
| Pause menu | Esc | Both sticks pressed | PS, or both sticks pressed |

| Key | Action |
|---|---|
| Esc | Options, or the pause menu in a game |
| F2 | Smoothing: original, light or full |
| F3 | Show or hide the console around the game |
| F11 | Full screen |
| Tab (hold) | Fast-forward |

![Options](docs/screenshot-options.png)

## How it works

![Diagram: the game's code is found, translated to C and compiled, then runs with a PC layer for video, sound, controls and saves](docs/how-it-works.svg)

| File | Purpose |
|---|---|
| `launcher.c` | Game list |
| `recomp.js` | Finds a game's code and translates it to C |
| `runtime.c`, `cpu.h` | Video, sound, memory, timers, saves and BIOS functions |
| `interp.h` | Fallback for code the translator missed |
| `ui.h` | Console look, menus, controllers and smoothing |
| `translate.h`, `translate/` | Game text translation (beta) |
| `build.js` | Runs the translator and the compiler |
| `release.js` | Packs the ready-to-run zip |

To check the translation, the same input was run through the translated code and through the fallback alone. Every frame matched in both games tested.

## Build from source

This needs about 1 GB of free space.

1. Install [Node.js](https://nodejs.org).
2. Download this project: **Code > Download ZIP**, then extract it.
3. Download `llvm-mingw-<version>-ucrt-x86_64.zip` from the [llvm-mingw releases](https://github.com/mstorsjo/llvm-mingw/releases). Tested with version 20261215.
4. Create a folder named `toolchain` inside the project and extract the zip there. It should look like this:

```
gba-native/
  build.js
  toolchain/
    llvm-mingw-20261215-ucrt-x86_64/
      bin/
```

5. Open a terminal in the project folder and run:

```
node build.js
```

This creates `gba-native.exe`.

For the game text translation, also run `node translate/get.js`. It downloads the translation engine and model, about 41 MB.

To pack the ready-to-run zip, run `node translate/get.js` once, then `node release.js`. It ends up in `release`.

## Status

Experimental. 

| Game | Tested |
|---|---|
| Mega Man Battle Network (USA) | Opening, menus, saving, automated battles |
| Pokémon FireRed (USA) | Intro, naming, first room, saving |

Known gaps:

- No link cable, real-time clock, motion, light or rumble support.
- Timing is approximate, so some games may misbehave.
- EEPROM saves are untested. SRAM and Flash saves work in the games above.
- A DualShock 3 needs a third-party driver.

## Problems?

| What you see | What to do |
|---|---|
| "Compiler not found" or "Install Node.js first" | Extract the whole zip again. If you built it yourself, check the build steps |
| "Failed. See build-log.txt" | The reason is at the end of `build-log.txt` |
| "The game stopped. See log.txt" | Open an issue with the game's name, region and `log.txt` |
| A game acts strangely after an update | Delete its folder in `cache`. Saves are kept |

Never attach ROMs, saves or anything from `cache` to an issue.

## Credits

- [Silenthal/bn1](https://github.com/Silenthal/bn1), a disassembly that helped us understand the first game. None of its code is included.
- Hyllian's xBR, the idea behind the smoothing filter. This is a separate implementation.
- [Bergamot Translator](https://github.com/browsermt/bergamot-translator) and the English-Portuguese model from [Mozilla](https://github.com/mozilla/translations), used for the game text translation.
- [FrequencyWords](https://github.com/hermitdave/FrequencyWords) by Hermit Dave, the English word list.
- Made with Claude Code.

## License

The code is under the [MIT license](LICENSE). It does not cover any game. The word list `translate/words.txt` is under CC BY-SA 4.0, and the translation engine and model are under MPL 2.0. See [translate/CREDITS.txt](translate/CREDITS.txt).

This is an unofficial fan project, not affiliated with or endorsed by Nintendo, Capcom or any game publisher. Do not share ROMs or the contents of `games`, `cache` or `saves`: they contain games or code derived from them.

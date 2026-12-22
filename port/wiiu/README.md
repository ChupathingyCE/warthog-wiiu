# Wii U

`ninja wiiu` compiles and links the whole game for the Wii U
(`build/wiiu/halo.rpx`). It plays on hardware and joins servers online; the
repository's README has the public test build and its known issues, and
STATUS.md the bring-up log.

## Requirements

devkitPro's devkitPPC and wut (`/opt/devkitpro`, or `--devkitppc DIR` and `--wut DIR`; CI has wut 1.9.2, and 1.9.1 works too), with `elf2rpl`; `wuhbtool` for `--wuhb`. For shaders, CafeGLSL's Wii U library (v1.0.0-rc1 or later: its portlib in `/opt/devkitpro/portlibs/wiiu`, or `--cafeglsl DIR`); docs/renderer.md.

## Build

```sh
python3 chupathingyce/configure.py --console-port port/wiiu --devkitppc /opt/devkitpro/devkitPPC --wut /opt/devkitpro/wut \
    --console-no-debug-asserts --console-players 32
ninja wiiu
python3 tools/wiiu_package.py --maps /path/to/maps --out ~/Downloads/Warthog-wiiu
```

`--console-players 32` is the test builds' 32 players (the game's default is
16, the original Xbox's). The network tables hold that many, the console
list asks for games of up to that many (`players=N`), and Delta hears the
same count.

## Testing

Cemu, then Aroma on a console (`sd:/wiiu/apps/halo/`). `tools/cemu_smoke.sh` runs a package in Cemu (interpreter mode): the main menu, then Blood Gulch for 60 seconds. Its header has the options.

The game runs on a thread of its own with an 8 MB stack (`src/wiiu_main.c`); the main thread keeps ProcUI. `port.txt` has the stack's bounds at the start (`main:`), how deep the game has gone (`stack:`, each time it goes 16 KB deeper and every 5 minutes), and a `gl: watch: no frame for N s` line when no frame comes for 3 seconds or more (a load, or a hang), with the last place the game's thread passed, how deep in its stack it was there, and the deepest it has been (breadcrumbs the game's thread leaves itself; the watch never stops it).

## Online

At start-up a self-test logs `net test:` lines to `port.txt` (the byte
order, the network, UDP, the console game list over HTTPS from
stats.chupathingy.org, else DNS and plain HTTP from warthog.milenko.org; a
refused key or name ends the fetch with no list); the
list is the Multiplayer menu's ONLINE GAMES, which joins a game through
internet play's tunnel, as on the original Xbox and the Xbox 360. The
checklist: docs/hardware-test.md.

The console is a Delta Peer client (`HALO_CONSOLE_DELTA`), as the original
Xbox and the Xbox 360 are. It joins a Delta host by its wire and range,
whatever OpenCE number the host announces, and reads the host's game
settings in the layout of that number. It hears text chat and says the
controller's quick lines (no keyboard), and never hosts on Delta.
`sh port/wiiu/tests/run.sh` checks the join decision on the host.

`--wuhb` bundles the game only, never the maps.

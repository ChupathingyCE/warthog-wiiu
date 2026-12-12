<p align="center"><img src="docs/icon-160.png" width="120" alt=""></p>

<h1 align="center">Warthog for Wii U</h1>

<p align="center"><b>Chupathingy on the Wii U.</b></p>

<p align="center">
<a href="https://github.com/ChupathingyCE/warthog-wiiu/releases">Download the test build</a> ·
<a href="https://stats.chupathingy.org">Games online now</a> ·
<a href="https://github.com/ChupathingyCE/chupathingyce">The game</a> ·
<a href="https://discord.gg/chupathingy">Discord</a>
</p>

<p align="center"><img src="docs/screenshots/wii-u.jpg" width="640" alt="Blood Gulch on a Wii U"></p>

Play Chupathingy as homebrew on a Wii U with Aroma. Play on the TV with the
GamePad or a Pro Controller, and join the same online games as PCs and other
consoles.

**Status: public test builds.** Test builds play the menus, multiplayer
maps and online games on real consoles. The newest one follows the PC
game closely. The campaign is being tested now.

Get the newest test build from [Releases](https://github.com/ChupathingyCE/warthog-wiiu/releases).

You need your own copy of Halo. No game files are included.

## What you need

- **A Wii U running [Aroma](https://aroma.foryour.cafe/)**, and its SD
  card.
- **Your own Halo maps:** the North American (NTSC) maps, 01.10.12.2276,
  from your own copy of Halo. The build has no game files, and we never
  share them.

## Install

1. Download the newest `chupathingy-wiiu-test-<date>.zip` from
   [Releases](https://github.com/ChupathingyCE/warthog-wiiu/releases), unpack it,
   and copy its `wiiu` folder to the root of your SD card, so you end up with
   `wiiu/apps/halo.wuhb` and `wiiu/apps/halo/halo.rpx`.
2. Copy your maps into `wiiu/apps/halo/maps` on the SD card.
3. Start Chupathingy from the Wii U Menu.

To update, copy the new `wiiu` folder over the old one. Your maps and
settings stay.

## What works

- The menus, and the multiplayer maps offline.
- **Online Games:** the [C] Warthog servers and community servers. It joins
  OpenCE's current servers (network version 44) and older ones.
- **Up to 32 players.** Online Games lists only the servers that fit.
- **Controllers:** the GamePad and the Pro Controller. A accepts, B goes
  back.
- **Split screen:** when you join a game in progress, the host waits a few
  seconds for the other players on your Wii U. Press A on their
  controllers right away.
- **Sound**, and HOME and Close from the HOME Menu.
- **The Halo CE+ map pack:** copy its maps to `wiiu/apps/halo/maps_cex` to
  join CE+ games.
- **Link your Delta profile** (below).

## Link your Delta profile

On Online Games, press + (Start) to open DELTA PROFILE, then A for a code.
Enter it at stats.chupathingy.org/connect, signed in on your phone or
computer (or scan the QR code), then press A on the Wii U to confirm. Delta
servers you join then know your profile. The Wii U makes its own key for this
(`wiiu/apps/halo/delta_device.key` on the SD card); nothing secret is sent.
Keep that file to yourself. Unlink on the site's profile page.

## Known issues

- Online matches ran at about 15 fps (frame pacing) in earlier builds;
  this is being worked on.
- The campaign is still being tested.
- No movies: they are skipped.
- A game that grows past 32 players is left, as a full one is.
- The picture is slightly inset from the edges of the TV.
- The loading picture's sky may look cream instead of blue.

## Settings

The settings are in `wiiu/apps/halo/config.toml` on the SD card, beside
`halo.rpx`. The first start writes it with every setting, commented out at
its default. To change one:

1. Put the SD card in your computer and open `config.toml`.
2. Remove the `# ` in front of the setting.
3. Change its value and save.
4. Put the card back and start the game.

The Wii U reads the same settings as the PC builds. These are the ones most
worth knowing on the Wii U:

| Setting | What it does |
| --- | --- |
| `display.interpolation` | `true` (the default) draws a frame for every TV refresh. `false` keeps the game's own 30 frames a second. |
| `display.field_of_view` | The field of view in degrees, from 50 to 120. The Xbox used 70. |
| `display.dynamic_light_limit` | The most dynamic lights at once. The default on the Wii U is 8. `0` means no limit, as on the Xbox. |
| `display.specular_light_limit` | Of those lights, the most that also add shine. The default on the Wii U is 2. |
| `display.particle_limit` | The most particles at once. The Xbox's limit was 1024. |
| `audio.music_volume`, `audio.effects_volume` | The volumes, from 0.0 to 1.0. |
| `network.online` | Internet play. Online Games needs it on (the default). |
| `console.perf_log` | `true` writes a line a second to `debug.txt` with the frame time. For finding what makes a scene slow. |
| `debug.gpu_stats` | `true` adds the GPU's share of each frame to `port.txt`. Off by default. |

The `console.*` settings of the original Xbox, such as `bypass_security`
and `trace`, are not read on the Wii U.

## Troubleshooting

- **Online Games says it can't reach the game list.** Check that the Wii U
  is online in System Settings. Then send `port.txt` (below).
- **Online Games says INTERNET PLAY IS OFF.** Set `network.online = true`
  in `config.toml`.
- **You join, then land back at the menu.** The server's map is missing.
  Copy that map into `wiiu/apps/halo/maps`, or pick a server on a map you
  have.
- **"This game has more players than this console can hold."** Pick a
  smaller game.
- **The screen stays dark at start.** Hold the power button to turn the
  Wii U off fully, then start the game again.
- **Hitches in the first minute of a map.** The first run of a map makes
  its shaders. Later runs read them from the SD card.

## Reporting problems

1. Copy `wiiu/apps/halo/logs/debug.txt` and `wiiu/apps/halo/port.txt` from
   the SD card to your computer.
2. Send them at [dump.chupathingy.org](https://dump.chupathingy.org), with
   "Wii U" as the platform. You get a reference code.
3. Tell us in #wii-u on the [Discord](https://discord.gg/chupathingy) what
   you were doing, and give the code.

## What is here

- `chupathingyce/`: the game, a submodule of
  [ChupathingyCE/chupathingyce](https://github.com/ChupathingyCE/chupathingyce).
- `port/wiiu/`: the Wii U port: `build.py` (the build rules), `include/` (the
  prefix header), `src/` (the console layer), and a README with its requirements.
- `tools/wiiu_package.py`: lays out the build for an SD card (Aroma, at
  `sd:/wiiu/apps/halo/`) or for Cemu.
- `port/wiiu/docs/hardware-test.md`: the checklist for a test run on a
  console, and what the logs should say.
- `tools/cemu_smoke.sh`: a smoke test in Cemu 2.6 or later. It boots the
  package to the main menu, then into Blood Gulch for 60 seconds, with your
  own maps linked, never copied. It fails on a halt, a shader that did not
  compile, or no frames drawn, and on Linux takes a screenshot every 15
  seconds (its own Xvfb when there's no display; `--renderer opengl` for
  Cemu's OpenGL). With `--baseline DIR` it also compares the screenshots
  with ones from a build that looked right (`--save-baseline DIR`), so a
  flat, untextured world or a menu without its logo fails instead of
  passing. A pass in Cemu is not a pass on a Wii U.

The Wii U is big-endian, like the Xbox 360.

## Building

Clone with the submodule:

```sh
git clone --recursive https://github.com/ChupathingyCE/warthog-wiiu.git
cd warthog-wiiu
```

You need devkitPro's devkitPPC and wut (`/opt/devkitpro`, or pass
`--devkitppc DIR` and `--wut DIR`). CI builds with wut 1.9.2; 1.9.1 works
too. Then:

```sh
python3 chupathingyce/configure.py --console-port port/wiiu --console-no-debug-asserts --console-players 32
ninja wiiu
```

`--console-no-debug-asserts` is the build testers get, faster on the
console: the debug decomp's asserts are compiled out, as the retail game had
them, except the memory checks. Leave it out for a build that stops at the
first failed assert. `--console-players 32` is the 32-player build testers
get, as on the original Xbox; without it the game's configure builds 16.

This is the game's console-port build; see "Console ports" in the game's
[docs/building.md](https://github.com/ChupathingyCE/chupathingyce/blob/main/docs/building.md).
If the toolchain is missing, configure says so and stops.

The shader compiler, [CafeGLSL](https://github.com/Exzap/CafeGLSL) (MIT, v1.0.0-rc1
or later), is linked statically: unpack the release's `wiiu-ppc` archive and
pass `--cafeglsl DIR`, or put it in `/opt/devkitpro/portlibs/wiiu`.

## CI and test builds

`.github/workflows/build.yml` builds in devkitPro's `devkitpro/devkitppc` image
for every pull request, every push to main and by hand, and keeps the SD card's
folder (`wiiu/apps/halo.wuhb`, `wiiu/apps/halo/halo.rpx`) as the run's
artifact. It downloads CafeGLSL from its release and checks the archive's
SHA-256; nothing else needs setting up, and no maps are ever packaged.

To put up a test build, push a tag on the commit to build:
`git tag test-20261022 && git push origin test-20261022` (or `v<number>`).
`release.yml` builds it and publishes a pre-release, "Wii U test build", with
the zip of the card's folder, its SHA-256, and the notes in
`.github/release-notes.md` (edit that file to change what they say).

## Your own Halo files

Bring your own Halo files. This repository never contains, and we never
share, the game's maps or other data. Packaging copies the maps from a
folder you point it at, onto your own SD card.

## Links

- The game: https://github.com/ChupathingyCE/chupathingyce
- Help for playing online and settings: https://github.com/ChupathingyCE/chupathingyce/blob/main/docs/play/README.md
- Games online now: https://stats.chupathingy.org
- Discord: https://discord.gg/chupathingy

## Support

Chupathingy is free and always will be. Support through
[Ko-fi](https://ko-fi.com/milenko) or [Patreon](https://www.patreon.com/c/chupathingy)
goes to running the site and the servers. If there's a specific developer or
port you'd like to support, ask them: they may not be part of our community.

## Credits

- The decompilation: [punpckhdq/halo](https://github.com/punpckhdq/halo) and
  [bnunu/halo-1](https://github.com/bnunu/halo-1), of the Xbox build 2342.
- The game: [Chupathingy](https://github.com/ChupathingyCE/chupathingyce),
  and OpenCE and its contributors, up to October 9, 2026.
- The Wii U port: [Milenko](https://github.com/MrMilenko) and contributors.
- Libraries: devkitPro's devkitPPC and wut, [CafeGLSL](https://github.com/Exzap/CafeGLSL)
  (MIT), and the libraries the game uses, with their licenses in the game's
  `port/third_party`.

## License

Licensed GPL-3.0; see `LICENSE`. The game (the `chupathingyce` submodule) is
under its own repository's license. No game files are included.

Warthog is an unofficial fan project. It isn't affiliated with or endorsed by
Nintendo, Microsoft, Xbox Game Studios, Bungie or Halo Studios. Halo is a
trademark of Microsoft. No game files are included: you bring your own copy.

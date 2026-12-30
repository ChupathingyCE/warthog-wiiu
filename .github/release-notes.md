Wii U test build @TAG@. This is a test build: it runs in the Cemu emulator on
our side, but it hasn't had time on a real Wii U yet. Please play it, report
bugs (crashes, freezes, visual or sound bugs), and send screenshots of what you
see. Once the bugs are ironed out, it becomes the next Wii U release.

## What's new since @PREVIOUS@

@WHATS_NEW@

## Install

1. Download `@ZIP@` and unpack it.
2. You need a Wii U running Aroma. Copy the `wiiu` folder to the root of your
   SD card, so you end up with `wiiu/apps/halo.wuhb` and `wiiu/apps/halo/halo.rpx`.
   This replaces the last test build; keep your maps and your `config.toml`.
3. Start Chupathingy from the Wii U Menu.

## Bring your own maps

This build has no game files, and we never share them. Copy the maps from
your own copy of Halo (the NTSC maps, 01.10.12.2276) into
`wiiu/apps/halo/maps` on the SD card.

## What we're looking for

1. The Pillar of Autumn from the start, for ten minutes. Does it still glitch
   or freeze after the first few minutes? Turn on the frame log first: in
   `wiiu/apps/halo/config.toml`, under `[console]`, set `perf_log = true`.
   Then send `port.txt` and `debug.txt` (below).
2. The frame rate in the campaign and on Blood Gulch: how does it feel?
3. Sound: any crackle or pops?
4. Press HOME in a game, then go back to it. Does the game carry on?

## Known issues

- No movies: they are skipped.
- The menus show Xbox buttons.

## Report problems

Send `wiiu/apps/halo/logs/debug.txt` and `wiiu/apps/halo/port.txt` at
https://dump.chupathingy.org (platform: Wii U). Then tell us in #wii-u on the
Discord (https://discord.gg/chupathingy) what you were doing, give the
reference code, and add your screenshots. Ideas are welcome in the ideas
channel, but for this build bugs come first.

## Checking the download

The SHA-256 of the zip is in `@ZIP@.sha256`:

```
@SHA256@  @ZIP@
```

Built from @COMMIT_URL@.

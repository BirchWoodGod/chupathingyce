<div align="center">

<img src="docs/logo-dev.png" alt="Project Ark DEV logo: a white A with a ring through it, on blue, an orange DEV ribbon across the corner" width="160">

# Project Ark (development)

**Every Halo game running in the Halo CE engine, on every platform.**
Private repository for the developers and testers.

[For testers](#for-testers) ·
[For developers](#for-developers) ·
[Lanes](LANES.md) ·
[Contributing](CONTRIBUTING.md) ·
[Roadmap](ROADMAP.md) ·
[Player guide](docs/PLAYER-GUIDE.md)

</div>

**The goal: all the Halo games running in the Halo CE engine, on every
platform it runs on** (today Windows, Linux, the PS Vita, and ARM boards such as
the Raspberry Pi; Android's port is in the tree). Halo:
Combat Evolved runs natively from its decompilation; each later game is
played by the same engine, reading the player's own copy of that game
(*Halo: The Master Chief Collection*) and converting it at runtime. Halo 2
is the first, and it's well along. The plan after that is a collection menu
that starts each game in its own original menus.

Project Ark grew out of
[Halo CE for PS Vita](https://github.com/BirchWoodGod/halo-ce-vita) (the
public repository and its releases); from update **1.2.0** the app is
called Project Ark. This repository is where the work happens before it is
released.

## What's in it

- **Halo CE**, a native port of the Xbox game built from its decompilation
  (not an emulator): the PS Vita build, and PC builds for Linux and Windows.
  The current release is 1.1.1; [docs/PLAYER-GUIDE.md](docs/PLAYER-GUIDE.md)
  is the player's README (install, online play, controls, settings).
- **Halo 2 in Halo CE**: the Halo CE engine playing Halo 2. The game reads
  the player's own *Halo: The Master Chief Collection* Halo 2 maps at
  runtime and converts them: levels, shaders, skies, characters, weapons,
  vehicles, AI, scripts, cutscenes, sounds, menus, online play. Nothing of
  Bungie's ships with it.

## Halo 2 status

The order is fixed: **the full game on PC first**, then ARM on the
Raspberry Pi, then the PS Vita.

- **Campaign:** all 15 levels load and play; most reach their end in the
  automated playthroughs, including the three boss fights. Open: a few
  scripted spots (the Arbiter's ledge Banshee, the Oracle's end after its
  last cutscene).
- **Multiplayer:** every map with bots, Halo 2's game types and weapons;
  online over the internet with Halo 2-only lobbies (other builds can't
  join), join by code and the OptiMatch browser.
- **Rendering:** about 89% of Halo 2's shaders translated, Halo 2's
  lighting, per-vertex self-shadowing, effects, weather, distortion. Open:
  glass, the last shader templates, live screens in cutscenes.
- **Physics:** the Halo CE engine's own physics fed Halo 2's values. A Jolt
  Physics prototype is on `eval/jolt`. No Havok, ever.
- **Vita:** Zanzibar has run on a real Vita; most campaign levels don't fit
  its memory yet. That work waits for the PC game.

## For testers

Test builds come from this repository and are posted in the Discord's
**#testing** channel (Tester role). PS Vita builds are VPKs; PC builds are
for Windows and Linux. Please don't pass test builds on: they are
unfinished and may break saves.

**What you need**

- PS Vita: your own Xbox copy of Halo: Combat Evolved, set up as in the
  [player guide](docs/PLAYER-GUIDE.md#install). Install a test VPK with
  VitaShell over your current one; maps, saves and settings carry over.
- Halo 2 (PC): *Halo: The Master Chief Collection* on Steam with Halo 2
  installed. The game finds MCC by itself (or set `paths.content` in
  `config.toml` next to the game). Start it with `HALO_H2_MENU=1` for Halo 2's
  own menus (Linux: `HALO_H2_MENU=1 ./halo`; Windows: `set HALO_H2_MENU=1`
  then `halo.exe`). The first start of each level takes a while: the level
  is built from your MCC files and kept for next time.

**What to test**

Each test build's post says what changed and what to check. Always useful:
a full campaign level start to end, online games with other testers (host
and join), and anything that looks or plays differently from MCC. For
Halo 2, a screenshot of ours next to MCC at the same spot says more than a
description.

**Reporting a problem**

Post in #testing (or open an issue here) with:

1. **The build**: the first line of the log.
2. **What happened and what you did just before**: level or map, place,
   weapon or vehicle, online or offline, host or joiner.
3. **The logs**, grabbed before you start the game again (each start
   writes over them):
   - Vita: `ux0:data/haloce-vita/halo.log` and `halo-prev.log`; after a
     crash also the newest `ux0:data/psp2core-*.psp2dmp` (give the Vita a
     minute after the crash to finish writing it).
   - PC: `debug.txt` in the data root (the game prints the data root in the
     terminal at start-up).
4. **A screenshot or a short clip** if it's something you can see.

A crash without its dump and logs usually can't be found, so those come
first.

## For developers

### Branches

| Branch | What |
|---|---|
| `1.2.0` | **The development line** (default): Project Ark 1.2.0 - Halo CE and Halo 2. Pull requests go here. |
| `release-1.1.1` | The 1.1.1 release. |
| `halo-ce-main` | The public repository's `main`. |
| `h2engine/play` | The Halo 2 line's old name; kept in step with `1.2.0`. |
| `eval/jolt` | The Jolt Physics prototype. |
| others | Work in progress by lane (render, effects, AI, characters, menus, online, campaign). |

### Getting started

1. Read **[LANES.md](LANES.md)** and pick a lane; tell BirchWood which.
2. Read **[CONTRIBUTING.md](CONTRIBUTING.md)**: the rules (no Bungie or
   MCC files and no Halo 2 Editing Kit data in the repo, no Havok, nothing
   copied from post-AGPL OpenCE), building and testing.
3. Branch from `1.2.0` as `lane/<your-name>/<topic>` and open a pull request
   into `1.2.0`. Every pull request is built and tested before it's merged.

Build (Linux, 32-bit PC build):

```
python3 configure.py --portable --pgo off --lto off
ninja linux                 # build/linux/halo
ninja vita                  # the PS Vita build (needs VitaSDK)
```

Run a Halo 2 level headless with screenshots:

```
CE_MAPS=<folder of Halo CE maps> MAP=zanzibar BOTS=3 \
  tools/h2/run-level.sh zan 120 "L900:@shot zan1"
```

More: [CONTRIBUTING.md](CONTRIBUTING.md), [port/vita/README.md](port/vita/README.md)
(the Vita side), [port/linux/README.md](port/linux/README.md) (the PC side).

## Credits

- **Bungie** made Halo: Combat Evolved and Halo 2. Halo is a trademark of
  Microsoft.
- **[punpckhdq/halo](https://github.com/punpckhdq/halo)**: the decompilation
  of the Xbox build 2342, including the decompiled Xbox libraries in `libs/`.
- **[bnunu/halo-1](https://github.com/bnunu/halo-1)**: the fork of that
  decompilation the native port starts from.
- **[OpenCommunityEdition/OpenCE](https://github.com/OpenCommunityEdition/OpenCE)**
  (formerly halo-ce-universal): the native Linux, Windows and Android port
  this repository is built on (platform layer, OpenGL renderer, distributed
  netcode, server browser, PC menus, map validator; co-op by xshxdex98 and
  MrBruh; first-person legs). Only code from before OpenCE's AGPL change
  (commit 4b09168e) is used; later work is clean-room.
- **[bnunu/halo-ce-universal](https://github.com/bnunu/halo-ce-universal)**
  (Jonas Volman): the Halo Custom Edition and OpenSauce map loader.
- **[DamnationCE](https://github.com/xshxdex98/DamnationCE)** by xshxdex98
  (CC0): Custom Edition model and map fixes.
- **[Invader](https://github.com/SnowyMouse/invader)** and
  **[Chimera](https://github.com/SnowyMouse/chimera)** by SnowyMouse: the tag
  definitions, and the Custom Edition map behaviours.
- **[Xita](https://github.com/Xita-Project/xita)**: the earlier work on
  running Halo on the Vita.
- **[Bruno Santana](https://github.com/YoshiroSan)**: the extra performance
  and graphics ideas 1.1.0's settings are built after.
- **iamhaller**: the networking work online play started from.
- **Will Turnbow**: the free Halo fan font the PROJECT ARK wordmark is set in.
- **Project Ark and the Halo 2 work**: BirchWoodGod.

The testers and the full list of libraries are in
[docs/PLAYER-GUIDE.md](docs/PLAYER-GUIDE.md#credits).

## License

**GNU General Public License, version 3 only** ([LICENSE](LICENSE)). The
decompilation and the OpenCE port this builds on are CC0
([LICENSES/CC0-1.0.txt](LICENSES/CC0-1.0.txt)); bundled libraries keep
their own licenses. No game content is included: Halo's and Halo 2's maps
and other content belong to their owners. Not affiliated with or endorsed
by Microsoft, Bungie or 343 Industries. See [LEGAL.md](LEGAL.md) for the project's
research purpose, copyright notice and how rights holders can send a
takedown request.

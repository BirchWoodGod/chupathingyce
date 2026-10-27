# Contributing to Project Ark (Halo 2 in Halo CE)

Read LANES.md first and pick a lane.

## Rules (please read; these protect the project)

- **Never commit anything of Bungie's, Microsoft's or 343's**: no maps,
  bitmaps, sounds, tags, text dumps, screenshots or footage. The game reads
  the player's own MCC files at runtime; that's the only way content gets in.
- **No Halo 2 Editing Kit (H2EK) files or data exported from it** in the repo.
  You may use the kit privately to understand field names and values; commit
  only our own code and the values we derive, and cite field names, not dumps.
- **No Havok**, ever: not its code, not code copied from it.
- **OpenCE after commit 4b09168e is AGPL**, and so is halo-ce-universal: don't
  copy from them. Clean-room only (write down what the behaviour is, then
  implement it from that note). ChupathingyCE (GPL) and DamnationCE (CC0) may
  be ported with credit.
- **Halo 2 logic 1:1:** take values from the MCC maps (and the decompilation)
  rather than guessing. MCC values win over the 2004 kit for balance.
- **Online code is security-sensitive.** Anything a peer sends must be
  validated. Changes to the netcode go through the online/security owner.
- Licence: GPL-3.0-only. By contributing you agree your work is under it.
- No secrets in the repo (keys, tokens, passwords).

## Branches and merging

- Work on `lane/<your-name>/<topic>`, based on `h2engine/play`.
- Open a pull request into `h2engine/play`. The integrator builds and tests it
  (PC build, Vita build compiles, Zanzibar with bots, Blood Gulch, 01a, 03a,
  0 asserts) before merging. Keep Halo CE maps unchanged: gate Halo 2-only
  behaviour on Halo 2 levels.
- If your change alters what the level builder, weapons or effects builders
  write, bump the version in the matching header (`H2_LEVEL_BUILDER_VERSION`
  and friends) so cached levels are rebuilt.

## Building (Linux, 32-bit)

    python3 configure.py --portable --pgo off --lto off
    ninja linux        # the game: build/linux/halo

It needs clang, ninja, Python 3 and a 32-bit SDL3. If the final link can't
find SDL3, link by hand with `-L<folder of the 32-bit libSDL3.so>`. Windows is
a cross-build from Linux with an xwin SDK (`--windows-xwin <sdk>`, then
`ninja windows`). See port/linux/README.md for MCC detection (the game finds
Steam's MCC by itself, or set `paths.content` in config.toml).

## Testing

`tools/h2/run-level.sh` runs a level headless with screenshots:

    CE_MAPS=<folder of Halo CE maps> MAP=zanzibar BOTS=3 \
      tools/h2/run-level.sh zan 120 "L900:@shot zan1;L1200:@orbit 0 3 180 -12;L1210:@shot zan2"
    CAMPAIGN=1 CE_MAPS=... MAP=03a_oldmombasa tools/h2/run-level.sh outskirts 150 "L600:@shot start"

It prints the assert count; logs and shots land in `runs/<name>/`. The
"@" test commands (`@shot`, `@orbit`, `@tvs`, `@weapon`, `@biped`, `@autoplay`,
...) are in `source/main/main.c`; plain commands are Halo console commands.
Useful switches are named in the code as `HALO_H2_*` environment variables.

Please attach before/after screenshots (and MCC's, for visual work) to your
pull request.

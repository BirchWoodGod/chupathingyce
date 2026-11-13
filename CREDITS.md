# Credits

This port stands on a lot of other people's work:

- **Bungie** made Halo: Combat Evolved and Halo 2. Halo is a trademark of Microsoft.
- **[punpckhdq/halo](https://github.com/punpckhdq/halo)**: the decompilation
  of the Xbox build 2342 (`cachebeta.exe`, SHA-256
  `4cc87b45f721270392a96f1674ed2b5cd4a7bb4355faeab4531d1cf1884d9520`),
  including the decompiled Xbox libraries in `libs/` (Direct3D 8, the C
  runtime, XAPI, Bink).
- **[bnunu/halo-1](https://github.com/bnunu/halo-1)**: the fork of that
  decompilation the native port starts from.
- **[OpenCommunityEdition/OpenCE](https://github.com/OpenCommunityEdition/OpenCE)**
  (formerly halo-ce-universal):
  the native Linux, Windows and Android port this repository is built on:
  the platform layer, the OpenGL renderer the Vita renderer is modelled on,
  the distributed netcode, system link over the internet, the server
  browser of public games (signed listings, password-protected games, its
  Players and Rules lines), the PC menus' multiplayer screens (Server
  Browser, Server Setup, the password and Direct Link screens and their
  header art, read with [Expat](https://libexpat.github.io)), the map
  validator, multiplayer fixes, and much more.
  This port's own [PC version](docs/PLAYER-GUIDE.md#pc-version) builds from this tree
  (`port/linux`, `port/windows`; `port/android` too, each with its own
  README). For Halo PC's own maps and the PC community's servers, see
  OpenCE. Campaign co-op over the
  network is theirs too (xshxdex98's and MrBruh's work: `network_coop.c`,
  `coop_spectate.c`, `coop_scripts.c`, `network_actors.c`), brought in with
  its commits' history and authors. Your own legs in first person
  (`first_person_legs.c`, `object_mesh.c`) are OpenCE's too.
- **[bnunu/halo-ce-universal](https://github.com/bnunu/halo-ce-universal)**
  (Jonas Volman): the Halo Custom Edition and OpenSauce map loader and its
  conversions (`port/linux/game/cache_file_formats.c`,
  `custom_edition_*.c`, `docs/custom_edition_caches.md`), which the
  custom maps work builds on.
- **[DamnationCE](https://github.com/xshxdex98/DamnationCE)** by xshxdex98
  (CC0), the OpenCE fork: Custom Edition models of up to 64 nodes drawn a
  part's own nodes at a time, and other Custom Edition map fixes, brought
  over from it (each commit says which).
- **[Invader](https://github.com/SnowyMouse/invader)** by SnowyMouse: the
  tag definitions `port/linux/src/tag_layouts.h` is generated from (by
  `tools/gen_tag_layouts.py`), which let the port relocate the maps' tags.
- **[Chimera](https://github.com/SnowyMouse/chimera)** by SnowyMouse
  (GPL-3.0-only): its list of the Custom Edition maps made around Halo PC's
  own behaviour (`port/linux/game/custom_edition_behaviours.inc`, generated
  from its `map_hacks_config.json`) and what it found of Halo PC's HUD
  scaling, brought over by DamnationCE.
- **[Xita](https://github.com/Xita-Project/xita)**: the earlier work on running Halo on the Vita, whose
  findings (the register combiner translation, the GPU and threading
  lessons, the tools) went into this port.
- **[Bruno Santana](https://github.com/YoshiroSan)**: his modified build of this port showed the Vita's
  fourth core running helper work, frame interpolation at 60 fps and more
  graphics settings, which 1.1.0's are built after.
- **iamhaller**: the networking work online play started from.
- **Vita homebrew** the game relies on or recommends:
  [VitaShell](https://github.com/TheOfficialFloW/VitaShell) by TheFloW,
  [ShaRKF00D](https://github.com/Rinnegatamante/ShaRKF00D) by Rinnegatamante,
  [CapUnlocker](https://github.com/GrapheneCt/CapUnlocker) by GrapheneCt
  (the fourth core) and [PSVshell](https://github.com/Electry/PSVshell) by
  Electry.
- **Will Turnbow**: the free Halo fan font the PROJECT ARK wordmark is set in.
- **Project Ark, the PS Vita port and the Halo 2 work**: BirchWoodGod.

### Testers

Thank you to everyone who played the releases, betas and test builds on
their own Vitas and reported what they found, with crash dumps, logs, saves
and screenshots:
[BlazeRed17](https://github.com/BlazeRed17), [ItsSamStone](https://github.com/ItsSamStone), [Benixio](https://github.com/Benixio), [DuckiEXP](https://github.com/DuckiEXP), [5ackwood](https://github.com/5ackwood), [Andiweli](https://github.com/Andiweli), [maler82](https://github.com/maler82), [rbxshh](https://github.com/rbxshh), [nxble6](https://github.com/nxble6), [LordLavaLamp](https://github.com/LordLavaLamp), [KiddRwxSsj](https://github.com/KiddRwxSsj), [GrookyGamez](https://github.com/GrookyGamez), [aguy4809-art](https://github.com/aguy4809-art), [iamayod](https://github.com/iamayod); **CallumBlackGames**, for the first two-Vita multiplayer video; and
**psvita_dude** and the testers on Discord. Many of the fixes in 1.0.1 to
1.1.0 exist because of your reports.

Libraries and tools: [VitaSDK](https://vitasdk.org),
[SDL3](https://github.com/libsdl-org/SDL) (desktop builds),
[tomlc17](https://github.com/cktan/tomlc17),
[KCP](https://github.com/skywind3000/kcp),
[Monocypher](https://monocypher.org) (the server browser's signatures and
password keys),
[TLSF](https://github.com/mattconte/tlsf) by Matthew Conte (the Vita's
shader compiler's heap, and the Ogg Vorbis decoder's),
[Tremor](https://gitlab.xiph.org/xiph/tremor) and
[libogg](https://gitlab.xiph.org/xiph/ogg) by Xiph.Org (Halo Custom
Edition maps' Ogg Vorbis sounds),
[Expat](https://libexpat.github.io) (the PC menus' files),
[Mbed TLS](https://github.com/Mbed-TLS/mbedtls),
[miniupnpc](https://github.com/miniupnp/miniupnp),
[libmspack](https://github.com/kyz/libmspack) by Stuart Caie (LGPL 2.1:
Halo Custom Edition's resource maps out of its installer),
[FFmpeg](https://ffmpeg.org)'s WMA decoder (LGPL 2.1 or later,
`port/third_party/ffmpeg-wma`: Halo 2's main menu music),
[zlib](https://zlib.net),
[libdeflate](https://github.com/ebiggers/libdeflate) by Eric Biggers (MIT:
Halo 2's maps inflated as a level is made),
[musl](https://musl.libc.org)'s math functions,
[Jolt Physics](https://github.com/jrouwe/JoltPhysics) by Jorrit Rouwe (MIT),
[Opus](https://opus-codec.org) and CELT by Xiph.Org,
[Zstandard](https://github.com/facebook/zstd),
the [LZMA SDK](https://www.7-zip.org/sdk.html) by Igor Pavlov,
[QR Code generator](https://github.com/nayuki/QR-Code-generator) by Project Nayuki,
[extract-xiso](https://github.com/XboxDev/extract-xiso),
[FFmpeg](https://ffmpeg.org) (GPL v3, inside the Windows install tool) and
[PyInstaller](https://pyinstaller.org) (which packs it), and
[Vita3K](https://vita3k.org) for testing.

See [LICENSE](LICENSE), [LEGAL.md](LEGAL.md) and the [License section of the README](README.md#license) for the licences. Something missing or wrong here? Open an issue or tell us on Discord.

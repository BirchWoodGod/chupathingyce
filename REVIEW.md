# PR review: all open upstream PRs, 2026-12-03

Every open upstream PR (24) tested against upstream main `69d7c1f37` on Linux (clang 23).
PR heads are on this fork as `pr/<number>-<name>`; this branch, `review/all-prs`, is main
with every PR that merges cleanly merged in, oldest first, drafts last.

How each PR was tested (merged onto main, as the merge queue would):

- **Merge**: `git merge-tree` against main. Four PRs whose only conflicts were trivial
  (1783, 2025, 2177, 2244) were resolved locally just to test them; those resolutions are not
  pushed anywhere and the PRs still need a rebase.
- **Build**: `python3 configure.py && ninja -j8 linux64`.
- **CI tests**: the list in `.github/actions/linux-tests` (console gates, linux port, server
  control, Delta docs, host fuzz, ce client, render device, rd lower, call trace, draw hash forms)
  plus `tools/test_port_config.py`. Main itself fails 2 of them here, so they don't count against PRs:
  `test_linux_port.py::test_p2p_signatures_and_listings` and `test_ce_client[ce_input_test]`
  (clang 23's `-Wunused-but-set-global` under `-Werror`). 2 more are skipped (need retail maps).
- **Neutrality**: `tools/port_neutrality_check.py --base main --head <merge>` (32-bit units).
  "Game units differ" is expected for a PR that changes game code, but those need a real
  `ninja xbox` before queueing.
- **Not possible here**: 32-bit `ninja linux` (no 32-bit SDL3 to link) and `ninja xbox`
  (no Xbox SDK). Every PR touching source/ or shared port/ code needs ninja xbox (Milenko/teammate).

## Results

Totals: 10 merge cleanly and are ready (5 non-draft, 5 drafts), 6 are the bots stack (drafts, clean,
to land in order), 8 need a rebase (4 small: 1783, 2025, 2177, 2244). Every PR that could be merged
onto main builds, and none of them fails a CI test that main passes.

| PR | Author | Draft | Size | Merge onto main | Linux 64-bit build | CI tests | Neutrality (32-bit units) | Verdict |
|---|---|---|---|---|---|---|---|---|
| 1369 | thelinkin3000 | yes | +19/-3, 1 files | clean | ok | pass (only main's 2 known failures) | 862/863; platform: browser_screen; needs ninja xbox (Milenko/teammate) | ready to merge once out of draft |
| 1409 | FractumSeraph | no | +392/-23, 10 files | clean | ok | pass (only main's 2 known failures) | 857/863; game units differ: rasterizer_xbox, rasterizer_xbox_vertex_shaders_runtime; platform: browser_screen, loading_screen, d3d8_gl, nv2a_vsh; needs ninja xbox (Milenko/teammate) | ready to merge after ninja xbox (adds two functions to game units, intended) |
| 1651 | MrMilenko | yes | +492/-2, 10 files | conflict: `tools/test_port_config.py`, `tools/tests/port_config_test.c` | not run (conflict) | not run (conflict) | not run (conflict) | needs rebase (2 test files); also conflicts with upstream PR 1741 in network_server_manager.c |
| 1688 | JizzyRivers | no | +174/-15, 6 files | conflict: `.github/workflows/build.yml`, `docs/ci.md` | not run (conflict) | not run (conflict) | not run (conflict) | needs rebase (build.yml, docs/ci.md) |
| 1741 | MrMilenko | no | +270/-242, 142 files | conflict: `.github/workflows/build.yml`, `docs/ci.md`, `port/linux/host/tests/events_test.c`, `port/linux/src/d3d8_gl.c`, `server/tests/bans_test.c`, `server/tests/roles_test.c` +26 more | not run (conflict) | not run (conflict) | not run (conflict) | needs rebase (large: 33 files, 19 of them deleted on main); conflicts with upstream PR 1651 |
| 1745 | BirchWoodGod | yes | +95/-16, 6 files | clean | ok | pass (only main's 2 known failures) | 859/863; game units differ: input_abstraction; platform: chat, forge, forge_menu; needs ninja xbox (Milenko/teammate) | ready once out of draft, after ninja xbox (input_abstraction.c); merge after upstream PR 2341 (same forge files, merges clean) |
| 1772 | BirchWoodGod | yes | +112/-25, 3 files | clean | ok | pass (only main's 2 known failures) | 862/863; platform: forge; needs ninja xbox (Milenko/teammate) | ready to merge once out of draft (forge.c, merges clean with 1745 and 2341) |
| 1783 | BirchWoodGod | yes | +1315/-50, 17 files | conflict: `port/linux/game/lua_scripting.c` (trivial; resolved locally to test) | ok | pass (only main's 2 known failures) | 859/863; game units differ: render_objects; platform: lua_scripting, port_config, settings_rows; needs ninja xbox (Milenko/teammate) | needs rebase (trivial: keep both lines in lua_scripting.c); then ninja xbox (render_objects.c); draft |
| 1838 | MrMilenko | yes | +82/-2, 5 files | clean | ok | pass (only main's 2 known failures) | 862/863; platform: port_config; needs ninja xbox (Milenko/teammate) | ready to merge once out of draft |
| 2025 | Sheepdog-01 | no | +24/-0, 2 files | conflict: `tools/test_console_tag_refs.py` (trivial; resolved locally to test) | ok | pass (only main's 2 known failures) | 862/863; game units differ: hs_compile; needs ninja xbox (Milenko/teammate) | needs rebase (trivial: main deleted tools/test_console_tag_refs.py, drop the edit); then ninja xbox (hs_compile.c) |
| 2135 | JizzyRivers | no | +29/-2, 3 files | clean | ok | pass (only main's 2 known failures) | 861/863; game units differ: cache_files, tag_groups; needs ninja xbox (Milenko/teammate) | ready to merge after ninja xbox (cache_files.c, tag_groups.c: the fix itself) |
| 2176 | BirchWoodGod | no | +121/-114, 24 files | clean | ok | pass (only main's 2 known failures) | 863/863 | ready to merge (all 863 units identical) |
| 2177 | BirchWoodGod | no | +122/-4, 5 files | conflict: `tools/ci_test_buckets.txt`, `tools/test_ark_mode.py` (trivial; resolved locally to test) | ok | pass (only main's 2 known failures) | 863/863 | needs rebase (trivial: main deleted ci_test_buckets.txt and test_ark_mode.py, drop the edits); then 863/863 identical |
| 2204 | MrMilenko | no | +311/-87, 17 files | conflict: `docs/settings.md`, `port/linux/README.md`, `port/linux/src/port_config.c`, `port/linux/src/settings_rows.c`, `tools/test_metal_ask.py`, `tools/test_port_config.py` | not run (conflict) | not run (conflict) | not run (conflict) | needs rebase (6 files: settings, port_config.c, settings_rows.c, tests); touches the same settings files as 8 other PRs |
| 2244 | BirchWoodGod | no | +41/-7, 3 files | conflict: `port/linux/game/network_test.c` (trivial; resolved locally to test) | ok | pass (only main's 2 known failures) | 861/863; platform: network_test, port_config; needs ninja xbox (Milenko/teammate) | needs rebase (network_test.c: wrap main's new lobby-less hosting in the PR's else branch); then ready |
| 2265 | BirchWoodGod | yes | +1594/-57, 5 files | clean | ok | pass (only main's 2 known failures) | 860/863; game units differ: damage; platform: mpbots, port_config; needs ninja xbox (Milenko/teammate) | ready once out of draft, after ninja xbox (damage.c); bots stack part 3 |
| 2267 | BirchWoodGod | yes | +1183/-27, 2 files (stacked on birchwood-bots-fight) | clean | ok | pass (only main's 2 known failures) | 860/863; game units differ: damage; platform: mpbots, port_config; needs ninja xbox (Milenko/teammate) | ready after upstream PR 2265 (stacked); draft |
| 2273 | BirchWoodGod | yes | +1677/-30, 4 files (stacked on birchwood-bots-items) | clean | ok | pass (only main's 2 known failures) | 859/863; game units differ: damage; platform: ai_nav, mpbots, port_config; needs ninja xbox (Milenko/teammate) | ready after upstream PR 2267 (stacked); draft |
| 2274 | BirchWoodGod | yes | +644/-34, 1 files (stacked on birchwood-bots-vehicles) | clean | ok | pass (only main's 2 known failures) | 859/863; game units differ: damage; platform: ai_nav, mpbots, port_config; needs ninja xbox (Milenko/teammate) | ready after upstream PR 2273 (stacked); draft |
| 2275 | BirchWoodGod | yes | +4192/-28, 8 files (stacked on birchwood-bots-shortcuts) | clean | ok | pass (only main's 2 known failures) | 859/863; game units differ: damage; platform: ai_nav, mpbots, port_config; needs ninja xbox (Milenko/teammate) | ready after upstream PR 2274 (stacked); draft |
| 2281 | BirchWoodGod | yes | +23/-0, 2 files (stacked on birchwood-bots-tactics) | clean | ok | pass (only main's 2 known failures) | 858/863; game units differ: damage; platform: ai_nav, mpbots, port_config, settings_rows; needs ninja xbox (Milenko/teammate) | ready after upstream PR 2275 (stacked); draft |
| 2341 | BirchWoodGod | no | +1201/-46, 9 files | clean | ok | pass (only main's 2 known failures) | 859/863; platform: forge, forge_ai_tags, forge_menu, port_config; needs ninja xbox (Milenko/teammate) | ready to merge (platform units only) |
| 2355 | MrMilenko | no | +88/-16, 5 files | clean | ok | pass (only main's 2 known failures) | 860/863; game units differ: ui_widget_event_handler_functions; platform: opensauce_session, port_config; needs ninja xbox (Milenko/teammate) | ready to merge after ninja xbox (ui_widget_event_handler_functions.c) |
| 2424 | MrMilenko | yes | +1685/-48, 19 files | clean | ok | pass (only main's 2 known failures) | 856/863; platform: browser, delta, delta_peer, delta_peer_game, p2p, p2p_lobby, p2p_signal; needs ninja xbox (Milenko/teammate) | ready to merge once out of draft (platform units only: Delta/p2p) |

## Conflicts between PRs

- **The 20 PRs that merge onto main (16 clean plus the 4 trivially resolved) also merge with each other in every pair and all together.**
  They overlap in files without conflicting: `port_config.c` (13 PRs), `port/linux/README.md`,
  `docs/settings.md`, forge (1745, 1772 and 2341 share `forge.c` and `docs/forge.md`),
  `browser_screen.c` (1369, 1409).
- **1651 x 1741**: real conflict in `source/networking/network_server_manager.c` (both Milenko's).
- **1741** also overlaps 1409 (`d3d8_gl.c`), 1838 (`sdl_platform.c`), 2135 (`cache_files.c`), 2424
  (`browser.c`) and 1688 (`build.yml`, `docs/ci.md`; 1688 and 1741 merge cleanly with each other).
- **2204** (bgfx default) touches the settings files that 8 other PRs also touch. After its rebase,
  check it against 1783, 1838, 2244, 2341, 2355 and the bots stack again.
- Bots stack 2265 to 2281: each is based on the one before it. Testing 2267 also tests 2265, and so on.

## Combined branch (this branch)

16 clean PRs merged in this order: 1409, 2135, 2176, 2341, 2355, then drafts 1369, 1745, 1772, 1838,
2265, 2267, 2273, 2274, 2275, 2281, 2424. No conflicts. Linux 64-bit build ok; CI tests: only main's
2 known failures; test_port_config ok. Neutrality 836/863: game units cache_files, input_abstraction,
ui_widget_event_handler_functions, damage, rasterizer_xbox, rasterizer_xbox_vertex_shaders_runtime,
tag_groups (the same units the single PRs change, nothing new from combining them).

## Recommended merge order

1. **Ready now:** 2176 (Ark credits, 863/863), then 2341 (Forge full list).
2. **Ready after ninja xbox:** 2135 (hud tag lookup fix), 1409 (loading screen), 2355 (OpenSauce co-op).
3. **Trivial rebases, then merge:** 2177 (after 2176), 2025 (then ninja xbox), 2244.
4. **2204** (bgfx default for 0.9.3) after its rebase. It's next because the most PRs share files with it.
   Then 1651, 1688, and **1741 last** (largest rebase; also conflicts with 1651).
5. **Drafts, once their authors mark them ready:** 1369, 1838, 2424, 1772, then 1745 (after 2341 and
   1772, same forge files), 1783 (trivial rebase, ninja xbox), and the bots stack in order:
   2265, 2267, 2273, 2274, 2275, 2281 (2244 first).

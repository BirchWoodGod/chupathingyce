# Halo 2 full-map sweep with no level file (feat/h2-remove-builder, the flip on)

Branch feat/h2-remove-builder (f6330f8c7 + the flip 2dc390db8 + 06ba370f3), Nov 4 2026. Every map with
HALO_H2_DIRECT, HALO_H2_HUD_AT_LOAD and HALO_H2_MENU_AT_LOAD on by default: no <level>.map or side file.

- Harness: gxm-null (the Vita's render path, no drawing), Vita memory (h2rest-runs/run.sh pattern:
  HALO_H2_WINDOW_LIMIT_KB=27000, HALO_H2_BUILD_HEAP_MB=52), a fresh card each run (no halo2/levels: kit
  and emblems made at the first start). MP: slayer, 3 bots, 45 s. Missions: map_name, the intro skipped
  (@skip x3), game_won at tick 900 (the next mission made and loaded), 100 s.
- Vita3K: this branch's VPK, two profiles (Vita3K-h2hudmenu, -h2hudmenu2) on Xvfb :190, `@shot play` at
  tick 600 (about 20 s in), 600 s at most, same kit across runs. Run with two instances at once, before the
  one-emulator-a-lane rule, on a host at load 40-59: its times are RELATIVE ONLY (a real Vita made Zanzibar
  directly in 109 s, about 20x Vita3K's, on 9695e8ac4). Pass/fail and memory are the main columns.
- Budget: the real Vita's C heap is 48 MB (49152 KB; the game holds ~20 MB of it before a level) and its
  free user RAM 60-100 MB (h2_build_heap.h), the harness's builder's heap room 52 MB standing in for it.
  "NEAR" marks a map whose make peaks at 50 MB or more of user RAM (harness or Vita3K), or whose C heap
  reaches 40 MB on Vita3K or 60 MB on the harness (which has no cap: every mission spills the builder's
  heap into it). A real Vita ran out of memory (user RAM + C heap) on 03a_oldmombasa on 9695e8ac4: every
  mission here is NEAR on both, and six MP maps on user RAM (cyclotron, dune, foundation, needle,
  waterworks, zanzibar: 53-58 MB on Vita3K).
- Logs and shots: ~/halo-test-out/h2sweep/{harness,v3k}/<map>.{log,bmp}; levels deleted after each run.
- Columns: tags KB = the level's tags; user RAM = the build's own heap peak; C heap max = the largest
  "memory:" line; next level = the mission game_won moved to and its make; make s = "made directly in";
  loading ms = Vita3K's "h2 loading: up"; the last column the first notable line (informational when
  the map passes).

## Re-run: the five failed missions and 03a -> 03b on 1.2.0 9f3fa539e + the flip (Nov 4, late)

Vita3K, ONE instance, profile Vita3K-h2hudmenu, this branch rebased on 9f3fa539e (the world read in the
builder's heap, the precache let-go fix) with fix/h2-direct-sweep 5cf2bd95d cherry-picked: without it
every direct make segfaulted on 9f3fa539e (the derived bitmaps' held tail copied from a NULL pixel pointer
in a checks-off make - Zanzibar on the harness, 00a on Vita3K). The world lane's ba000a793 (1.2.0
1ebfe5376) fixes it the same way; 5cf2bd95d dropped. GATE OK on that combination (the gate now has
direct runs). Shots: tick 600 of the mission (00a: of 01a, which
00a's skip wins into), 03a's next mission 120 s after its game_won.

| mission | Vita3K | make s | make's user RAM peak KB | C heap max KB (of 48 MB) | loading ms | budget |
|---|---|---|---|---|---|---|
| 00a_introduction -> 01a_tutorial | PASS (01a reached, shot) | 5.0 / 2.8 | 50370 / 61163 | 25022 | 6360 / 4348 | NEAR: user RAM |
| 01b_spacestation | PASS x2 (a first run FAILED: see below) | 8.4 | 58103 | 28402 | 10624 | NEAR: user RAM |
| 06a_sentinelwalls | PASS (shot after the skip's revert and BSP switch) | 9.3 | 64168 | 27420 | 12534 | NEAR: user RAM |
| 06b_floodzone | PASS | 8.6 | 65335 | 29032 | 10654 | NEAR: user RAM |
| 07a_highcharity | PASS | 12.3 | 67473 | 28699 | 14686 | NEAR: user RAM |
| 03a_oldmombasa -> 03b_newmombasa | PASS (03b made and ready, shot) | 9.6 / 8.3 | 66673 / 95713 | 28004 | 12645 / 10294 | OVER: 03b's make 95.7 MB of user RAM |

- 6 of 6 pass; the C heap stays under 30 MB of the Vita's 48 everywhere (the world read in user RAM).
- User RAM is the risk: every make peaks at 50-67 MB, and 03b's - made right after 03a's play, at a
  level change - at 95.7 MB (Vita3K's room is 134 MB; a real Vita has 60-100 MB free). The real Vita ran
  out of memory on 03a at 9695e8ac4. h2loadH / h2world: the make's peak, most of all at a level change.
- 01b's first run failed before any Halo 2 code: the C heap's figures were garbage from the start
  ("C heap 1140888 KB in use", art.xml read as "<V$r...gradient>" at 1.2 s), then "no memory to make
  the pack". Two runs after it passed; a one-off of that Vita3K session, not reproduced.

## Result

- Harness: 40 of 40 PASS (25 MP + 15 missions), 0 exceptions, 0 asserts; 13 of 15 missions changed level
  (06a_sentinelwalls: game_won did not move on there; 08b_deltacontrol is the last).
- Vita3K: 35 of 40 PASS; all 25 MP maps PASS with the HUD on screen; 5 missions FAIL (below).

## Failures, by cause and owning lane

1. **The world's BSP does not fit the tag cache on the Vita (textures/memory -> h2world, with h2rest's tag
   cache sizing)** - 01b_spacestation, 06b_floodzone, 07a_highcharity. Vita3K only (the harness reads every
   one): "h2 world: <map>: its world not read (out of memory for the map's tags (the BSP)): the level's own
   drawn", then "bsp switch: -1 to -1 (REFUSED)" and "Couldn't load <name>: its Halo 2 map cannot be read"
   (06b, 07a), or an emulator trap at that BSP switch (01b, core dumped). The direct make put 30-34 MB of
   tags in the 45056 KB large tag cache; the Vita3K window had 36 KB free. 07a also: 93 "bitmap ... cannot
   be read; memory window 0 KB in use" from textures.dat during the make, and its texture streaming took
   13.7 s.
1b. **A BSP switch after a revert reads a damaged collision BSP (-> h2world)** - 06a_sentinelwalls,
   Vita3K only: @skip reverts the game state (tick 60) and switches BSP; "h2 world: 06a_sentinelwalls: its
   world not read (its collision BSP is damaged): the level's own drawn" (C heap 40.4 MB then), and the
   game then runs at a frame every 5 s with no world - no shot by 600 s.
2. **A level change hangs in the next mission's direct make (sink/loader -> h2rest)** - 00a_introduction:
   @skip ends the intro, 00a is won and 01a_tutorial's direct make starts (25.4 s) - no frame is presented
   after that (watchdog every 8 s, killed at 600 s). 01a alone passes on Vita3K (5.6 s make), and the same
   change passes on the harness (1.1 s): a Vita-only hang in a direct make started by a level change.
3. **Make/load time (-> h2loadH)** - every map makes on every load: Vita3K MP 8.9-16.0 s make and 12.6-36.5 s
   loading screen (headlong 36.1 s, street_sweeper 36.5 s, needle 33.5 s, waterworks 28.7 s, highplains
   27.8 s); missions 5.6-23.2 s make. Not a failure by itself; the built level loaded in ~2-4 s.
4. **The build's own heap over its room on missions (-> h2loadH / h2world)** - harness, every mission: the
   52 MB room is full (peak 53 MB) and 544-33017 allocations "it had no room for" go to the C heap (C heap
   71-79 MB on the harness, which has no cap; the Vita's is 48 MB). It passes here; on a Vita it is the
   same pressure as cause 1.
5. **Held after the make (-> h2rest)** - every direct make leaves 0.9-1.8 MB "still held" in the build's
   heap and 10-19 MB of its blocks kept, through the play.

Causes 1, 1b and 2 were not run against a built level on Vita3K (whether they are new with the direct level
is not known; the harness passes them all).

No sun/kit/net (h2efg) or decal (effects) failure showed up in this sweep: kit and emblems were made on
every fresh card, and no map failed on a decal.

## Table

| map | kind | harness | Vita3K | budget | tags KB | user RAM peak KB (harness / Vita3K) | C heap max KB (harness / Vita3K) | exc/asserts | next level | make s (harness / Vita3K, relative) | loading ms (Vita3K) | shot | first failure line |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ascension | mp | PASS | PASS | ok | 15992 | 26020 / 26020 | 49045 / 25919 | 0/0 | - | 1.5 / 8.9 | 12831 | yes | h2 texture streaming: 536 textures' bases (64 px and under; 311 small ones whole) resident, 1769 KB of 8192 KB read in 49 ms; 8897 KB of detail stream |
| backwash | mp | PASS | PASS | ok | 17208 | 30183 / 30182 | 49374 / 25942 | 0/0 | - | 1.6 / 9.3 | 13926 | yes | h2 texture streaming: 528 textures' bases (64 px and under; 295 small ones whole) resident, 1737 KB of 8192 KB read in 65 ms; 10499 KB of detail strea |
| beavercreek | mp | PASS | PASS | ok | 16164 | 28319 / 28319 | 49515 / 26178 | 0/0 | - | 1.7 / 10.0 | 14703 | yes | h2 texture streaming: 540 textures' bases (64 px and under; 313 small ones whole) resident, 1794 KB of 8192 KB read in 105 ms; 9343 KB of detail strea |
| burial_mounds | mp | PASS | PASS | ok | 17296 | 28722 / 28721 | 48682 / 25035 | 0/0 | - | 1.6 / 9.2 | 13701 | yes | h2 texture streaming: 535 textures' bases (64 px and under; 314 small ones whole) resident, 1729 KB of 8192 KB read in 45 ms; 8174 KB of detail stream |
| coagulation | mp | PASS | PASS | ok | 17436 | 28777 / 28777 | 49282 / 24605 | 0/0 | - | 1.9 / 12.1 | 17923 | yes | h2 texture streaming: 559 textures' bases (64 px and under; 322 small ones whole) resident, 1872 KB of 8192 KB read in 114 ms; 9691 KB of detail strea |
| colossus | mp | PASS | PASS | ok | 16404 | 28767 / 28767 | 49220 / 25375 | 0/0 | - | 1.5 / 9.2 | 13466 | yes | h2 texture streaming: 522 textures' bases (64 px and under; 303 small ones whole) resident, 1707 KB of 8192 KB read in 44 ms; 8887 KB of detail stream |
| containment | mp | PASS | PASS | ok | 18556 | 29868 / 29867 | 49453 / 25770 | 0/0 | - | 1.9 / 11.8 | 17056 | yes | h2 texture streaming: 573 textures' bases (64 px and under; 340 small ones whole) resident, 1844 KB of 8192 KB read in 55 ms; 8700 KB of detail stream |
| cyclotron | mp | PASS | PASS | NEAR: user RAM | 17596 | 45679 / 58138 | 49615 / 26221 | 0/0 | - | 2.1 / 12.4 | 18236 | yes | h2 texture streaming: 624 textures' bases (64 px and under; 340 small ones whole) resident, 2231 KB of 8192 KB read in 171 ms; 13572 KB of detail stre |
| deltatap | mp | PASS | PASS | ok | 17204 | 28325 / 28324 | 49519 / 26127 | 0/0 | - | 2.6 / 10.8 | 16221 | yes | h2 texture streaming: 546 textures' bases (64 px and under; 306 small ones whole) resident, 1805 KB of 8192 KB read in 151 ms; 10085 KB of detail stre |
| derelict | mp | PASS | PASS | ok | 17024 | 33075 / 33074 | 49386 / 26062 | 0/0 | - | 2.9 / 10.9 | 16567 | yes | h2 texture streaming: 591 textures' bases (64 px and under; 296 small ones whole) resident, 2131 KB of 8192 KB read in 131 ms; 15598 KB of detail stre |
| dune | mp | PASS | PASS | NEAR: user RAM | 18656 | 44571 / 57030 | 49567 / 25912 | 0/0 | - | 2.5 / 13.3 | 19223 | yes | h2 texture streaming: 570 textures' bases (64 px and under; 329 small ones whole) resident, 1861 KB of 8192 KB read in 155 ms; 9210 KB of detail strea |
| elongation | mp | PASS | PASS | ok | 15684 | 26955 / 26955 | 49203 / 25560 | 0/0 | - | 1.7 / 8.9 | 12605 | yes | h2 texture streaming: 554 textures' bases (64 px and under; 301 small ones whole) resident, 1756 KB of 8192 KB read in 58 ms; 10156 KB of detail strea |
| foundation | mp | PASS | PASS | NEAR: user RAM | 15128 | 40406 / 52865 | 49198 / 25305 | 0/0 | - | 2.3 / 11.1 | 15461 | yes | h2 texture streaming: 519 textures' bases (64 px and under; 286 small ones whole) resident, 1715 KB of 8192 KB read in 176 ms; 9293 KB of detail strea |
| gemini | mp | PASS | PASS | ok | 18240 | 30142 / 30142 | 49196 / 25846 | 0/0 | - | 3.5 / 16.0 | 23214 | yes | h2 texture streaming: 586 textures' bases (64 px and under; 327 small ones whole) resident, 1948 KB of 8192 KB read in 481 ms; 10118 KB of detail stre |
| headlong | mp | PASS | PASS | ok | 19648 | 42268 / 32283 | 49955 / 26572 | 0/0 | - | 2.4 / 14.8 | 36073 | yes | h2 texture streaming: 681 textures' bases (64 px and under; 364 small ones whole) resident, 2162 KB of 8192 KB read in 166 ms; 13283 KB of detail stre |
| highplains | mp | PASS | PASS | ok | 17940 | 40224 / 30239 | 49546 / 26163 | 0/0 | - | 1.9 / 11.3 | 27774 | yes | h2 texture streaming: 554 textures' bases (64 px and under; 279 small ones whole) resident, 1923 KB of 8192 KB read in 97 ms; 12069 KB of detail strea |
| lockout | mp | PASS | PASS | ok | 16208 | 27696 / 27695 | 48919 / 26100 | 0/0 | - | 1.7 / 9.3 | 13721 | yes | h2 texture streaming: 511 textures' bases (64 px and under; 295 small ones whole) resident, 1638 KB of 8192 KB read in 46 ms; 8621 KB of detail stream |
| midship | mp | PASS | PASS | ok | 16212 | 31568 / 31567 | 48929 / 25600 | 0/0 | - | 1.6 / 9.5 | 13817 | yes | h2 texture streaming: 536 textures' bases (64 px and under; 306 small ones whole) resident, 1736 KB of 8192 KB read in 50 ms; 9373 KB of detail stream |
| needle | mp | PASS | PASS | NEAR: user RAM | 19368 | 44354 / 56048 | 49588 / 26188 | 0/0 | - | 2.6 / 14.1 | 33462 | yes | h2 texture streaming: 595 textures' bases (64 px and under; 330 small ones whole) resident, 1863 KB of 8192 KB read in 157 ms; 10509 KB of detail stre |
| street_sweeper | mp | PASS | PASS | ok | 19836 | 40988 / 33031 | 49957 / 26561 | 0/0 | - | 2.4 / 14.3 | 36538 | yes | h2 texture streaming: 730 textures' bases (64 px and under; 402 small ones whole) resident, 2618 KB of 8192 KB read in 350 ms; 12721 KB of detail stre |
| triplicate | mp | PASS | PASS | ok | 18312 | 30135 / 30134 | 49267 / 24600 | 0/0 | - | 1.8 / 11.0 | 15640 | yes | h2 texture streaming: 618 textures' bases (64 px and under; 339 small ones whole) resident, 1915 KB of 8192 KB read in 81 ms; 11643 KB of detail strea |
| turf | mp | PASS | PASS | ok | 17300 | 28507 / 28506 | 49293 / 25375 | 0/0 | - | 1.7 / 9.7 | 13961 | yes | h2 texture streaming: 618 textures' bases (64 px and under; 337 small ones whole) resident, 1953 KB of 8192 KB read in 81 ms; 12725 KB of detail strea |
| warlock | mp | PASS | PASS | ok | 15864 | 27685 / 27684 | 49451 / 26115 | 0/0 | - | 1.9 / 9.6 | 13976 | yes | h2 texture streaming: 522 textures' bases (64 px and under; 287 small ones whole) resident, 1868 KB of 8192 KB read in 102 ms; 11896 KB of detail stre |
| waterworks | mp | PASS | PASS | NEAR: user RAM | 18808 | 48341 / 57640 | 49319 / 25923 | 0/0 | - | 2.7 / 12.6 | 28749 | yes | h2 texture streaming: 525 textures' bases (64 px and under; 293 small ones whole) resident, 1799 KB of 8192 KB read in 191 ms; 9826 KB of detail strea |
| zanzibar | mp | PASS | PASS | NEAR: user RAM | 16328 | 42648 / 55106 | 50126 / 26466 | 0/0 | - | 2.4 / 11.5 | 16295 | yes | h2 texture streaming: 639 textures' bases (64 px and under; 354 small ones whole) resident, 2196 KB of 8192 KB read in 213 ms; 12954 KB of detail stre |
| 00a_introduction | sp | PASS | FAIL | NEAR: C heap | 17804 | 48823 / 43703 | 71878 / 28777 | 0/0 | 01a_tutorial 1.1 s | 1.9 / 10.0 | 12796 | no | 25.403 h2 scripts: h2\00a_introduction (map left): calls of Halo 2's functions 3, no-ops 44, stand-ins ai 0 cinematic 0 sound 0 other 0; script sounds |
| 01a_tutorial | sp | PASS | PASS | NEAR: user RAM, C heap | 13472 | 53050 / 30441 | 70958 / 30087 | 0/0 | 01b_spacestation 3.3 s | 1.3 / 5.6 | 8196 | yes | h2 bipeds: crewman: its collision model not made: the stock one's |
| 01b_spacestation | sp | PASS | FAIL | NEAR: user RAM, C heap | 31064 | 53092 / 63574 | 78826 / 20389 | 0/0 | 03a_oldmombasa 3.5 s | 3.6 / 20.4 | - | no | 30.184 h2 world: 01b_spacestation: its world not read (out of memory for the map's tags (the BSP)): the level's own drawn |
| 03a_oldmombasa | sp | PASS | PASS | NEAR: user RAM, C heap | 26624 | 53091 / 54420 | 75468 / 34538 | 0/0 | 03b_newmombasa 3.0 s | 3.4 / 21.9 | 28246 | yes | h2 texture streaming: 931 textures' bases (64 px and under; 295 small ones whole) resident, 5457 KB of 8192 KB read in 421 ms; 51980 KB of detail stre |
| 03b_newmombasa | sp | PASS | PASS | NEAR: user RAM, C heap | 27216 | 53123 / 55130 | 78802 / 32905 | 0/0 | 04a_gasgiant 2.3 s | 3.2 / 20.9 | 27298 | yes | h2 bipeds: crewman: its collision model not made: the stock one's |
| 04a_gasgiant | sp | PASS | PASS | NEAR: user RAM, C heap | 22448 | 53134 / 55467 | 77276 / 31570 | 0/0 | 04b_floodlab 2.5 s | 3.0 / 14.3 | 17945 | yes | h2 bipeds: prophet_mercy: its collision model not made: the stock one's |
| 04b_floodlab | sp | PASS | PASS | NEAR: user RAM, C heap | 27348 | 53125 / 47793 | 75495 / 34857 | 0/0 | 05a_deltaapproach 2.9 s | 3.1 / 15.4 | 19365 | yes | h2 texture streaming: 617 textures' bases (64 px and under; 233 small ones whole) resident, 3332 KB of 8192 KB read in 277 ms; 29999 KB of detail stre |
| 05a_deltaapproach | sp | PASS | PASS | NEAR: user RAM, C heap | 28580 | 53111 / 59520 | 78662 / 32329 | 0/0 | 05b_deltatowers 2.8 s | 3.1 / 17.3 | 23365 | yes | h2 bipeds: regret_holo: its collision model not made: the stock one's |
| 05b_deltatowers | sp | PASS | PASS | NEAR: user RAM, C heap | 26252 | 53117 / 52764 | 76668 / 34624 | 0/0 | 06a_sentinelwalls 3.3 s | 3.0 / 17.3 | 22399 | yes | h2 bipeds: regret_holo: its collision model not made: the stock one's |
| 06a_sentinelwalls | sp | PASS | FAIL | NEAR: user RAM, C heap | 29012 | 53125 / 64533 | 75969 / 33499 | 0/0 | no | 3.1 / 20.4 | 26123 | no | 44.328 h2 world: 06a_sentinelwalls: its world not read (its collision BSP is damaged): the level's own drawn |
| 06b_floodzone | sp | PASS | FAIL | NEAR: user RAM, C heap | 33704 | 53119 / 67801 | 76912 / 20389 | 0/0 | 07a_highcharity 4.4 s | 3.2 / 19.0 | 23154 | no | 28.967 h2 world: 06b_floodzone: its world not read (out of memory for the map's tags (the BSP)): the level's own drawn |
| 07a_highcharity | sp | PASS | FAIL | NEAR: user RAM, C heap | 30096 | 53126 / 69106 | 74982 / 20390 | 0/0 | 08a_deltacliffs 2.5 s | 5.0 / 23.2 | 37746 | no | 42.616 h2 world: 07a_highcharity: its world not read (out of memory for the map's tags (the BSP)): the level's own drawn |
| 08a_deltacliffs | sp | PASS | PASS | NEAR: user RAM, C heap | 23064 | 53135 / 55496 | 75423 / 32841 | 0/0 | 07b_forerunnership 3.8 s | 2.8 / 14.6 | 19624 | yes | h2 texture streaming: 736 textures' bases (64 px and under; 262 small ones whole) resident, 4106 KB of 8192 KB read in 377 ms; 39131 KB of detail stre |
| 07b_forerunnership | sp | PASS | PASS | NEAR: user RAM, C heap | 23964 | 53088 / 56095 | 77189 / 33015 | 0/0 | 08b_deltacontrol 3.3 s | 4.0 / 18.8 | 23330 | yes | h2 bipeds: prophet_mercy: its collision model not made: the stock one's |
| 08b_deltacontrol | sp | PASS | PASS | NEAR: user RAM, C heap | 29988 | 53085 / 64681 | 71114 / 34686 | 0/0 | no | 3.8 / 19.7 | 25504 | yes | h2 bipeds: cortana: its collision model not made: the stock one's |

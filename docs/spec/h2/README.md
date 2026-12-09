# Halo 2 behaviour specs (clean-room, from the retail game) - index

Written by the spec agent from the H2 referee (retail Xbox Halo 2 from the owner's disc in xemu, observed through the
gdb stub; `work/oracle/h2/`). Builders implement from these files only. Plain rules and numbers; no code. Emulator
addresses appear only in `evidence.md`. Local only - not committed anywhere yet.

| File | Topic | Round |
|---|---|---|
| [ai-model.md](ai-model.md) | alert status scale and decay timings, target acquisition / squad knowledge, behaviour tree (table structure + observed names), switch rules | 1 |
| [ai-grunt.md](ai-grunt.md) | Grunt: vitality, speed, behaviour use, cover when hit, no flee on leader death (01b, Normal), plasma-pistol bursts/accuracy | 1 |
| [ai-elite.md](ai-elite.md) | Elite: vitality, shield recharge rate, shield-gone -> cover, search, plasma rifle/pistol bursts, accuracy | 1 |
| [ai-marine.md](ai-marine.md) | Marines and Johnson: cover as default stance, follow, weapon bursts, turret entry, seated damage factor | 1 |
| [ai-jackal-brute.md](ai-jackal-brute.md) | Jackals/Brutes: not observed yet (what was checked) | 1 |
| [combat-damage.md](combat-damage.md) | points per round, plasma x1.5 vs shields, x0.35 vs vehicles, spill-over, vitality table, death marks, headshot bounds | 1 |
| [weapons.md](weapons.md) | AI fire cadence per weapon: rounds per burst, intervals, pauses | 1 |
| [evidence.md](evidence.md) | traces, setups, tools, caveats, behaviour table dump, raw counts | 1 |

Conventions: ticks (30 a second), world units, Normal difficulty unless stated. Each rule: condition -> behaviour/value,
evidence key (E-n -> evidence.md), and "measured" (counted in traces) or "inferred". Rule IDs: R-AS/R-TK (model),
G-* (grunt), E-* (elite), M-* (marine), D-* (damage), W-* (weapons).

## Round 1 gaps (next spec round)
1. Behaviours never seen in 01b on Normal: grenade throw, flee/cower, berserk/charge, melee, dodge/dive, retreat,
   vehicle exit/driving. Need encounters that trigger them (03a/05a Grunts+Jackals with grenades, Elites charging on
   higher difficulty, Brutes in 06b-08a) and controlled tests (kill a leader with the player's weapon, break a shield).
2. Perception: sight/hearing ranges, view cone, reaction time vs distance (needs idle enemies the player can approach).
3. Target scoring between several targets.
4. Accuracy vs distance and difficulty; Legendary not run at all.
5. Shield recharge delay; exact headshot multiplier; melee damage; area damage falloff; reload/heat timings.
6. Jackals, Brutes, Elite ranks, Hunters, Flood, Sentinels.

The referee tooling that blocked some tests: the player in the 01b catwalk snapshot is unarmed and could not pick up a
weapon placed at his feet (scripted level state, or the pick-up needs another input) - a snapshot with an armed player
is needed for player-driven tests (leader kills, shield breaks, perception approach).

# Elite (character "elite", 01b Cairo Station, Normal) - spec round 1

Read `ai-model.md` first. Evidence keys: `evidence.md`. Elite Major / Spec-Ops / Spec-Ops commander were only seen idle
(03b start, 08b start); everything below is the minor "elite" of 01b.

## Vitality and shield
- E-V1 Body 30, shield 70 (Normal; max fields read 30 / 70; 6-point rounds take 0.0857 of the shield each). (E-6)
- E-V2 Shield recharge: once recharging, the shield rises at a constant 1/180 of full per tick (full in 180 ticks =
  6.0 s; 0.0056/tick in 30 of 30 recharges). The delay before recharge starts after damage is **not measured** (our
  test reset shields by hand; gap). (E-5)
- E-V3 Damage spills from shield to body with nothing lost: a 15-point round on 10 points of shield takes 10 from the
  shield and 5 from the body (7 cases; also 4+11, 3+12, 7+8, 9+6; BR 1+5, 3.5+2.5). (E-6)
- E-V4 An Elite's body reads -0.1667 (fraction) at death (n=20); i.e. -5 points; inferred clamp like the grunt's.

## Movement (measured)
- Moving speed median 2.0-2.1 wu/s, 90th percentile 2.53, top 2.6-2.9 wu/s (n=6059 fight ticks). Faster than grunts
  (1.76) and marines (2.06). (E-1)
- Fight approach +0.5..+1.06 wu/s toward the target; median distance to target in fight 4.5-6.8 wu (closer than grunts'
  7.5-9.2). (E-1)

## Rules
- E-R1 **Shield gone -> self-preservation/cover.** Elites entered self-preservation/cover only with the shield at 0
  (7 of 7 entries, body 0.23-0.8 at entry). In cover they back away (-0.4 wu/s relative to the target) and break line of
  sight (status 9 -> 6 or 4 in 35 of 106 cover ticks). (E-4, E-5)
- E-R2 **Pause with a drained shield.** From fight they drop into engage/wait (5) for a few ticks; 13 of 14 sampled
  entries had shield below 0.6 (4 at 0). Inferred: a "hold fire / reconsider" step that comes before cover. (E-1)
- E-R3 **Search.** Told about a target (status 4), an Elite goes engage/search/investigate and walks to the reported
  position at full speed (2.1 wu/s median); 14 of 15 fight starts after search happened when it saw the target (status
  8/9). (E-1)
- E-R4 **Firing - plasma rifle (AI).** Bursts of 6 rounds most often (49 of 136; 7: 33, 5: 15, 3: 11), 4-5 ticks
  between rounds (594 of 607), pause median 26 ticks (p25 23, p75 68, p90 99). In the 4 natural fights (marines as
  targets) pauses were longer: median 85. (E-1, E-5)
- E-R5 **Firing - plasma pistol (AI Elite).** Bursts 1-4 (3 most common), 6-8 ticks between rounds, pause median 38
  (p10 27, p90 75). (E-1)
- E-R6 **Accuracy (plasma rifle).** At Johnson's turret and marines 5-10 wu away: 227 of 453 bolts hit a unit (50 %),
  118 hit scenery in between (26 %). (E-5)
- E-R7 **Leader death (Elite as leader).** Grunts of the same wave did not flee (see ai-grunt.md G-R3). A second Elite
  near a dying Elite (0.5-1.9 wu) did not change behaviour in 4 of 5 cases; in 1 case it went search -> fight -> cover
  within 118 ticks (its shield was gone). (E-1, E-5)
- E-R8 Elites hop/jump a lot in this arena ("airborne" anim 16-67 ticks per fight) - level geometry (steps), not a
  dodge behaviour (no evade/dive animation seen for Elites). Grenades, melee, berserk, charge: **not seen** (gap).

## Gaps
Grenades, melee, charge/berserk (often tied to shield-break / ally death in Halo 2), dodging, Elite rank differences
(Major/Ultra/Spec-Ops), Legendary.

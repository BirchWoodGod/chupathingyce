# Combat damage rules (spec round 1, Normal)

Evidence keys: `evidence.md` (E-6 = damage table over 14 traces; each row pairs one damage event with the target's
shield/body change in the same tick, only ticks where exactly one damage event hit that target).

## 1. Points per round (measured)

| Damage source | vs shield | vs unshielded body | Samples |
|---|---|---|---|
| Battle rifle round | 6 | 6 | 123 shield / 31 body (Elite, Grunt, turret) |
| SMG round | 4.75 | 4.75 | 22 / 22 |
| Magnum round | 8 | 8 | 10 / 3 |
| Human turret (AP) round | 15 | 15 | 97 / 273 |
| Plasma pistol bolt (uncharged) | **7.35** | **4.9** | 87 / 34 |
| Plasma rifle bolt | **10.5** | **7.0** | 72 / 8 |

- D-1 **Plasma vs shields x1.5.** Both plasma weapons do 1.5x their body damage to shields (7.35 = 4.9 x 1.5,
  10.5 = 7.0 x 1.5) - measured on the player's shield and on Elite shields alike. Bullets do the same to shield and body.
- D-2 **Vehicles/turrets take plasma at x0.35.** The human turret (vehicle, body 50) took 1.715 per plasma-pistol bolt
  (4.9 x 0.35, 37 hits) and 2.45 per plasma-rifle bolt (7.0 x 0.35, 81 hits); bullets did their full 6 to it. Inferred:
  a material/armour factor of the target, not of the weapon.
- D-3 **No difficulty scaling seen for damage to the player on Normal**: plasma pistol 7.35 and plasma rifle 10.5 to the
  player's shield, the same as to an Elite's shield (85 and 72 hits). Legendary not measured.
- D-4 **Spill-over.** When a round takes more than the remaining shield, the rest goes to the body 1:1 (15-point turret
  rounds: 10+5, 9+6, 7+8, 4+11, 3+12; 6-point BR rounds: 1+5, 3.5+2.5). Nothing is lost or multiplied at the boundary.
- D-5 **Seated-unit protection (inferred).** Johnson seated in the turret took plasma at x0.75 or x0.5625 of body damage
  (see ai-marine.md M-V2). Cause not identified.

## 2. Vitality (measured, Normal)

| Unit | Body | Shield |
|---|---|---|
| Player (Master Chief) | 30 | 70 |
| Elite (minor, 01b) | 30 | 70 |
| Grunt | 25 | 0 |
| Marine / marine_female | 100 | 0 |
| marine_dress | 130 | 0 |
| Human turret (vehicle) | 50 | 0 |
| Johnson (01b, scripted) | 10 000 | 0 |

- D-6 Shield recharge rate: 1/180 of the full shield per tick (Elite, 30 of 30 recharges; the player's was not
  measured because the test kept it full). Recharge delay: not measured.
- D-7 Death marks: Grunts read body -0.2 and Elites -0.1667 (= -5 points) on the death tick, every time; the overkill of
  the killing hit is not stored (inferred clamp). Consequence: killing-hit sizes cannot be read from vitality.

## 3. Headshots (inferred, small samples)
- D-8 A single BR round removed an unshielded Elite with 0.95 body (28.5 points) - at least x4.75 of the 6-point round;
  single magnum rounds (5) and single BR rounds (2) killed full-health Grunts (25 points) - at least x3.1 and x4.2.
  These are consistent with a head-hit multiplier on bullets; the exact multiplier needs a controlled head/body test
  (gap). Plasma bolts never produced a one-shot kill.

## 4. Area damage and melee
- No AI grenade or melee in round 1. The only area damage seen is the scripted 01b door blast (frag-grenade explosion
  effect, 6 area events per run hitting 6 objects each) - see earlier rounds' xemu blast notes for the obstruction rule
  (one straight line, objects block); not re-measured here. Melee and area falloff: gaps.
- Collision damage: units falling ~10.8 wu took 30.25 points per impact (9 events, all on marines).

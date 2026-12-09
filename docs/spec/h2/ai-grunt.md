# Grunt (character "grunt", 01b Cairo Station, Normal) - spec round 1

Read `ai-model.md` first (status scale, behaviour names). Evidence keys: `evidence.md`.

## Vitality
- G-V1 Body 25, no shield (measured: hit by 6-point rounds goes 1.0 -> 0.76 -> 0.52 ...; max body field 25). (E-6)
- G-V2 A grunt's body reads -0.2 (fraction) on the death tick in every death (n=40+); inferred: the killing hit is
  applied, then the value is clamped/marked at -0.2 for dead grunts (overkill amount is not kept). (E-6)

## Movement (measured, frames on flat floor, not airborne)
- Moving speed: median 1.0-1.2 wu/s, 90th percentile 1.76-1.88 wu/s, top 2.15-2.3 wu/s (n=13 482 fight ticks). Higher
  single-tick values (6 wu/s) are knock-backs. (E-1)
- In fight they close distance: approach rate +0.85..+1.06 wu/s toward the target on average (median distance to target
  7.5-9.2 wu). (E-1)

## Behaviour use (approximate share of actor-ticks, 6 natural fights + 7 controlled)
| Stack | Share | What it looks like |
|---|---|---|
| idle (104/5) | ~20 % | walking out of the boarding craft, status 3 |
| engage/fight (14/15) | ~60 % | walk toward the target, fire plasma pistol in bursts |
| engage/search/investigate (14/34/35) | ~15 % | status 4: walk toward where the target was, turning |
| engage/search/look (14/34/36) | ~1 % | stop and turn left/right |
| engage/presearch/investigate (14/27/35) | ~1 % | status 6, short |
| engage/wait (14/5) | ~1 % | 2-40 ticks pauses |
| self-preservation/cover (42/43) | ~2 % (more when hurt) | after being hit at status 9 |

## Rules
- G-R1 **First reaction.** A grunt that sees a target itself goes idle -> fight; one told by a squad mate goes idle ->
  search/investigate (moves toward the reported position) and switches to fight on first sight (8 of 8 later fight
  entries came from search at status 8/9). (E-1)
- G-R2 **Take cover when hurt.** From fight, a grunt switches to self-preservation/cover after being hit while at status
  9: 13 of 14 sampled entries were from fight at status 9, the hit 3-18 ticks before. Body at entry was 0.4-1.0 (no
  threshold seen). It stays 8-140 ticks, then null (1 tick) -> emerge (1 tick) -> fight or search. (E-1, E-5)
- G-R3 **Leader death does not make 01b grunts flee (Normal).** 23 observed Elite deaths with live grunts of the same wave
  nearby (0.4-12 wu): no flee/cower behaviour ever started; grunts kept fighting or, if in cover, emerged within 8-12
  ticks and went back to fight (2 of 3 protected-grunt runs) . (E-1, E-5) - **inferred**: the flee trigger in Halo 2
  needs more than one leader death (e.g. a squad/morale condition or a character setting these 01b grunts lack). Gap G-g1.
- G-R4 **Firing (plasma pistol, AI).** Bursts of 3 rounds most often (41 of 62 bursts; 1: 11, 2: 10), 7-8 ticks between
  rounds in a burst (92 of 101), pause between bursts median 45 ticks (p10 27, p90 65). (E-1, holder-matched traces)
  All AI plasma-pistol data (grunts + elites, 450 bursts): 3 rounds median, mean 2.7; pause median 40, p25 35, p75 46.
- G-R5 **Accuracy.** Against a standing player at ~8.5 wu, 58 of 140 bolts hit (41 %), one fight (E-4). Against
  Johnson's stationary turret and marines at 5-10 wu: ~25 % of plasma-pistol bolts hit a unit, ~24 % hit scenery
  (E-5). Distance dependence not measured (gap G-g2).
- G-R6 **No fire at a non-threatening target ... mostly.** Against the passive unarmed player, 2 of 3 grunts fired
  (68-70 actor-ticks with the trigger flag), the third and the Elite never fired in 75 s while at status 8 (E-4).
  Inferred: an actor needs a clear firing position as well as clear_los; not a rule yet.
- G-R7 Grenades, melee, dodge, berserk, flee: **never seen** in 14 fights (G-g3). Grunt "smash" animations (obstacle
  smash) appear when a grunt pushes through a chair (damage effect `grunt_obstacle_smash`, 6 events). (E-5)

## Gaps
- G-g1 flee triggers; G-g2 accuracy vs distance and difficulty; G-g3 grenades (no AI grenade request or grenade projectile from any AI in 01b; the actor's grenade field read 0 throughout, meaning unverified: check on 03a/05a); Legendary not run.

# Weapon timings as fired by the AI (spec round 1, Normal)

One event per round/bolt leaving a barrel (E-7). "Interval" = ticks between rounds inside a burst; a burst ends when the
gap exceeds max(2 x usual interval, usual + 3). Damage per round: `combat-damage.md`.

| Weapon (AI user) | Rounds per burst | In-burst interval | Pause between bursts | Rounds counted |
|---|---|---|---|---|
| Plasma rifle (Elite) | median 6 (6: 49, 7: 33, 5: 15, 3: 11 of 136) | 4 or 5 ticks (alternating: 278 x 4, 316 x 5) | median 26 (p10 20, p75 68, p90 99) | 743 |
| Plasma pistol (Grunt, Elite) | median 3 (3: 245, 2: 108, 1: 50, 4: 40 of 450) | 6-8 ticks (7 most common) | median 40 (p10 30, p25 35, p75 46, p90 78) | 1198 |
| Battle rifle (marine) | always 3 (107 of 107) | 2 ticks | median 28 (p10 17, p25 21, p75 48) | 321 |
| SMG (marine) | 2-11 (11 most common) | 2 ticks | median 194 (long) | 127 |
| Magnum (marine_dress) | 1-7 (2 most common) | 8-13 ticks | median 93 | 92 |
| Human turret AP (Johnson) | median 3 (118 of 158) | 5 ticks | median 50 (p25 45, p75 81) | 430 |

Rules:
- W-1 The plasma rifle's alternating 4/5-tick spacing = 6.67 rounds a second (inferred: a fixed rate of 6.67/s rounded
  to whole ticks). The battle rifle's burst is always 3 rounds 2 ticks apart, also for the AI.
- W-2 Pauses differ by situation: Elite plasma-rifle pauses were median 85 in natural fights against marines and 26 when
  shooting at the player/Johnson's turret from close range (inferred: pause depends on target/distance; not separated yet).
- W-3 Plasma weapons never reloaded; the BR reload hook fired 8-15 times per fight for marines (durations not extracted:
  the reload-finish hook did not fire in these traces - gap).
- W-4 Heat, overheat, charged plasma-pistol shots: not seen used by the AI in round 1 (gap).

# B5: what the Halo 2 mode already carries over the network

Tree read: `birchwood-all` at `bb75fff18`. Paths are from the repo root. Everything here is from reading the code;
nothing was run, so the "what a client sees" lines are what the code does on paper, not a two-machine observation.

Also checked: the upstream draft Halo 2 branches (`ark-h2`, `h2-server`, `h2-ci`) as of 2026-12-19. They hold the
merge, the 64-bit and shader fixes, the server playlist, the title rule and the join switch. None of them adds
replication for the three items below, so nothing here repeats work already there.

## Short answers

| Item | Carried today? |
|---|---|
| Dual-wield request (remote player asks to take a left weapon) | **Not carried.** A client never sets the request bit. The host has no left-weapon state on the wire either. |
| Boarding and hijack | **Carried, by the engine's existing seat sync.** No Halo 2 message of its own. The host decides; clients are told seats. The ejection and hull-boarding animations are not carried. |
| Territories state | **Not carried, and not running at all.** `h2_territories.c` is not in this tree; four stubs stand in for it. |
| Halo 2 spawn-influence state | **Not carried, and it does not need to be.** Only the host picks spawn points; clients are handed the spawned unit. |

The only Halo 2 messages on the wire today are medals and emblems (`_distributed_message_h2_medals`,
`_distributed_message_h2_emblems`, hooked at `port/linux/game/network_distributed.c:103, 4080, 4646, 4674, 6240,
6413`), plus the co-op glass note (`h2_glass.c:558` -> `network_coop_note_surface_broken`).

## Background: how a player's buttons travel

This matters for all three items.

- Client to host: `distributed_client_send_inputs` (`port/linux/game/network_distributed.c:3120`) sends
  `_distributed_message_player_inputs`, one `struct distributed_player_input` (line 367) per local player. It holds
  the whole `struct player_action` (32 bytes, `source/game/players.h:52`, `control_flags` is 32 bits) and a
  history `unsigned short control_flags[DISTRIBUTED_INPUT_HISTORY]`.
- Host intake: `distributed_handle_inputs` (line 3238) -> `update_server_handle_distributed_input`
  (`source/game/player_queues_new.c:1155`). Each tick's buttons are taken once from the **16-bit** history
  (`distributed_add_new_ticks`, line 1133) into `update_server_pending_control_flags`. The newest whole action is
  copied to `queue->current_action`.
- Host to other clients: `distributed_relayed_action_from` / `_write` (`network_distributed.c:3318, 3364`),
  `struct distributed_relayed_action` (line 399). Buttons are 16 bits here too. Read back by
  `distributed_handle_actions` (line 3706).
- The unit itself only ever sees a 16-bit word (`source/game/players.c:4865`).

So bits 0..15 are redundant and reliable. Anything above bit 15 exists only in the newest
`distributed_player_input.action.control_flags`, with no history copy and no latch.

## 1. Dual-wield requests

**Where it lives**

- `port/linux/game/halo2/h2_dual_wield.c:h2_dual_wield_switch_button` (line 587). Called from
  `source/game/player_control.c:1612`. Decides what Y does and raises the request (`*take`).
- The request is `_unit_control_dual_wield_bit`, **bit 16** of the action's control flags
  (`source/units/units.h:125`). Bit 15 is already `UNIT_CONTROL_PORT_ACTION_ONLY_BIT`; bits 0..14 are the engine's.
- `h2_dual_wield.c:h2_dual_wield_player_action` (line 631). Called from `source/game/players.c:4820` when the
  action is applied. Picks the nearest pairing weapon (`dw_weapon_to_take`, line 545) and calls
  `dual_wield_give_left` (line 217).
- The left weapon is held at the biped's "left hand" marker and is in **none** of the unit's weapon slots. Which
  unit holds which left weapon is a local table, `dw_table` (line 74), rebuilt from objects only after a load or
  revert (`h2_dual_wield_rebuild`, line 651).
- Left trigger, reload, drop on melee, drop on seat entry, drop on death: `h2_dual_wield_unit_update` (line 422),
  called from `source/units/units.c:6232`; `h2_dual_wield_unit_died` (line 318).

**What carries it**

Nothing.

- Both entry points return early on a client: `network_game_distributed_client()` at `h2_dual_wield.c:595` and
  `:636`. The comment at line 585 says so ("not handled").
- So a client never sets bit 16. If it did, the bit would reach the host only in the newest action, not in the
  16-bit history, and the host would act on it only if that one datagram arrived and was not overwritten by a
  later input before the host's tick.
- The result is not carried either. `struct distributed_inventory` (`port/linux/game/network_objects.c:336`)
  lists the unit's weapon slots only (`distributed_inventory_from_unit`, line 1831), and the left weapon is in no
  slot. Once the host attaches it to a unit, the host stops sending its object state (parented objects are
  skipped, `network_objects.c:1515`).

**What a client sees today**

- Its own player: Y over a pairing weapon does nothing special. It falls through to the normal weapon switch. It
  cannot dual wield.
- The host's player (or a host-side bot or AI) dual wielding: the client's copy of that weapon is never attached.
  It stays in the world where the client last had it. The client sees a one-handed player; the left weapon's shots
  are the host's.
- Left trigger: on the host a dual wielder's LT (`_unit_control_throw_grenade_bit`, bit 13, inside the word) fires
  the left weapon and grenades are held back (`h2_dual_wield_holds_grenade`, line 535). The client has no left
  weapon in its table, so its own copy treats the same button as a grenade throw.

**What would need adding**

1. A request that survives the wire. Bit 16 does not fit the 16-bit history or the relayed word, and no bit under
   16 is free. Either a small reliable client-to-host message ("player N asks to take a left weapon"), or the
   client holds the request for several ticks until the host's answer comes back. Widening the history changes the
   input message's size, so it needs a protocol number.
2. Let the client raise the request: drop the client gate in `h2_dual_wield_switch_button` (line 595). It only
   reads the client's own world. Keep `h2_dual_wield_player_action` host-only.
3. The answer: a left-weapon field (weapon index, its rounds) next to the slots in `distributed_inventory`, set by
   the host from `dual_wield_left_weapon`. On the client, `distributed_client_apply_inventory`
   (`network_objects.c:4009`) attaches or drops it and fills `dw_table`, as `dual_wield_give_left` and `dw_let_go`
   do on the host. This changes the inventory entry's size too.
4. With (3) in place the client's own LT prediction and the grenade hold work from its table without more wire.

## 2. Boarding and hijack

**Where it lives**

- Rule switch: `source/units/units.c:h2_boarding_rules` (line 12750). On for a Halo 2 level; also for a Halo 3
  level through `h3_gameplay_boarding_level`. `HALO_H2_BOARDING=0` turns it off.
- Boarding seats are extra seats written into each made vehicle's definition by `port/linux/game/halo2/h2_vehicles.c`.
  `unit_seat_boarding_target` (`units.c:12650`) reads which seat a boarding seat boards.
- Asking: the action button. `player_handle_action` (`source/game/players.c:1966`) -> `unit_find_nearby_seat`
  (`units.c:5309`, Halo 2 branches at 5342..5392) -> `unit_boarding_allowed` (line 12887) -> `unit_enter_seat` on
  the boarding seat.
- The hijack itself: `units_boarding_update` (`units.c:13093`), called each tick from `source/game/game.c:444`.
  At the board animation's key frame it throws the rider out (`unit_boarding_eject`, line 13005; then
  `unit_boarding_victim_out`, line 12982) and moves the boarder into the seat (`unit_enter_seat_ignoring_enemies`,
  line 12864; `unit_boarding_face_vehicle`, line 12950).
- Tank hulls and the throne: `port/linux/game/halo2/h2_vehicle_damage.c:h2_vehicle_hull_boarder` (line 1913).
  The boarder stays on the hull; melee (bit 7) or grenade (bit 13) plays the seat animation and then lands the
  blow (`h2vd_hull_blow`) or drops the grenade in (`h2vd_hull_grenade`).
- AI boarding the player's vehicle: `h2_ai.c:player_vehicle_boarding_update` (line 10704). Host side.

**What carries it**

The engine's existing sync. There is no boarding message.

- The request: the action button is bit 6 of the 16-bit word, so a remote player's press reaches the host with
  the normal redundancy. Melee and grenade on a hull are in the word too.
- The decision: host only. `units_boarding_update` returns at once on a client (`units.c:13100`).
- The result: `_distributed_message_unit_states`. `distributed_state_from_player`
  (`network_distributed.c:1989`) writes each player's `vehicle_index` and `seat_index`; a boarding seat is just a
  seat index. The client applies it in `distributed_handle_unit_state` (line 2955) ->
  `network_objects_set_seat` (`network_objects.c:4275`), which puts out whoever the client still has in that seat
  and seats the unit.
- Damage from a hull blow goes through the host's normal damage path. The dropped grenade is a host object and is
  created on clients like any other.
- The "Vehicle boarded" medal: counted on the host in `h2_medals_boarded` (`h2_medals.c:344`, hooked at
  `units.c:3292`) and sent with the medals message.

**What a client sees today**

- A remote player can board and hijack. On its own machine the press seats it in the boarding seat at once (its
  own prediction, same code path); the host confirms. If the host disagrees the client is corrected after the
  seat-disagreement delay (`network_distributed.c:3023..3041`).
- The rider being thrown out: the client is told only the new seat state. The ejection animation
  (`unit_start_user_animation` in `unit_boarding_eject`) is not sent for players' units; user animations are only
  carried for AI actors (`port/linux/game/network_actors.c:140`). So the rider pops out of the seat.
- The boarder's view is not turned to the vehicle's heading on a client. The comment at `units.c:12945` says
  `network_objects_set_seat` does it, but that function has no such call.
- Hull boarding: the boarder's melee and grenade animations are host-side user animations, so a client sees the
  boarder sit still on the hull while the damage and the grenade arrive.
- Both machines must have built the same vehicle definitions, or the seat index means a different seat. They do
  when both run the same build on the same map.

**What would need adding**

Nothing to make it work. For it to look right:

1. Send the ejection and the hull melee / grenade animations for players' units (a user-animation field in the
   unit state, as the actor state already has).
2. Call `unit_boarding_face_vehicle` on the client when a seat change moves a local player from a boarding seat
   into the seat it boarded.
3. A two-machine run to confirm the prediction path: the client seats itself in the boarding seat before the host
   answers, and the host's eject then arrives as two seat changes.

## 3. Territories and spawn-influence state

### Territories

**Where it lives**

Nowhere in this tree. `port/linux/game/halo2/h2_territories.h` declares the unit, but `h2_territories.c` is not in
the repository. `port/linux/game/halo2/h2_port_stubs.c:18..45` provides stand-ins:

- `territories_active()` returns FALSE;
- `h2_territories_map_loaded` / `_map_cleared` do nothing;
- `h2_territories_hud` returns 0 territories;
- `h2_territories_held` returns 0.

The menu does not offer the game type (`h2_menu.c:3938`, `h2_menu_variant`). The same is true of upstream's
`ark-h2`: header only. The last full `h2_territories.c` we know of is in the 1.2.0 lineage, which this tree does
not use.

**What carries it**

Nothing. The host's game-type state goes out in `distributed_send_game_state`
(`network_distributed.c:4398`) through `game_engine_write_network_state` (`source/game/game_engine.c:10639`),
which has cases for CTF, Slayer, Oddball, King and Race only.

**What a client sees today**

No Territories game can be started, on a host or a client. The HUD's Territories bars (`h2_hud.c:3884`) and the
Territories medal counters (`h2_medals.c:496`) are wired but never fed.

**What would need adding**

1. The game type itself: `h2_territories.c` against this tree's `game_engine.h` (the stub's comment says it needs
   the King variant's Territories fields).
2. A write / read pair for its state (per territory: holder, contender, capture fraction; per player: the charge)
   as a new case in `game_engine_write_network_state` / `game_engine_read_network_state`. That path already sends
   on change, once a second, and to a machine that has just loaded.
3. Then `h2_territories_hud` works on a client from the synced state with no further wire.

### Halo 2 spawn influences

**Where it lives**

- `port/linux/game/halo2/h2_rules.c:h2_rules_spawn_location` (line 1464), hooked at the top of
  `find_best_starting_location_index` (`source/game/players.c:1346`).
- It weighs every starting location with `h2_influences_collect` (line 754) and `h2_influences_weight` (line 878):
  static respawn zones, enemies, friends, vehicles, live grenades, dead allies, held territories, plus a random
  share.
- Its only kept state is per player: `h2_rules.spawned[]`, `h2_rules.died[]`, `h2_rules.death_position[]`, updated
  in `h2_rules_players_update` (line 679) from `h2_rules_update_items` (line 1559).

**What carries it**

Nothing, by design. A client never spawns a player: `players.c:4779` skips `player_spawn` on a client. The item
update that feeds the death positions is also skipped on a client (`source/game/game_engine.c:9862`). The client
gets the spawned unit and its position from the unit-state message (`network_player_attach_unit`).

**What a client sees today**

Players appear where the host's influence rule put them. The client holds no influence state and never runs the
rule.

**What would need adding**

Nothing for play. Two things to know:

- The "held territories" influence (`h2_rules.c:783`) is dead until Territories exists.
- The rule uses `real_random_range` on the host only, so it is not a source of drift between machines. If the host
  ever changes hands mid-game, the new host starts with empty `spawned` / `died` tables: every player's next spawn
  is treated as an initial spawn and no dead-ally influence applies until someone dies again.

## Files read

- `port/linux/game/halo2/h2_dual_wield.c`, `units/dual_wield.h`, `h2_rules.c`, `h2_territories.h`,
  `h2_port_stubs.c`, `h2_vehicle_damage.c`, `h2_medals.c`, `h2_menu.c`
- `port/linux/game/network_distributed.c`, `network_objects.c`, `network_actors.c`
- `source/game/players.c`, `players.h`, `player_control.c`, `player_queues_new.c`, `game_engine.c`, `game.c`
- `source/units/units.c`, `units.h`

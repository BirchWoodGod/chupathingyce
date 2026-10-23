# Halo 2 sounds in the Halo 2 levels: which stand-in sound each one plays as

Generated from `port/linux/game/h2_sound_table.inc` (the table is the source). Each row gives a Halo 2 sound
tag (from the maps beside the level, `sounds_neutral.dat` or a language dat for the players' grunts) to the
Custom Edition sound of the globals' pack that the Halo 2 level otherwise plays. A stand-in sound used by two
Halo 2 things (the pistol for the battle rifle and the magnum, the plasma rifle for the plasma pistol) gets
one of them's: the one named. A `1:` prefix takes only the first pitch range (an engine loop).

| Stand-in (Custom Edition tag) | Halo 2 sound(s) |
|---|---|
| **weapons: SMG (stand-in: the assault rifle)** | |
| `sound\sfx\weapons\assault rifle\fire` | `weapons\smg\fire` |
| `sound\sfx\weapons\assault rifle\dryfire` | `weapons\smg\dryfire` |
| `sound\sfx\weapons\assault rifle\weapon ready` | `weapons\smg\smg_ready` |
| `sound\sfx\weapons\assault rifle\flashlight` | `weapons\battle_rifle\flashlight` |
| `sound\sfx\weapons\weapon_anims\ar_reload` | `weapons\smg\smg_reload`, `weapons\smg\smg_reload_full` |
| `sound\sfx\weapons\weapon_anims\ar_melee` | `weapons\smg\smg_melee1` |
| `sound\sfx\weapons\weapon_pickup_ammo\ar_ammo` | `weapons\smg\smg_ammo` |
| `sound\sfx\impulse\weapon_drops\assault_impact` | `weapons\smg\smg_drop`, `weapons\smg\smg_drop_soft` |
| **weapons: magnum (stand-in: the pistol, shared with the battle rifle)** | |
| `sound\sfx\weapons\pistol\fire` | `weapons\magnum\magnum_fire` |
| `sound\sfx\weapons\pistol\dryfire` | `weapons\magnum\magnum_dryfire` |
| `sound\sfx\weapons\pistol\eject` | `weapons\magnum\magnum_eject` |
| `sound\sfx\weapons\weapon_anims\pistol_ready` | `weapons\magnum\magnum_ready` |
| `sound\sfx\weapons\weapon_anims\pistol_reload` | `weapons\magnum\magnum_reload` |
| `sound\sfx\weapons\weapon_anims\pistol_melee` | `weapons\magnum\magnum_melee` |
| `sound\sfx\weapons\weapon_pickup_ammo\pistol_ammo` | `weapons\magnum\magnum_ammo` |
| `sound\sfx\impulse\weapon_drops\pistol_impact` | `weapons\magnum\magnum_drop`, `weapons\magnum\magnum_drop_soft` |
| **weapons: shotgun** | |
| `sound\sfx\weapons\shotgun\fire` | `weapons\shotgun\fire` |
| `sound\sfx\weapons\weapon_anims\shotgun_fire` | `weapons\shotgun\shotgun_fire_anim` |
| `sound\sfx\weapons\weapon_anims\shotgun_ready` | `weapons\shotgun\shotgun_ready` |
| `sound\sfx\weapons\weapon_anims\shotgun_reload1_1` | `weapons\shotgun\shotgun_reload_loop` |
| `sound\sfx\weapons\weapon_anims\shotgun_reload2_1` | `weapons\shotgun\shotgun_reload_loop` |
| `sound\sfx\weapons\weapon_anims\shotgun_reload3` | `weapons\shotgun\shotgun_reload_exit` |
| `sound\sfx\weapons\weapon_anims\shotgun_reload4` | `weapons\shotgun\shotgun_reload_exit` |
| `sound\sfx\weapons\weapon_anims\shotgun_melee` | `weapons\shotgun\shotgun_melee1`, `weapons\shotgun\shotgun_melee2` |
| `sound\sfx\weapons\weapon_anims\shotgun_posing` | `weapons\shotgun\shotgun_posing_zero`, `weapons\shotgun\shotgun_posing_one` |
| `sound\sfx\weapons\weapon_pickup_ammo\shotgun_ammo` | `weapons\shotgun\shotgun_ammo` |
| `sound\sfx\impulse\weapon_drops\shotgun_impact` | `weapons\shotgun\shotgun_drop`, `weapons\shotgun\shotgun_drop_soft` |
| **weapons: sniper rifle** | |
| `sound\sfx\weapons\sniper rifle\fire` | `weapons\sniper_rifle\fire` |
| `sound\sfx\weapons\sniper rifle\sniper_2x_zoom` | `weapons\sniper_rifle\zoom_in` |
| `sound\sfx\weapons\sniper rifle\sniper_10x_zoom` | `weapons\sniper_rifle\zoom_in` |
| `sound\sfx\weapons\sniper rifle\sniper_nightscope_on` | `weapons\sniper_rifle\zoom_in` |
| `sound\sfx\weapons\sniper rifle\sniper_nightscope_off` | `weapons\sniper_rifle\zoom_out` |
| `sound\sfx\weapons\weapon_anims\sniper_ready` | `weapons\sniper_rifle\sniper_ready` |
| `sound\sfx\weapons\weapon_anims\sniper_reload_full` | `weapons\sniper_rifle\sniper_reload` |
| `sound\sfx\weapons\weapon_anims\sniper_reload_empty` | `weapons\sniper_rifle\sniper_reload` |
| `sound\sfx\weapons\weapon_anims\sniper_melee` | `weapons\sniper_rifle\sniper_melee_first` |
| `sound\sfx\weapons\weapon_anims\sniper_posing` | `weapons\sniper_rifle\sniper_posing` |
| `sound\sfx\weapons\weapon_pickup_ammo\sniper_ammo` | `weapons\sniper_rifle\sniper_ammo` |
| **weapons: plasma rifle** | |
| `sound\sfx\weapons\plasma rifle\fire` | `weapons\plasma_rifle\plasma_rifle_fire`, `weapons\plasma_rifle\plas_rifle_fire` |
| `sound\sfx\weapons\plasma rifle\overheat` | `weapons\plasma_rifle\plasrifle_overheat` |
| `sound\sfx\weapons\plasma rifle\plasmahit` | `weapons\plasma_rifle\plasma_hit` |
| `sound\sfx\weapons\weapon_anims\plasrifle_overheat` | `weapons\plasma_rifle\plasrifle_overheat` |
| `sound\sfx\weapons\weapon_anims\plasrifle_oh_exit` | `weapons\plasma_rifle\plasrifle_oh_exit` |
| `sound\sfx\weapons\weapon_anims\plasrifle_ready` | `weapons\plasma_rifle\plasrifle_ready` |
| `sound\sfx\weapons\weapon_anims\plasrifle_posing` | `weapons\plasma_rifle\plasrifle_posing_zero`, `weapons\plasma_rifle\plasrifle_posing_one` |
| `sound\sfx\weapons\weapon_anims\plasrifle_melee` | `weapons\plasma_rifle\plasrifle_melee1` |
| `sound\sfx\impulse\weapon_drops\plasma_impact` | `weapons\plasma_rifle\plasma_rifle_drop`, `weapons\plasma_rifle\plasma_rifle_drop_soft` |
| **weapons: plasma pistol (stand-in: the plasma rifle's charge sounds, its own pistol anims)** | |
| `sound\sfx\weapons\plasma rifle\startcharge` | `weapons\plasma_pistol\startcharge` |
| `sound\sfx\weapons\plasma rifle\charge` | `weapons\plasma_pistol\charge` |
| `sound\sfx\weapons\plasma rifle\chargefire` | `weapons\plasma_pistol\chargefire` |
| `sound\sfx\weapons\weapon_anims\plaspistol_overheat` | `weapons\plasma_pistol\plaspistol_overheat` |
| `sound\sfx\weapons\weapon_anims\plaspistol_overheat_exit` | `weapons\plasma_pistol\plaspistol_overheat_exit` |
| `sound\sfx\weapons\weapon_anims\plaspistol_ready` | `weapons\plasma_pistol\plaspistol_ready` |
| `sound\sfx\weapons\weapon_anims\plaspistol_posing` | `weapons\plasma_pistol\plaspistol_posing_zero`, `weapons\plasma_pistol\plaspistol_posing_one` |
| `sound\sfx\weapons\weapon_anims\plaspistol_melee` | `weapons\plasma_pistol\plaspistol_melee_one`, `weapons\plasma_pistol\plaspistol_melee_two` |
| **weapons: rocket launcher** | |
| `sound\sfx\weapons\rocket launcher\fire` | `weapons\rocket_launcher\fire` |
| `sound\sfx\weapons\rocket launcher\rl_projectile` | `weapons\rocket_launcher\rocket_proj\projectile\loop` |
| `sound\sfx\weapons\weapon_anims\rocket_fire` | `weapons\rocket_launcher\rocket_fire_anim` |
| `sound\sfx\weapons\weapon_anims\rocket_reload_f` | `weapons\rocket_launcher\rocket_reload` |
| `sound\sfx\weapons\weapon_anims\rocket_reload_e` | `weapons\rocket_launcher\rocket_reload` |
| `sound\sfx\weapons\weapon_anims\rocket_ready` | `weapons\rocket_launcher\rocket_ready` |
| `sound\sfx\weapons\weapon_anims\rocket_posing` | `weapons\rocket_launcher\rocket_posing` |
| `sound\sfx\weapons\weapon_anims\rocket_melee` | `weapons\rocket_launcher\rocket_melee_strike` |
| `sound\sfx\weapons\weapon_pickup_ammo\rocket_ammo` | `weapons\rocket_launcher\rocket_ammo` |
| `sound\sfx\impulse\weapon_drops\rlauncher_impact` | `weapons\rocket_launcher\rocket_launcher_drop`, `weapons\rocket_launcher\rocket_launcher_drop_soft` |
| **weapons: needler** | |
| `sound\sfx\weapons\needler\fire` | `weapons\needler\fire` |
| `sound\sfx\weapons\needler\dryfire` | `weapons\needler\dryfire` |
| `sound\sfx\weapons\needler\expl` | `weapons\needler\expl` |
| `sound\sfx\weapons\needler\granite` | `weapons\needler\needler_granite` |
| `sound\sfx\weapons\weapon_anims\needle_ready` | `weapons\needler\needler_ready` |
| `sound\sfx\weapons\weapon_anims\needle_reload` | `weapons\needler\needler_reload` |
| `sound\sfx\weapons\weapon_anims\needle_melee` | `weapons\needler\needler_melee_1` |
| `sound\sfx\weapons\weapon_anims\needle_posing` | `weapons\needler\needler_posing_zero`, `weapons\needler\needler_posing_one` |
| `sound\sfx\weapons\weapon_pickup_ammo\needle_ammo` | `weapons\needler\needle_ammo` |
| `sound\sfx\impulse\impacts\needle_ricc` | `weapons\needler\needle_ricc` |
| `sound\sfx\impulse\impacts\needler_super_expl` | `weapons\needler\needler_super_expl` |
| **weapons: grenades, flag and ball, the Warthog's turret** | |
| `sound\sfx\weapons\frag grenade\throwgren` | `weapons\frag_grenade\frag_throw` |
| `sound\sfx\weapons\frag grenade\expl` | `weapons\frag_grenade\frag_expl` |
| `sound\sfx\weapons\frag grenade\bouncedirt` | `weapons\frag_grenade\frag_bnc_dirt` |
| `sound\sfx\weapons\frag grenade\bouncemetal` | `weapons\frag_grenade\frag_bnc_metal`, `weapons\frag_grenade\frag_bnc_stone` |
| `sound\sfx\weapons\weapon_pickup_ammo\grenade_ammo` | `weapons\frag_grenade\frag_ammo` |
| `sound\sfx\weapons\plasma grenade\plasmagrenexpl` | `weapons\plasma_grenade\plasma_expl` |
| `sound\sfx\weapons\plasma grenade\plasma_projectile` | `weapons\plasma_grenade\plasma_proj2` |
| `sound\sfx\weapons\weapon_pickup_ammo\grenade_plas_ammo` | `weapons\plasma_grenade\grenade_plas_ammo` |
| `sound\sfx\weapons\weapon_anims\flag_ready` | `weapons\flag\flag_ready` |
| `sound\sfx\weapons\weapon_anims\flag_posing` | `weapons\flag\flag_posing_var1`, `weapons\flag\flag_posing_var2` |
| `sound\sfx\weapons\weapon_anims\flag_melee` | `weapons\flag\flag_melee_var1`, `weapons\flag\flag_melee_var2`, `weapons\flag\flag_melee_var3` |
| `sound\sfx\weapons\weapon_anims\ball_ready` | `weapons\ball\ball_ready` |
| `sound\sfx\weapons\weapon_anims\ball_posing` | `weapons\ball\ball_posing_var0`, `weapons\ball\ball_posing_var1` |
| `sound\sfx\weapons\weapon_anims\ball_melee` | `weapons\ball\ball_melee_var1`, `weapons\ball\ball_melee_var2`, `weapons\ball\ball_melee_var3` |
| `sound\sfx\weapons\chaingun\fire` | `weapons\chain_gun\warthog_gun` |
| **bullets: impacts and ricochets (material effects of the stand-in weapons)** | |
| `sound\sfx\impulse\material_effects\impacts_dirt` | `weapons\impacts_riccs\bullet_impact_dirt` |
| `sound\sfx\impulse\material_effects\impacts_concrete` | `weapons\impacts_riccs\bullet_impact_stone` |
| `sound\sfx\impulse\material_effects\impacts_wood` | `weapons\impacts_riccs\bullet_impact_wood` |
| `sound\sfx\impulse\material_effects\impacts_grating` | `weapons\impacts_riccs\bullet_impact_metal_thin` |
| `sound\sfx\impulse\material_effects\impacts_metal` | `weapons\impacts_riccs\bullet_impact_metal_thick`, `weapons\impacts_riccs\bullet_impact_metal_thick_r`, `weapons\impacts_riccs\bullet_impact_metal_thin` |
| `sound\sfx\impulse\material_effects\impacts_glass` | `weapons\impacts_riccs\bullet_impact_glass` |
| `sound\sfx\impulse\material_effects\impacts_water` | `weapons\impacts_riccs\bullet_impact_water` |
| `sound\sfx\impulse\material_effects\impacts_grass` | `weapons\impacts_riccs\bullet_impact_dirt` |
| `sound\sfx\impulse\impacts\fleshhit` | `weapons\impacts_riccs\bullet_impact_flesh_dry`, `weapons\impacts_riccs\bullet_impact_vest` |
| `sound\sfx\impulse\impacts\bullet_ricc` | `weapons\impacts_riccs\bullet_impact_stone_r`, `weapons\impacts_riccs\bullet_impact_metal_thick_r` |
| `sound\sfx\impulse\impacts\metalhit` | `weapons\impacts_riccs\bullet_impact_metal_thick`, `weapons\impacts_riccs\bullet_impact_metal_thin` |
| `sound\sfx\impulse\impacts\granhit` | `weapons\impacts_riccs\bullet_impact_stone` |
| `sound\sfx\impulse\impacts\dirthits` | `weapons\impacts_riccs\bullet_impact_dirt` |
| `sound\sfx\impulse\impacts\med_dirthits` | `weapons\impacts_riccs\bullet_impact_dirt` |
| `sound\sfx\impulse\impacts\glass_hits` | `weapons\impacts_riccs\bullet_impact_glass` |
| `sound\sfx\impulse\impacts\ice_hits` | `weapons\impacts_riccs\bullet_impact_stone` |
| `sound\sfx\impulse\impacts\woodhit` | `weapons\impacts_riccs\bullet_impact_wood` |
| `sound\sfx\impulse\impacts\ar_water` | `weapons\impacts_riccs\bullet_impact_water` |
| **materials: objects and particles** | |
| `sound\sfx\impulse\glass\glass_small` | `materials\brittle\glass\glass_small` |
| `sound\sfx\impulse\glass\glass_medium` | `materials\brittle\glass\glass_med` |
| `sound\sfx\impulse\glass\glass_large` | `materials\brittle\glass\glass_large` |
| `sound\sfx\impulse\impacts\smallrock` | `materials\particles\rocks\rocks_small` |
| `sound\sfx\impulse\impacts\medrocks` | `materials\particles\rocks\rocks_small` |
| `sound\sfx\impulse\impacts\lrgrocks` | `materials\hard\terrain_stone\stone_med` |
| `sound\sfx\impulse\impacts\dirt_burst` | `materials\tough\terrain_dirt\dirt_burst` |
| `sound\sfx\impulse\impacts\water_burst` | `materials\liquid\water_burst` |
| `sound\sfx\impulse\impacts\med_splash` | `materials\liquid\water_med` |
| `sound\sfx\impulse\impacts\metal_chips` | `materials\hard\metal_thin\metal_thin_small_panel_particles` |
| `sound\sfx\impulse\impacts\metal_chip_med` | `materials\hard\metal_thick\metal_thick_small` |
| `sound\sfx\impulse\impacts\blood_splatters` | `materials\particles\blood_splats` |
| `sound\sfx\impulse\shellcasings\single_shell_dirt` | `materials\particles\shell_casings\dirt\308` |
| `sound\sfx\impulse\shellcasings\single_shell_metal` | `materials\particles\shell_casings\marble\308` |
| `sound\sfx\impulse\shellcasings\double_shell_dirt` | `materials\particles\shell_casings\dirt\50cal` |
| `sound\sfx\impulse\shellcasings\double_shell_metal` | `materials\particles\shell_casings\marble\50cal` |
| `sound\sfx\impulse\shellcasings\multi_shell_dirt` | `materials\particles\shell_casings\dirt\browning` |
| `sound\sfx\impulse\shellcasings\multi_shell_metal` | `materials\particles\shell_casings\marble\browning` |
| `sound\sfx\impulse\shellcasings\shotgun_shell_dirt` | `materials\particles\shell_casings\dirt\shotgun` |
| `sound\sfx\impulse\shellcasings\shotgun_shell_thick_metal` | `materials\particles\shell_casings\marble\shotgun` |
| `sound\sfx\impulse\shellcasings\shotgun_shell_thin_metal` | `materials\particles\shell_casings\marble\shotgun` |
| **melee: hits by surface** | |
| `sound\sfx\impulse\melee\melee_dirt` | `materials\tough\terrain_dirt\dirt_med` |
| `sound\sfx\impulse\melee\melee_concrete` | `materials\hard\terrain_concrete\concrete_small` |
| `sound\sfx\impulse\melee\melee_wood` | `materials\tough\organic_wood\wood_med` |
| `sound\sfx\impulse\melee\melee_grating` | `materials\hard\metal_thin\metal_thin_med` |
| `sound\sfx\impulse\melee\melee_metal` | `materials\hard\metal_thin\human_weap_melee`, `materials\hard\metal_thin\cov_weap_melee` |
| `sound\sfx\impulse\melee\melee_rubber` | `materials\tough\rubber\rubber_med` |
| `sound\sfx\impulse\melee\melee_glass` | `materials\brittle\glass\glass_small` |
| `sound\sfx\impulse\melee\melee_impact_fleshy` | `materials\soft\organic_flesh\melee_impact` |
| `sound\sfx\impulse\melee\melee_armor` | `materials\hard\metal_thick\metal_thick_small` |
| `sound\sfx\impulse\melee\melee_water` | `materials\liquid\water_small` |
| `sound\sfx\impulse\melee\melee_grass` | `materials\tough\terrain_grass\grass_small` |
| **vehicles** | |
| `sound\sfx\vehicles\warthog_engine_start` | `1:vehicles\warthog\new_warthog_left\track1\in` |
| `sound\sfx\vehicles\warthog_engine` | `1:vehicles\warthog\new_warthog_left\track1\loop` |
| `sound\sfx\vehicles\warthog_engine_stop` | `1:vehicles\warthog\new_warthog_left\track1\out` |
| `sound\sfx\vehicles\warthog_7_in` | `1:vehicles\warthog\new_warthog_right\track1\in` |
| `sound\sfx\vehicles\warthog_7_engine` | `1:vehicles\warthog\new_warthog_right\track1\loop` |
| `sound\sfx\vehicles\warthog_7_out` | `1:vehicles\warthog\new_warthog_right\track1\out` |
| `sound\sfx\vehicles\warthog_engine5` | `1:vehicles\warthog\new_warthog_left\track1\loop` |
| `sound\sfx\vehicles\ghost_in` | `vehicles\ghost\ghost_left\track1\in` |
| `sound\sfx\vehicles\ghost_lp` | `1:vehicles\ghost\ghost_left\track1\loop` |
| `sound\sfx\vehicles\ghost_out` | `vehicles\ghost\ghost_left\track1\out` |
| `sound\sfx\impulse\impacts\jeep_hit_solid` | `vehicles\warthog\jeep_crash_hard` |
| `sound\sfx\impulse\impacts\vehicle_impact` | `vehicles\damage_effects\hum_crashes` |
| `sound\sfx\impulse\impacts\dirt_skid` | `vehicles\warthog\skid_dirt\skid_dirt\alt_loop` |
| `sound\sfx\impulse\impacts\water_driving` | `materials\liquid\water_looping\water_loop\loop` |
| `sound\sfx\impulse\impacts\water_tires` | `materials\liquid\water_small` |
| **footsteps: the player (Spartan) by surface; CE's cleancement/marble take H2's marble, water takes shallow water** | |
| `sound\sfx\impulse\footsteps\cyborg\dirt\walk` | `characters\footsteps\chief\dirt\walk` |
| `sound\sfx\impulse\footsteps\cyborg\dirt\run` | `characters\footsteps\chief\dirt\run` |
| `sound\sfx\impulse\footsteps\cyborg\dirt\shuffle` | `characters\footsteps\chief\dirt\shuffle` |
| `sound\sfx\impulse\footsteps\cyborg\dirt\jump` | `characters\footsteps\chief\dirt\jump` |
| `sound\sfx\impulse\footsteps\cyborg\dirt\jump_up` | `characters\footsteps\chief\dirt\jump` |
| `sound\sfx\impulse\footsteps\cyborg\gravel\walk` | `characters\footsteps\chief\gravel\walk` |
| `sound\sfx\impulse\footsteps\cyborg\gravel\run` | `characters\footsteps\chief\gravel\run` |
| `sound\sfx\impulse\footsteps\cyborg\gravel\shuffle` | `characters\footsteps\chief\gravel\shuffle` |
| `sound\sfx\impulse\footsteps\cyborg\gravel\jump` | `characters\footsteps\chief\gravel\jump` |
| `sound\sfx\impulse\footsteps\cyborg\gravel\jump_up` | `characters\footsteps\chief\gravel\jump` |
| `sound\sfx\impulse\footsteps\cyborg\grtcement\walk` | `characters\footsteps\chief\grtcement\walk` |
| `sound\sfx\impulse\footsteps\cyborg\grtcement\run` | `characters\footsteps\chief\grtcement\run` |
| `sound\sfx\impulse\footsteps\cyborg\grtcement\shuffle` | `characters\footsteps\chief\grtcement\shuffle` |
| `sound\sfx\impulse\footsteps\cyborg\grtcement\jump` | `characters\footsteps\chief\grtcement\jump` |
| `sound\sfx\impulse\footsteps\cyborg\grtcement\jump_up` | `characters\footsteps\chief\grtcement\jump` |
| `sound\sfx\impulse\footsteps\cyborg\wood\walk` | `characters\footsteps\chief\wood\walk` |
| `sound\sfx\impulse\footsteps\cyborg\wood\run` | `characters\footsteps\chief\wood\run` |
| `sound\sfx\impulse\footsteps\cyborg\wood\shuffle` | `characters\footsteps\chief\wood\shuffle` |
| `sound\sfx\impulse\footsteps\cyborg\wood\jump` | `characters\footsteps\chief\wood\jump` |
| `sound\sfx\impulse\footsteps\cyborg\wood\jump_up` | `characters\footsteps\chief\wood\jump_land` |
| `sound\sfx\impulse\footsteps\cyborg\grating\walk` | `characters\footsteps\chief\grating\walk` |
| `sound\sfx\impulse\footsteps\cyborg\grating\run` | `characters\footsteps\chief\grating\run` |
| `sound\sfx\impulse\footsteps\cyborg\grating\shuffle` | `characters\footsteps\chief\grating\shuffle` |
| `sound\sfx\impulse\footsteps\cyborg\grating\jump` | `characters\footsteps\chief\grating\jump` |
| `sound\sfx\impulse\footsteps\cyborg\grating\jump_up` | `characters\footsteps\chief\grating\jump` |
| `sound\sfx\impulse\footsteps\cyborg\cleancement\walk` | `characters\footsteps\chief\marble\walk` |
| `sound\sfx\impulse\footsteps\cyborg\cleancement\run` | `characters\footsteps\chief\marble\run` |
| `sound\sfx\impulse\footsteps\cyborg\cleancement\shuffle` | `characters\footsteps\chief\marble\shuffle` |
| `sound\sfx\impulse\footsteps\cyborg\cleancement\jump` | `characters\footsteps\chief\marble\jump` |
| `sound\sfx\impulse\footsteps\cyborg\cleancement\jump_up` | `characters\footsteps\chief\marble\jump` |
| `sound\sfx\impulse\footsteps\cyborg\marble\walk` | `characters\footsteps\chief\marble\walk` |
| `sound\sfx\impulse\footsteps\cyborg\marble\run` | `characters\footsteps\chief\marble\run` |
| `sound\sfx\impulse\footsteps\cyborg\marble\shuffle` | `characters\footsteps\chief\marble\shuffle` |
| `sound\sfx\impulse\footsteps\cyborg\marble\jump` | `characters\footsteps\chief\marble\jump` |
| `sound\sfx\impulse\footsteps\cyborg\marble\jump_up` | `characters\footsteps\chief\marble\jump` |
| `sound\sfx\impulse\footsteps\cyborg\water\walk` | `characters\footsteps\chief\water_shallow\shuffle` |
| `sound\sfx\impulse\footsteps\cyborg\water\run` | `characters\footsteps\chief\water_shallow\run` |
| `sound\sfx\impulse\footsteps\cyborg\water\shuffle` | `characters\footsteps\chief\water_shallow\shuffle` |
| `sound\sfx\impulse\footsteps\cyborg\water\jump` | `characters\footsteps\chief\water_shallow\jump` |
| `sound\sfx\impulse\footsteps\cyborg\water\jump_up` | `characters\footsteps\chief\water_shallow\jump` |
| `sound\sfx\impulse\footsteps\cyborg\grass\walk` | `characters\footsteps\chief\grass\walk` |
| `sound\sfx\impulse\footsteps\cyborg\grass\run` | `characters\footsteps\chief\grass\run` |
| `sound\sfx\impulse\footsteps\cyborg\grass\shuffle` | `characters\footsteps\chief\grass\shuffle` |
| `sound\sfx\impulse\footsteps\cyborg\grass\jump` | `characters\footsteps\chief\grass\jump_land` |
| `sound\sfx\impulse\footsteps\cyborg\jump\genericjump` | `characters\footsteps\chief\dirt\jump` |
| **body falls, vehicle seats** | |
| `sound\sfx\impulse\bodyfalls\marines\general` | `characters\bodyfalls\generic_non_havok`, `characters\bodyfalls\soft_non_havok`, `characters\bodyfalls\bodythud` |
| `sound\sfx\impulse\bodyfalls\marines\skillfrontgut` | `characters\bodyfalls\bodythud` |
| `sound\sfx\impulse\bodyfalls\marines\hkillfronthead` | `characters\bodyfalls\bodythud` |
| `sound\sfx\impulse\animations\cyborg\w_driver_enter` | `characters\masterchief\mc_warthog_d_enter` |
| `sound\sfx\impulse\animations\cyborg\w_driver_exit` | `characters\masterchief\mc_warthog_d_exit` |
| `sound\sfx\impulse\animations\cyborg\w_gunner_enter` | `characters\masterchief\mc_warthog_g_enter` |
| `sound\sfx\impulse\animations\cyborg\w_gunner_exit` | `characters\masterchief\mc_warthog_g_exit` |
| `sound\sfx\impulse\animations\cyborg\w_rider_enter` | `characters\masterchief\mc_warthog_p_enter` |
| `sound\sfx\impulse\animations\cyborg\w_rider_exit` | `characters\masterchief\mc_warthog_p_exit` |
| `sound\sfx\impulse\animations\cyborg\g_driver_enter` | `characters\masterchief\mc_ghost_d_enter` |
| `sound\sfx\impulse\animations\cyborg\g_driver_exit` | `characters\masterchief\mc_ghost_d_exit` |
| `sound\sfx\impulse\animations\cyborg\b_driver_enter` | `characters\masterchief\mc_banshee_enter` |
| `sound\sfx\impulse\animations\cyborg\b_driver_exit` | `characters\masterchief\mc_banshee_exit` |
| `sound\sfx\impulse\animations\cyborg\scorpion_driver_enter` | `characters\masterchief\mc_scorpion_d_enter` |
| `sound\sfx\impulse\animations\cyborg\scorpion_driver_exit` | `characters\masterchief\mc_scorpion_d_exit` |
| **the player: shields, pickups, deaths and pain** | |
| `sound\sfx\ui\shield_hit` | `ui\shield_hit` |
| `sound\sfx\ui\shield_charge` | `ui\shield_charge\charge\loop` |
| `sound\sfx\ui\shield_low` | `ui\shield_low\low\loop` |
| `sound\sfx\ui\shield_depleted` | `ui\shield_depleted\deplete\loop` |
| `sound\sfx\ui\pickup_health` | `ui\pickup_health` |
| `sound\sfx\ui\pickup_invis` | `ui\powerup_invis` |
| `sound\dialog\chief\deathquiet` | `dialog\combat\masterchief\death`, `dialog\combat\masterchief\pain` |
| `sound\dialog\chief\deathviolent` | `dialog\combat\masterchief\fall_death`, `dialog\combat\masterchief\death` |
| **UI and game tones (Halo 2's game_sfx)** | |
| `sound\sfx\ui\countdown_for_respawn` | `game_sfx\multiplayer\countdown_for_respawn` |
| `sound\sfx\ui\countdown_timer` | `game_sfx\multiplayer\countdown_timer` |
| `sound\sfx\ui\countdown_timer_end` | `game_sfx\multiplayer\primary_message` |
| `sound\sfx\ui\flag_failure` | `game_sfx\multiplayer\flag_failure` |
| `sound\sfx\ui\hill_move` | `game_sfx\multiplayer\hill_move` |
| `sound\sfx\ui\player_respawn` | `game_sfx\multiplayer\player_respawn` |
| `sound\sfx\ui\teleporter_activate` | `S:game_sfx\multiplayer\teleporter_activate` |
| **flybys, hits and the rest that had no row** | |
| `sound\sfx\impulse\impacts\bullets_projectile` | `S:weapons\impacts_riccs\bullet_flyby_short|weapons\impacts_riccs\bullet_flyby_medium|weapons\impacts_riccs\bullet_flyby_long` |
| `sound\sfx\impulse\impacts\plasrif_projectile` | `S:weapons\needler\needler_flyby` |
| `sound\sfx\impulse\impacts\needler_projectile` | `S:weapons\needler\needler_flyby` |
| `sound\sfx\impulse\impacts\scorpion_projectile` | `S:weapons\hunter_cannon\hunter_cannon_flyby` |
| `sound\sfx\impulse\coolant\enter_water` | `S:materials\liquid\water_burst` |
| `sound\sfx\impulse\coolant\exit_water` | `S:materials\liquid\water_med` |
| `sound\sfx\weapons\plasma rifle\sparks_plasma` | `weapons\plasma_pistol\plasma_charge_hit` |
| `sound\sfx\weapons\shield fx\hits` | `weapons\frag_grenade\shield_hits_frag_grenade` |
| `sound\sfx\impulse\footsteps\cyborg\grass\jump` | `characters\footsteps\chief\grass\jump_land` |
| **the multiplayer announcer (Halo 2's English lines, kept stereo)** | |
| `sound\dialog\multiplayer1\play_ball` | `S:dialog\multiplayer\games\oddball\play_ball` |
| `sound\dialog\multiplayer1\game_over` | `S:dialog\multiplayer\general\misc\game_over` |
| `sound\dialog\multiplayer1\one_minute_to_win` | `S:dialog\multiplayer\general\countdown\one_min_to_win` |
| `sound\dialog\multiplayer1\30_seconds_to_win` | `S:dialog\multiplayer\general\countdown\thirty_sec_to_win` |
| `sound\dialog\multiplayer1\red_team_minute_to_win` | `S:dialog\multiplayer\general\countdown\one_min_to_win` |
| `sound\dialog\multiplayer1\red_team_30_to_win` | `S:dialog\multiplayer\general\countdown\thirty_sec_to_win` |
| `sound\dialog\multiplayer1\blue_team_minute_to_win` | `S:dialog\multiplayer\general\countdown\one_min_to_win` |
| `sound\dialog\multiplayer1\blue_team_30_to_win` | `S:dialog\multiplayer\general\countdown\thirty_sec_to_win` |
| `sound\dialog\multiplayer1\blue_team_has_the_flag` | `S:dialog\multiplayer\games\ctf\flag_taken` |
| `sound\dialog\multiplayer1\blue_team_flag_returned` | `S:dialog\multiplayer\games\ctf\flag_returned` |
| `sound\dialog\multiplayer1\blue_team_score` | `S:dialog\multiplayer\games\ctf\flag_captured` |
| `sound\dialog\multiplayer1\red_team_has_the_flag` | `S:dialog\multiplayer\games\ctf\flag_taken` |
| `sound\dialog\multiplayer1\red_team_flag_returned` | `S:dialog\multiplayer\games\ctf\flag_returned` |
| `sound\dialog\multiplayer1\red_team_score` | `S:dialog\multiplayer\games\ctf\flag_captured` |
| `sound\dialog\multiplayer1\double_kill` | `S:dialog\multiplayer\flavor\double_kill` |
| `sound\dialog\multiplayer1\triple_kill` | `S:dialog\multiplayer\flavor\triple_kill` |
| `sound\dialog\multiplayer1\killtacular` | `S:dialog\multiplayer\flavor\killtacular` |
| `sound\dialog\multiplayer1\running_riot` | `S:dialog\multiplayer\flavor\running_riot` |
| `sound\dialog\multiplayer1\killing_spree` | `S:dialog\multiplayer\flavor\killing_spree` |
| `sound\dialog\multiplayer1\oddball` | `S:dialog\multiplayer\games\names\oddball` |
| `sound\dialog\multiplayer1\slayer` | `S:dialog\multiplayer\games\names\slayer` |
| `sound\dialog\multiplayer1\capture_the_flag` | `S:dialog\multiplayer\games\names\capture_the_flag` |
| `sound\dialog\multiplayer1\team_king_of_the_hill` | `S:dialog\multiplayer\games\names\king_of_the_hill` |
| `sound\dialog\multiplayer1\team_oddball` | `S:dialog\multiplayer\games\names\oddball` |
| `sound\dialog\multiplayer1\team_slayer` | `S:dialog\multiplayer\games\names\slayer` |
| `sound\dialog\multiplayer1\king_of_the_hill` | `S:dialog\multiplayer\games\names\king_of_the_hill` |
| `sound\dialog\multiplayer1\blue_team_ctf` | `S:dialog\multiplayer\games\names\capture_the_flag` |
| `sound\dialog\multiplayer1\red_team_ctf` | `S:dialog\multiplayer\games\names\capture_the_flag` |
| `sound\dialog\multiplayer1\hill_contested` | `S:dialog\multiplayer\games\king\hill_contested` |
| `sound\dialog\multiplayer1\hill_controlled` | `S:dialog\multiplayer\games\king\hill_controlled` |
| **the pool: stand-in sounds the game does not use here, carrying Halo 2 sounds that have none (ambience, announcer lines, machines)** | |
| `sound\sfx\weapons\flamethrower\fire` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\weapons\flamethrower\idle` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\weapons\flamethrower\light` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\weapons\weapon_anims\flamethrower_melee` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\weapons\weapon_anims\flamethrower_posing` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\weapons\weapon_anims\flamethrower_ready` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\weapons\weapon_anims\flamethrower_reload` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\weapon_drops\flame_impact` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\melee\flame_impact` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\ui\pickup_dbl_shield` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\ui\pickup_dbl_time` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\ui\health_low_heart` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\impacts\warthog_suspension` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\impacts\scorpion_suspension` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\animations\cyborg\gt_gunner_enter` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\animations\cyborg\gt_gunner_exit` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\animations\cyborg\p_rider_lf_enter` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\animations\cyborg\p_rider_lf_exit` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\animations\cyborg\p_rider_rf_enter` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\animations\cyborg\p_rider_rf_exit` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\animations\cyborg\wraith_driver_enter` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\animations\cyborg\wraith_driver_exit` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\melee\assault_impact` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\melee\pistol_impact` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\melee\shotgun_impact` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\melee\rlauncher_impact` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\melee\needle_impact` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\melee\plasma_impact` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\weapons\weapon_anims\pistol_posing` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\melee\melee_snow` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\material_effects\impacts_snow` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\impacts\snow_hits` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\footsteps\cyborg\snow\walk` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\footsteps\cyborg\snow\run` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\footsteps\cyborg\snow\shuffle` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\footsteps\cyborg\snow\jump` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\sfx\impulse\footsteps\cyborg\snow\jump_up` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\dialog\multiplayer1\race` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\dialog\multiplayer1\team_race` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\dialog\multiplayer1\warthog` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\dialog\multiplayer1\ghost` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\dialog\multiplayer1\scorpion` | (pool: carries a Halo 2 sound that has no stand-in) |
| `sound\dialog\multiplayer1\hill_occupied` | (pool: carries a Halo 2 sound that has no stand-in) |
| **vessels: Halo 2 sounds the game's code or the machine hooks play by name (h2_sound_vessel)** | |
| (vessel) | `S:dialog\multiplayer\general\misc\betrayal` |
| (vessel) | `S:dialog\multiplayer\general\misc\betrayed` |
| (vessel) | `S:dialog\multiplayer\general\misc\suicide` |
| (vessel) | `S:dialog\multiplayer\general\misc\gained_the_lead` |
| (vessel) | `S:dialog\multiplayer\general\misc\lost_the_lead` |
| (vessel) | `S:dialog\multiplayer\general\misc\tied_the_leader` |
| (vessel) | `ambience\device_machines\zanzibar_house_gate\house_gate_open` |
| (vessel) | `ambience\device_machines\zanzibar_house_gate\house_gate_opened` |
| (vessel) | `ambience\device_machines\zanzibar_gate_button\button_push` |
| (vessel) | `S:dialog\multiplayer\general\countdown\thirty_mins_remaining` |
| (vessel) | `S:dialog\multiplayer\general\countdown\fifteen_mins_remaining` |
| (vessel) | `S:dialog\multiplayer\general\countdown\five_mins_remaining` |
| (vessel) | `S:dialog\multiplayer\general\countdown\one_min_remaining` |
| (vessel) | `S:dialog\multiplayer\general\countdown\thirty_secs_remaining` |
| (vessel) | `S:dialog\multiplayer\general\countdown\ten_secs_remaining` |
| (vessel) | `dialog\combat\elite_mp\elite_pain` |
| (vessel) | `dialog\combat\elite_mp\elite_death` |
| (vessel) | `dialog\combat\elite_mp\elite_deathfall` |

/*
MAIN.C

symbols in this file:
000EF6F0 0010:
	_main_get_seconds_elapsed (0000)
000EF700 0080:
	_gamepad_button_is_down (0000)
000EF780 0010:
	_game_connection_set (0000)
000EF790 0010:
	_game_connection (0000)
000EF7A0 0010:
	_main_disallow_persistent_storage (0000)
000EF7B0 0060:
	_main_set_map_name (0000)
000EF810 0010:
	_main_defer_map_map_change (0000)
000EF820 0030:
	_main_set_multiplayer_map_name (0000)
000EF850 0010:
	_main_get_map_name (0000)
000EF860 0010:
	_main_get_multiplayer_map_name (0000)
000EF870 0020:
	_main_set_difficulty (0000)
000EF890 0010:
	_main_get_difficulty (0000)
000EF8A0 0040:
	_sort_desired_local_player_controllers (0000)
000EF8E0 01d0:
	_code_000ef8e0 (0000)
000EFAB0 0020:
	_main_reset_map (0000)
000EFAD0 0020:
	_main_revert_map (0000)
000EFAF0 0020:
	_main_skip_cinematic (0000)
000EFB10 0010:
	_main_save_map_nonsafe (0000)
000EFB20 0010:
	_main_saving_map (0000)
000EFB30 0010:
	_main_save_cancel (0000)
000EFB40 0040:
	_main_save_map_safe (0000)
000EFB80 0010:
	_main_won_map (0000)
000EFB90 0010:
	_main_lost_map (0000)
000EFBA0 0020:
	_main_respawn (0000)
000EFBC0 0020:
	_main_save_core (0000)
000EFBE0 0050:
	_main_save_core_name (0000)
000EFC30 0020:
	_main_load_core (0000)
000EFC50 0020:
	_main_load_core_at_startup (0000)
000EFC70 0050:
	_main_load_core_name (0000)
000EFCC0 0050:
	_main_load_core_name_at_startup (0000)
000EFD10 0060:
	_main_switch_structure_bsp (0000)
000EFD70 0030:
	_main_skip (0000)
000EFDA0 0040:
	_main_queue_map_name (0000)
000EFDE0 0050:
	_code_000efde0 (0000)
000EFE30 0020:
	_main_goto_main_menu (0000)
000EFE50 0050:
	_main_menu_precache_resources (0000)
000EFEA0 0020:
	_main_menu_unload (0000)
000EFEC0 0010:
	_main_menu_ensure_player_queues_exist (0000)
000EFED0 0010:
	_main_menu_fade_active (0000)
000EFEE0 0010:
	_main_menu_switch_to_single_player (0000)
000EFEF0 0010:
	_main_set_game_connection_to_film_playback (0000)
000EFF00 0170:
	_main_get_solo_level_from_name (0000)
000F0070 0010:
	_main_get_current_solo_level (0000)
000F0080 0020:
	_main_get_solo_level_name (0000)
000F00A0 0010:
	_main_run_demos (0000)
000F00B0 0070:
	_code_000f00b0 (0000)
000F0120 01f0:
	_compute_window_bounds (0000)
000F0310 0040:
	_main_get_window_count (0000)
000F0350 00d0:
	_code_000f0350 (0000)
000F0420 0180:
	_code_000f0420 (0000)
000F05A0 0020:
	_code_000f05a0 (0000)
000F05C0 0030:
	_code_000f05c0 (0000)
000F05F0 00b0:
	_code_000f05f0 (0000)
000F06A0 0020:
	_code_000f06a0 (0000)
000F06C0 00e0:
	_code_000f06c0 (0000)
000F07A0 0030:
	_code_000f07a0 (0000)
000F07D0 0040:
	_code_000f07d0 (0000)
000F0810 0040:
	_code_000f0810 (0000)
000F0850 0060:
	_code_000f0850 (0000)
000F08B0 0020:
	_code_000f08b0 (0000)
000F08D0 0020:
	_code_000f08d0 (0000)
000F08F0 0040:
	_code_000f08f0 (0000)
000F0930 0010:
	_code_000f0930 (0000)
000F0940 0220:
	_code_000f0940 (0000)
000F0B60 0050:
	_code_000f0b60 (0000)
000F0BB0 0030:
	_code_000f0bb0 (0000)
000F0BE0 0010:
	_main_framerate_throttle_enabled (0000)
000F0BF0 05a0:
	_code_000f0bf0 (0000)
000F1190 0210:
	_main_rasterizer_throttle (0000)
000F13A0 0020:
	_code_000f13a0 (0000)
000F13C0 0020:
	_main_taking_screenshot (0000)
000F13E0 00b0:
	_main_movie_start (0000)
000F1490 0020:
	_main_movie_stop (0000)
000F14B0 0010:
	_main_stop_time (0000)
000F14C0 0010:
	_main_start_time (0000)
000F14D0 0010:
	_main_crash (0000)
000F14E0 0010:
	_main_print_version (0000)
000F14F0 00c0:
	_main_vertical_blank_interrupt_handler (0000)
000F15B0 0070:
	_main_save_current_solo_map (0000)
000F1620 00c0:
	_main_load_last_solo_map (0000)
000F16E0 0040:
	_main_save_map_no_timeout (0000)
000F1720 00e0:
	_main_load_ui_scenario (0000)
000F1800 0090:
	_main_menu_load (0000)
000F1890 0020:
	_main_roll_credits (0000)
000F18B0 0130:
	_main_pregame_render (0000)
000F19E0 01b0:
	_set_window_camera_values (0000)
000F1B90 0090:
	_main_present_frame (0000)
000F1C20 00c0:
	_code_000f1c20 (0000)
000F1CE0 0050:
	_code_000f1ce0 (0000)
000F1D30 01f0:
	_code_000f1d30 (0000)
000F1F20 02a0:
	_main_framerate_render (0000)
000F21C0 02a0:
	_halt_and_catch_fire (0000)
000F2460 0040:
	_main_loop_of_death (0000)
000F24A0 01c0:
	_code_000f24a0 (0000)
000F2660 0670:
	_main_loop (0000)
002795A8 003a:
	??_C@_0DK@GMPCKHNN@button_index?$DO?$DN0?5?$CG?$CG?5button_index?$DM@ (0000)
002795E4 001b:
	??_C@_0BL@EKABHJPH@c?3?2halo?2SOURCE?2main?2main?4c?$AA@ (0000)
00279600 0037:
	??_C@_0DH@DGKBOONK@?$CIgamepad_index?$DO?$DN0?$CJ?5?$CG?$CG?5?$CIgamepad_i@ (0000)
00279638 0013:
	??_C@_0BD@OOOKAGFE@j?$DMMAXIMUM_GAMEPADS?$AA@ (0000)
00279650 0049:
	??_C@_0EJ@DIAKEACK@?$CIdesired_controllers?$FLi?$FN?$DO?$DN0?$CJ?5?$CG?$CG?5?$CI@ (0000)
0027969C 002c:
	??_C@_0CM@EOEJOPGF@game_connection?$CI?$CJ?5?$DN?$DN?5_game_conne@ (0000)
002796C8 0009:
	??_C@_08FLLKDKH@core?4bin?$AA@ (0000)
002796D4 003b:
	??_C@_0DL@LKJEADLD@warning?0?5core?5file?5name?5will?5be?5@ (0000)
00279710 002c:
	??_C@_0CM@BPJFOCNH@tried?5to?5switch?5to?5invalid?5struc@ (0000)
0027973C 002c:
	??_C@_0CM@IOHNOMHF@tried?5to?5switch?5to?5current?5struc@ (0000)
00279768 0030:
	??_C@_0DA@FGIPPFOE@cannot?5skip?5more?5than?515?5frames?5@ (0000)
00279798 0029:
	??_C@_0CJ@GNBMIDNC@scenario?9?$DOtype?$DN?$DN_scenario_type_m@ (0000)
002797C4 000e:
	??_C@_0O@OJNPMJKK@num_players?$DO0?$AA@ (0000)
002797D4 0039:
	??_C@_0DJ@LGIIGICN@horizontal_index?$DO?$DN0?5?$CG?$CG?5horizonta@ (0000)
00279810 0033:
	??_C@_0DD@NNOBFMAG@vertical_index?$DO?$DN0?5?$CG?$CG?5vertical_in@ (0000)
00279844 0019:
	??_C@_0BJ@LDIFOEOI@player_index?$DMnum_players?$AA@ (0000)
00279860 0017:
	??_C@_0BH@PGKHPIFN@main_new_map?$CI?$CJ?5failed?4?$AA@ (0000)
00279878 0014:
	??_C@_0BE@HPJEDLPC@game_load?$CI?$CJ?5failed?4?$AA@ (0000)
00279890 0041:
	??_C@_0EB@NLDLOJCN@manual?5skipping?5doesn?8t?5work?5out@ (0000)
002798D4 000c:
	??_C@_0M@NBLPJHAH@unsafe?5save?$AA@ (0000)
002798E0 0017:
	??_C@_0BH@JAFGAFKC@gave?5up?5trying?5to?5save?$AA@ (0000)
002798F8 001f:
	??_C@_0BP@JOHDPJOL@?$DLcore_load_name_at_startup?5?$CFs?6?$AA@ (0000)
00279918 0004:
	??_C@_03CCGKKFHG@a?$CLt?$AA@ (0000)
0027991C 000d:
	??_C@_0N@HMFDKLFI@map_name?5?$CFs?6?$AA@ (0000)
0027992C 0003:
	??_C@_02BKFDOEMK@wt?$AA@ (0000)
00279930 000f:
	??_C@_0P@JFNDGJMB@d?3?2?$CFs_init?4txt?$AA@ (0000)
00279940 001e:
	??_C@_0BO@EFIKKGLE@?$CFs_slow_?$CFd_?$CFd_?$CFd_?$CFd_?$CFd_?$CFd?4bin?$AA@ (0000)
00279960 0008:
	__real@3fa26e978d4fdf3c (0000)
00279968 0013:
	??_C@_0BD@BANPCAEP@?5des?5?$CFd?5targ?$CF6I64d?$AA@ (0000)
0027997C 000d:
	??_C@_0N@ONKBMNKN@?5MAINTAIN?5?$CFd?$AA@ (0000)
0027998C 000d:
	??_C@_0N@MLBLHBF@?5RESTORE?5?5?$CFd?$AA@ (0000)
0027999C 000d:
	??_C@_0N@KHJNGILI@?5FAILDOWN?5?$CFd?$AA@ (0000)
002799AC 000d:
	??_C@_0N@KAJPDIPB@?$CI?$CFs?$CF2d?1?$CF2d?$CJ?5?$AA@ (0000)
002799BC 0003:
	??_C@_02LEBOADDI@dn?$AA@ (0000)
002799C0 000c:
	??_C@_0M@FONKJGHM@?$CIok?5?5?5?$CF2d?$CJ?5?$AA@ (0000)
002799CC 0006:
	??_C@_05MPKPLMMK@ignor?$AA@ (0000)
002799D4 0009:
	??_C@_08NGBFCLJE@?$CI?$CFs?$CF2d?$CJ?5?$AA@ (0000)
002799E0 0006:
	??_C@_05KGKFECIJ@fail?5?$AA@ (0000)
002799E8 003a:
	??_C@_0DK@KGLGNIMB@last?$CF6I64d?5init?$CF6I64d?5achv?$CF6I64d@ (0000)
00279A24 0019:
	??_C@_0BJ@GBFFHJIM@?$CF6I64d?$CItarg?$CF6I64d?5?$CFs?$CF2d?$CJ?$AA@ (0000)
00279A40 0009:
	??_C@_08EEAEDAMO@LAPSED?5?5?$AA@ (0000)
00279A4C 0009:
	??_C@_08KMBEHCPI@SYNCED?5?5?$AA@ (0000)
00279A58 0009:
	??_C@_08PLAGFMEO@THROTTLE?$AA@ (0000)
00279A68 004a:
	??_C@_0EK@OBDHCGCK@stuck?5waiting?5for?5VBLANK?5callbac@ (0000)
00279AB4 0006:
	??_C@_05PAONDCEJ@movie?$AA@ (0000)
00279ABC 0019:
	??_C@_0BJ@MFOKCFOP@main_globals?4movie?$DN?$DNNULL?$AA@ (0000)
00279AD8 002a:
	??_C@_0CK@IJIKLLCA@chucky?5was?5here?$CB?5?5NULL?5belongs?5t@ (0000)
00279B04 0031:
	??_C@_0DB@HPIOCFDH@halobeta?5xbox?501?401?414?42342?5Jan?5@ (0000)
00279B38 0038:
	??_C@_0DI@IKBOMHNJ@Couldn?8t?5create?5a?5file?5to?5write?5@ (0000)
00279B70 0011:
	??_C@_0BB@HAHOOKLD@z?3?2last_solo?4txt?$AA@ (0000)
00279B84 0028:
	??_C@_0CI@KPDFMEMF@?$CBmain_globals?4main_menu_scenario@ (0000)
00279BAC 000d:
	??_C@_0N@CBIELCEF@levels?2ui?2ui?$AA@ (0000)
00279BBC 0023:
	??_C@_0CD@IMDNHNHI@congratulations?0?5you?5won?5the?5gam@ (0000)
00279BE0 0014:
	??_C@_0BE@BDDOCJAN@movie?2frame?$CF06d?4tga?$AA@ (0000)
00279BF4 0019:
	??_C@_0BJ@CKCGDFO@error?5opening?5saved?5film?$AA@ (0000)
00279C10 0015:
	??_C@_0BF@LPIHHLNO@?$CFdscreenshot?$CFd?$CFd?4tif?$AA@ (0000)
00279C28 003b:
	??_C@_0DL@LMMABMNB@halobeta?5xbox?501?401?414?42342?5buil@ (0000)
00279C64 001f:
	??_C@_0BP@HEAODFIJ@old?5tags?2internal?5system?5plain?$AA@ (0000)
00279C84 0012:
	??_C@_0BC@FLAPBDJB@end?5of?5saved?5film?$AA@ (0000)
00279C98 0018:
	??_C@_0BI@HBMJOOEK@the?5game?5host?5went?5down?$AA@ (0000)
00307818 0034:
	_global_difficulty_level (0000)
	_player_spawn_count (0004)
	_global_frame_rate_throttle (0006)
	_global_screenshot_size (0008)
00455750 0a63:
	_bss_00455750 (0000)
	_debug_force_frame_rate_update (06d0)
	_debug_no_drawing (06d1)
	_debug_game_save (06d2)
	_debug_frame_rate (06d3)
	_display_framerate (06d4)
	_display_vblank_deltas (06d5)
	_display_precache_progress (06d6)
	_global_screenshot_count (06d8)
*/

/* ---------- headers */

#ifdef HALO_LINUX
#include "coop_progress.h"
#endif
#include "cseries.h"
#include "errors.h"
#include "cseries/profile.h"
#include "cseries/cseries_windows.h"
#include "main.h"
#ifdef HALO_LINUX
#include "frame_timing.h"
#include "tick_thread.h"
#include "view_distance.h"
#include "render_epoch.h"
void platform_log(const char *format, ...);
#endif
#include "real_math.h"
#include <math.h>
#include "game.h"
#include "game_engine.h"
#include "game/cheats.h"
#include "game/player_control.h"
#include "game/player_control_runtime.h"
#include "game/players.h"
#include "game/local_players.h"
#include "game/player_queues_new.h"
#include "integer_math.h"
#include "main/main_runtime.h"
#include "input.h"
#include "shell.h"
#include "event_manager.h"
#include "telnet_console.h"
#include "ui_widget.h"
#include "editor_stubs.h"
#include "console.h"
#include "debug_keys.h"
#include "scenario.h"
#include "scenario/scenario_definitions.h"
#include "cache/cache_files.h"
#include "cache/predicted_resources.h"
#include "bitmaps/bitmap_group.h"
#include "bitmaps/bitmaps_internal.h"
#include "bitmaps/tiff_file.h"
#include "interface/hud.h"
#include "interface/hud_definitions.h"
#include "interface/attract_mode.h"
#include "interface/interface.h"
#include "interface/terminal.h"
#include "saved games/player_profile.h"
#include "saved games/game_state.h"
#include "sound/sound_manager.h"
#include "rasterizer/rasterizer.h"
#include "rasterizer/rasterizer_debug.h"
#include "rasterizer/rasterizer_debug_options.h"
#include "bink/bink_playback.h"
#include "main/d3d_intimacy.h"
#include "networking/network_game_globals.h"
#include "networking/network_game_manager.h"
#include "networking/network_server_manager.h" /* port: a co-op game's level won */
#include "network_coop.h" /* port: port/linux/game/network_coop.c */
#include "camera/director.h"
#include "camera/observer.h"
#include "objects/objects.h"
#include "models/model_definitions.h"
#include "objects/object_definitions.h"
#include "objects/damage.h"
#include "game/game_globals.h"
#include "objects/damage_effect_definitions.h"
#include "effects/effect_definitions.h"
#include "items/projectile_definitions.h"
#include "items/projectiles.h"
#include "physics/breakable_surfaces.h"
#include "physics/collision_model_definitions.h"
#include "devices/devices.h" /* port: @where logs the devices */
#ifdef HALO_LINUX
/* (@seat) */
#include "ai/actors.h" /* port, test: the campaign harness on Halo CE levels */
#include "ai/ai_script.h"
#include "units/units.h"
#include "units/unit_definitions.h"
#endif
#include "cutscene/cinematics.h"
#include "effects/player_effects.h"
#include "effects/effects.h"
#include "physics/collision_usage.h"
#include "physics/collision_debug.h"
#include "hs/hs.h"
#ifdef HALO_LINUX
#include "load_profile.h"
#include "custom_edition_cache.h" /* port: custom_edition_level_name */
#include "custom_edition_maps.h" /* port: custom_edition_maps_campaign_next_level */
#include "custom_edition_mods.h" /* port: custom_edition_mods_level_name */
#endif
#include "render/render.h"
#include "text/draw_string.h"
#include "text/font_group.h"
#include "tag_files/files.h"

/* ---------- constants */

enum
{
	_bitmap_format_x8r8g8b8 = 10,
};

enum
{
	_text_justification_left = 0,
	_text_justification_right,
};

/* ---------- macros */

/* ---------- structures */

/*
struct _main_globals
{
	long long last_time_clocks; // 0x0
	unsigned long last_time_msec; // 0x8
	long long last_render_clocks; // 0x10
	long long last_vblank_index; // 0x18
	long long last_initial_vblank_index; // 0x20
	long long last_achievable_vblank_index; // 0x28
	long long last_present_vblank_index; // 0x30
	unsigned char did_time_overflow_occur; // 0x38
	float seconds_elapsed; // 0x3C
	short connection; // 0x40
	unsigned short screenshot_identifier; // 0x42
	bitmap_data *movie; // 0x44
	long recording_start_tick; // 0x48
	long recording_stop_tick; // 0x4C
	long recording_frame_index; // 0x50
	float recording_dt; // 0x54
	unsigned char reset_map; // 0x58
	unsigned char rename_map; // 0x59
	unsigned char revert_map; // 0x5A
	unsigned char skip_cinematic; // 0x5B
	unsigned char save_map; // 0x5C
	unsigned char save_map_safely; // 0x5D
	unsigned char save_map_timeout; // 0x5E
	unsigned char saving_map; // 0x5F
	long ticks_until_next_save_check; // 0x60
	long ticks_unable_to_save; // 0x64
	unsigned long map_change_load_timer; // 0x68
	short safe_intervals; // 0x6C
	unsigned char won_map; // 0x6E
	unsigned char lost_map; // 0x6F
	unsigned char respawn; // 0x70
	unsigned char save_core; // 0x71
	unsigned char load_core; // 0x72
	unsigned char load_core_at_startup; // 0x73
	short switch_to_structure_bsp_index; // 0x74
	unsigned char main_menu_scenario_loaded; // 0x76
	unsigned char want_to_be_at_main_menu; // 0x77
	unsigned char run_xdemos; // 0x78
	unsigned char fade_to_dashboard; // 0x79
	unsigned char exit_to_dashboard; // 0x7A
	unsigned char want_to_exit; // 0x7B
	long idle_timeout; // 0x7C
	long idle_last_interesting; // 0x80
	long idle_last_activity; // 0x84
	unsigned char playback_last_recording; // 0x88
	unsigned char halt_time_scale; // 0x89
	unsigned char restart_time; // 0x8A
	unsigned char load_last_solo_level; // 0x8B
	unsigned char cutscene_skip; // 0x8C
	short skip_ticks; // 0x8E
	short loss_timer; // 0x90
	short respawn_timer; // 0x92
	unsigned char queue_map; // 0x94
	unsigned char pad0[3]; // 0x95
	unsigned char solo_try_and_load_from_persistent_storage; // 0x98
	char soloplayer_map_name[256]; // 0x99
	char multiplayer_map_name[256]; // 0x199
	char queued_map_name[256]; // 0x299
	unsigned char want_to_connect; // 0x399
	char connect_address[32]; // 0x39A
	char connect_password[9]; // 0x3BA
	short vblank_interval_current; // 0x3C4
	short vblank_interval_minimum; // 0x3C6
	unsigned char vblank_interval_held; // 0x3C8
	short vblank_failure_count[6]; // 0x3CA
	long long vblank_last_failure_time[6]; // 0x3D8
	unsigned long *vblank_flip_counter; // 0x408
	short vblank_flip_delta_next_index; // 0x40C
	short vblank_flip_deltas[15]; // 0x40E
};
*/

struct _main_globals
{
	unsigned long frame_start_milliseconds;
	byte reserved04[4];
	union
	{
		__int64 rasterizer_target_index;
		struct
		{
			unsigned long rasterizer_frame_index;
			unsigned long rasterizer_vertical_blank_index;
		};
	};
	__int64 rasterizer_initial_index;
	__int64 rasterizer_throttle_start_index;
	__int64 rasterizer_throttle_end_index;
	real seconds_elapsed;
	short connection;
	unsigned short screenshot_identifier;
	struct bitmap_data *movie;
	long recording_start_tick;
	long recording_stop_tick;
	long recording_frame_index;
	real recording_dt;
	boolean reset_map;
	boolean defer_map_change;
	boolean revert_map;
	boolean skip_cinematic;
	boolean saving_map;
	boolean save_map_safely;
	boolean save_map_timeout;
	boolean save_map_completed;
	long ticks_until_next_save_check;
	long ticks_unable_to_save;
	unsigned long map_change_load_timer;
	short safe_intervals;
	boolean won_map;
	boolean lost_map;
	boolean respawn;
	boolean save_core;
	boolean load_core;
	boolean load_core_at_startup;
	short switch_to_structure_bsp_index;
	boolean main_menu_scenario_loaded;
	boolean want_to_be_at_main_menu;
	boolean run_xdemos;
	boolean playback_last_recording;
	boolean halt_time_scale;
	boolean restart_time;
	boolean load_last_solo_level;
	boolean skip;
	short skip_ticks;
	short loss_timer;
	short respawn_timer;
	boolean queue_map;
	byte __unknown121[0x3];
	boolean allow_persistent_storage;
	char soloplayer_map_name[256];
	char multiplayer_map_name[256];
	char queued_map_name[256];
	char core_name[64];
	byte reserved3B5;
	short vblank_interval_current;
	short vblank_interval_requested;
	boolean vblank_interval_held;
	byte reserved3BB;
	short vblank_failure_counts[6];
	__int64 vblank_last_failure_indices[6];
	volatile unsigned int *d3d_flip_count;
	short vblank_flip_delta_index;
	short vblank_flip_deltas[15];
	char vblank_debug_string[0x200];
	byte reserved61C[4];
};

typedef char main_hud_globals_font_tag_index_offset_assert[
	offsetof(struct hud_globals_definition, messaging.single_player_font.index) == 0x54 ? 1 : -1];

typedef char main_globals_size_assert[
	sizeof(struct _main_globals) == 0x620 ? 1 : -1];
typedef char main_globals_frame_start_milliseconds_offset_assert[
	offsetof(struct _main_globals, frame_start_milliseconds) == 0x00 ? 1 : -1];
typedef char main_globals_rasterizer_target_index_offset_assert[
	offsetof(struct _main_globals, rasterizer_target_index) == 0x08 ? 1 : -1];
typedef char main_globals_rasterizer_initial_index_offset_assert[
	offsetof(struct _main_globals, rasterizer_initial_index) == 0x10 ? 1 : -1];
typedef char main_globals_rasterizer_throttle_start_index_offset_assert[
	offsetof(struct _main_globals, rasterizer_throttle_start_index) == 0x18 ? 1 : -1];
typedef char main_globals_rasterizer_throttle_end_index_offset_assert[
	offsetof(struct _main_globals, rasterizer_throttle_end_index) == 0x20 ? 1 : -1];
typedef char main_globals_seconds_elapsed_offset_assert[
	offsetof(struct _main_globals, seconds_elapsed) == 0x28 ? 1 : -1];
typedef char main_globals_connection_offset_assert[
	offsetof(struct _main_globals, connection) == 0x2C ? 1 : -1];
typedef char main_globals_movie_offset_assert[
	offsetof(struct _main_globals, movie) == 0x30 ? 1 : -1];
typedef char main_globals_defer_map_change_offset_assert[
	offsetof(struct _main_globals, defer_map_change) == 0x45 ? 1 : -1];
typedef char main_globals_reset_map_offset_assert[
	offsetof(struct _main_globals, reset_map) == 0x44 ? 1 : -1];
typedef char main_globals_revert_map_offset_assert[
	offsetof(struct _main_globals, revert_map) == 0x46 ? 1 : -1];
typedef char main_globals_skip_cinematic_offset_assert[
	offsetof(struct _main_globals, skip_cinematic) == 0x47 ? 1 : -1];
typedef char main_globals_saving_map_offset_assert[
	offsetof(struct _main_globals, saving_map) == 0x48 ? 1 : -1];
typedef char main_globals_save_map_safely_offset_assert[
	offsetof(struct _main_globals, save_map_safely) == 0x49 ? 1 : -1];
typedef char main_globals_won_map_offset_assert[
	offsetof(struct _main_globals, won_map) == 0x5A ? 1 : -1];
typedef char main_globals_halt_time_scale_offset_assert[
	offsetof(struct _main_globals, halt_time_scale) == 0x66 ? 1 : -1];
typedef char main_globals_respawn_timer_offset_assert[
	offsetof(struct _main_globals, respawn_timer) == 0x6E ? 1 : -1];
typedef char main_globals_loss_timer_offset_assert[
	offsetof(struct _main_globals, loss_timer) == 0x6C ? 1 : -1];
typedef char main_globals_allow_persistent_storage_offset_assert[
	offsetof(struct _main_globals, allow_persistent_storage) == 0x74 ? 1 : -1];
typedef char main_globals_soloplayer_map_name_offset_assert[
	offsetof(struct _main_globals, soloplayer_map_name) == 0x75 ? 1 : -1];
typedef char main_globals_multiplayer_map_name_offset_assert[
	offsetof(struct _main_globals, multiplayer_map_name) == 0x175 ? 1 : -1];
typedef char main_globals_core_name_offset_assert[
	offsetof(struct _main_globals, core_name) == 0x375 ? 1 : -1];
typedef char main_globals_vblank_interval_current_offset_assert[
	offsetof(struct _main_globals, vblank_interval_current) == 0x3B6 ? 1 : -1];
typedef char main_globals_vblank_interval_requested_offset_assert[
	offsetof(struct _main_globals, vblank_interval_requested) == 0x3B8 ? 1 : -1];
typedef char main_globals_vblank_interval_held_offset_assert[
	offsetof(struct _main_globals, vblank_interval_held) == 0x3BA ? 1 : -1];
typedef char main_globals_vblank_failure_counts_offset_assert[
	offsetof(struct _main_globals, vblank_failure_counts) == 0x3BC ? 1 : -1];
typedef char main_globals_vblank_last_failure_indices_offset_assert[
	offsetof(struct _main_globals, vblank_last_failure_indices) == 0x3C8 ? 1 : -1];
typedef char main_globals_d3d_flip_count_offset_assert[
	offsetof(struct _main_globals, d3d_flip_count) == 0x3F8 ? 1 : -1];
typedef char main_globals_vblank_flip_delta_index_offset_assert[
	offsetof(struct _main_globals, vblank_flip_delta_index) == 0x3FC ? 1 : -1];
typedef char main_globals_vblank_flip_deltas_offset_assert[
	offsetof(struct _main_globals, vblank_flip_deltas) == 0x3FE ? 1 : -1];
typedef char main_globals_vblank_debug_string_offset_assert[
	offsetof(struct _main_globals, vblank_debug_string) == 0x41C ? 1 : -1];

struct game_options
{
	unsigned long flags;
	short code_version;
	short difficulty;
	unsigned long random_seed;
	char map_name[256];
};

typedef char game_options_size_assert[
	sizeof(struct game_options) == 0x10C ? 1 : -1];

#pragma pack(push, 1)
struct _screenshot_and_framerate_globals
{
	short count;
	byte reserved002[6];
	struct render_window windows[MAXIMUM_WINDOWS + 1];
	real framerate_samples[8];
	word framerate_flags;
	char framerate_sample_index;
	boolean framerate_active;
	char framerate_counter;
	boolean framerate_reset;
	boolean halt_recursion_lock;
};
#pragma pack(pop)

typedef char screenshot_and_framerate_globals_size_assert[
	sizeof(struct _screenshot_and_framerate_globals) == 0x38B ? 1 : -1];

#ifdef HALO_DEDICATED_SERVER
#include "dedicated_server.h"
#endif
#include "physics/collisions.h"
#ifdef HALO_LINUX
#include "../../port/linux/game/h2_level_fast.h" /* (perf/ce-floor-2) the Halo 2 level tests inline */
#endif
#ifdef HALO_LINUX
void network_test_update(boolean main_menu_loaded, real seconds);
/* port/linux/game/game_chat.c */
void game_chat_update(void);
/* the offline bots' playlist (port/linux/game/bots_playlist.c) */
void bots_playlist_update(int main_menu_loaded, float seconds);
/* the Vita settings panel's Host a game and Join a game
(port/linux/game/system_link_shortcut.c) */
void system_link_shortcut_update(boolean main_menu_loaded);
/* (debug) HALO_TEST_PAD's presses start at the main menu (port/linux/src/xinput_sdl.c) */
void test_input_main_menu(int loaded);
#endif

/* ---------- prototypes */

static long sort_desired_local_player_controllers(
	short const *a,
	short const *b);
static void main_setup_connection(
	void);
static void main_initialize_time(
	void);
static void main_skip_private(
	void);
static void main_update_time(
	void);
static void main_frame_rate_debug(
	void);

static void main_new_map(
	struct game_options *options);
#ifdef HALO_LINUX
/* (scenario.c; NULL once a failed structure bsp switch left none - read
raw: global_structure_bsp_get asserts it is there) */
extern struct structure_bsp *global_structure_bsp;
#endif
extern void scripted_camera_set(
	word camera_point_index0,
	word camera_point_index1,
	long transition_time);

/* ---------- globals */

short global_difficulty_level = 1;
short player_spawn_count = 1;
boolean global_frame_rate_throttle = TRUE;
short global_screenshot_size = 1;

static char const *scenario_paths[10] =
{
	"levels\\a10\\a10",
	"levels\\a30\\a30",
	"levels\\a50\\a50",
	"levels\\b30\\b30",
	"levels\\b40\\b40",
	"levels\\c10\\c10",
	"levels\\c20\\c20",
	"levels\\c40\\c40",
	"levels\\d20\\d20",
	"levels\\d40\\d40"
};

static struct _main_globals main_globals = { 0 };
/* Keep the original globals layout; these clocks belong to pending requests. */
static long main_loss_last_tick;
static long main_respawn_last_tick;
boolean debug_force_frame_rate_update = FALSE;
#ifdef HALO_DEDICATED_SERVER
/* (port) a dedicated server draws nothing: it has no player to draw for
(port/linux/game/dedicated_server.c) */
boolean debug_no_drawing = TRUE;
#else
boolean debug_no_drawing = FALSE;
#endif
boolean debug_game_save = FALSE;
boolean debug_frame_rate = FALSE;
boolean display_framerate = FALSE;
boolean display_vblank_deltas = FALSE;
boolean display_precache_progress = FALSE;
struct _screenshot_and_framerate_globals global_screenshot_count = { 0 };

/* ---------- public code */

real main_get_seconds_elapsed(
	void)
{
	return main_globals.seconds_elapsed;
}

boolean gamepad_button_is_down(
	short button_index)
{
	short gamepad_index;
	boolean result = FALSE;

	match_assert("c:\\halo\\SOURCE\\main\\main.c", 245,
		button_index>=0 && button_index<NUMBER_OF_GAMEPAD_BUTTONS);
	gamepad_index = 0;

	do
	{
		if (input_has_gamepad(gamepad_index))
			break;

		gamepad_index++;
	}
	while (gamepad_index < MAXIMUM_GAMEPADS);

	if (gamepad_index < MAXIMUM_GAMEPADS)
	{
		struct gamepad_state const *gamepad = input_get_gamepad_state(gamepad_index);

		result = gamepad->buttons[button_index] > 0;
	}

	return result;
}

/* port: declared, not left implicit: an undeclared call reads its result as a whole
int, where these narrower results fill only part of the register (an x86 build with
link-time optimisation read the rest as garbage: every init.txt command was refused as
"playing in another's game"; the Vita's ARM ABI widens them, but see tools/vita_build.py) */
short player_ui_get_single_player_local_player_controller(short local_player_index);

static void create_local_players(
	void)
{
	short used_controllers[MAXIMUM_GAMEPADS];
	short default_controllers[MAXIMUM_GAMEPADS];
	short desired_controllers[MAXIMUM_GAMEPADS];
	long i;
	long j;
	long player;
	short gamepad_index;

	if (main_globals.main_menu_scenario_loaded)
	{
		player = player_new(0, NONE, 0, NULL);
		local_player_set_player_index(
			0,
			player);
	}
	else
	{
		csmemset(used_controllers, NONE, sizeof(used_controllers));
		csmemset(desired_controllers, NONE, sizeof(desired_controllers));
		default_controllers[0] = 0;
		default_controllers[1] = 1;
		default_controllers[2] = 2;
		default_controllers[3] = 3;

		match_assert(
			"c:\\halo\\SOURCE\\main\\main.c",
			741,
			game_connection() == _game_connection_local);
		for (i = 0; i < player_spawn_count; i++)
		{
			gamepad_index =
				player_ui_get_single_player_local_player_controller(i);
			desired_controllers[i] = gamepad_index;
			if (desired_controllers[i] == NONE)
				desired_controllers[i] = default_controllers[i];
			match_assert(
				"c:\\halo\\SOURCE\\main\\main.c",
				755,
				(desired_controllers[i]>=0) && (desired_controllers[i]<MAXIMUM_GAMEPADS));

			if (used_controllers[desired_controllers[i]] != NONE)
			{
				for (j = 0; j < MAXIMUM_GAMEPADS; j++)
				{
					if (used_controllers[j] == NONE)
					{
						desired_controllers[i] = (short)j;
						used_controllers[(short)j] = (short)j;
						break;
					}
				}
				match_assert(
					"c:\\halo\\SOURCE\\main\\main.c",
					768,
					j<MAXIMUM_GAMEPADS);
			}
			else
			{
				used_controllers[desired_controllers[i]] = desired_controllers[i];
			}
		}

		qsort(
			desired_controllers,
			MAXIMUM_GAMEPADS,
			sizeof(*desired_controllers),
			(int (__cdecl *)(void const *, void const *))sort_desired_local_player_controllers);
		for (i = 0; i < player_spawn_count; i++)
		{
			gamepad_index = desired_controllers[i];
			match_assert(
				"c:\\halo\\SOURCE\\main\\main.c",
				784,
				(gamepad_index>=0) && (gamepad_index<MAXIMUM_GAMEPADS));
			player = player_new(0, NONE, gamepad_index, NULL);
			local_player_set_player_index(
				gamepad_index,
				player);
		}
	}

	return;
}

void game_connection_set(
	short connection)
{
	main_globals.connection = connection;
	return;
}

short game_connection(
	void)
{
	return main_globals.connection;
}

#ifdef HALO_LINUX
/* (port) whether the main menu is up and no network game holds the game:
nothing is lost if the game restarts now (vita_ce_installer.c) */
int halo_main_menu_idle(void)
{
	return main_globals.main_menu_scenario_loaded && main_globals.connection == _game_connection_local;
}

/* (port) whether the main menu's map is the one loaded, a network game's
search or lobby there or not (latency_meter.c: no meter over the menus) */
int halo_main_menu_loaded(void)
{
	return main_globals.main_menu_scenario_loaded;
}

/* (port) whether the arrays data.c holds to the Xbox's sizes are held now:
a local game, unless HALO_XBOX_PARTICLE_LIMITS=0 (data.c datum_new_limit) */
int halo_local_limits_active(void)
{
	static int enabled = -1;

	if (enabled < 0)
	{
		extern char *getenv(const char *name);
		extern int atoi(const char *text);
		const char *setting = getenv("HALO_XBOX_PARTICLE_LIMITS");

		enabled = !setting || atoi(setting) != 0;
	}
	return enabled && game_connection() == _game_connection_local;
}
#endif

void main_disallow_persistent_storage(
	void)
{
	main_globals.allow_persistent_storage = FALSE;
	return;
}

void main_defer_map_map_change(
	void)
{
	main_globals.defer_map_change = FALSE;
	return;
}

char *main_get_map_name(
	void)
{
	return main_globals.soloplayer_map_name;
}

char *main_get_multiplayer_map_name(
	void)
{
	return main_globals.multiplayer_map_name;
}

short main_get_difficulty(
	void)
{
	return global_difficulty_level;
}

boolean main_saving_map(
	void)
{
	return main_globals.saving_map;
}

#ifdef HALO_LINUX
static void main_checkpoint_cancelled(char const *by);
static void main_map_request_log(char const *what);
#endif

void main_save_cancel(
	void)
{
#ifdef HALO_LINUX
	main_checkpoint_cancelled("game_save_cancel");
#endif
	main_globals.saving_map = FALSE;
	return;
}

void main_won_map(
	void)
{
	main_globals.saving_map = FALSE;
	main_globals.won_map = TRUE;
	return;
}

#ifdef HALO_LINUX
/* (port, game.c) whether the game is lost, its revert asked for */
boolean main_port_map_lost(
	void)
{
	return main_globals.lost_map;
}
#endif

void main_lost_map(
	void)
{
#ifdef HALO_LINUX
	/* port: Halo 2's main menu scene (port/linux/game/h2_menu.c) has no
	player to lose: its camera is its scripts' */
	{
		extern boolean h2_menu_scene(void);

		if (h2_menu_scene())
			return;
	}
	if (!main_globals.lost_map)
		main_map_request_log("game lost (back to the last checkpoint in 3 s)");
	main_checkpoint_cancelled("a lost game");
#endif
	if (!main_globals.lost_map)
	{
		main_globals.loss_timer = 0;
		main_loss_last_tick = game_time_get();
	}
	main_globals.saving_map = FALSE;
	main_globals.lost_map = TRUE;
	return;
}

void main_stop_time(
	void)
{
	main_globals.halt_time_scale = FALSE;
	main_globals.restart_time = FALSE;
	return;
}

void main_start_time(
	void)
{
	main_globals.restart_time = TRUE;
	return;
}

void main_reset_map(
	void)
{
#ifdef HALO_LINUX
	if (!main_globals.reset_map)
		main_map_request_log("map reset");
#endif
	main_globals.switch_to_structure_bsp_index = NONE;
	main_globals.saving_map = FALSE;
	main_globals.reset_map = TRUE;
	main_globals.lost_map = FALSE;
	return;
}

void main_revert_map(
	void)
{
#ifdef HALO_LINUX
	if (!main_globals.revert_map)
		main_map_request_log("revert to the last checkpoint");
	main_checkpoint_cancelled("a revert");
#endif
	main_globals.switch_to_structure_bsp_index = NONE;
	main_globals.saving_map = FALSE;
	main_globals.revert_map = TRUE;
	main_globals.lost_map = FALSE;
	return;
}

#ifdef HALO_LINUX
/* port (h2_ai.c): whether a checkpoint asked for is still to be taken */
boolean main_checkpoint_pending(
	void)
{
	return main_globals.saving_map;
}

/* port (h2_ai.c): whether that checkpoint is one taken at once (game_save_immediate,
cinematic_skip_start's), not when safe */
boolean main_checkpoint_pending_immediate(
	void)
{
	return main_globals.saving_map && !main_globals.save_map_safely;
}
#endif

#ifdef HALO_LINUX
/* (tick_hash.c) whether the main menu's scenery scene is the loaded map: its objects are the menu's own
(built by workers when they finish), not the simulation under test */
int halo_tick_hash_main_menu_loaded(void)
{
	return main_globals.main_menu_scenario_loaded;
}
#endif

void main_skip_cinematic(
	void)
{
#ifdef HALO_LINUX
	main_checkpoint_cancelled("a cinematic skip");
#endif
	main_globals.switch_to_structure_bsp_index = NONE;
	main_globals.saving_map = FALSE;
	main_globals.skip_cinematic = TRUE;
	return;
}

#ifdef HALO_LINUX
static void main_checkpoint_asked(char const *how);
#endif

#ifdef HALO_LINUX
/* port: on a Halo 2 level, a save asked for while a revert is waiting is
dropped: Halo 2's game_revert takes the game back at once, so nothing a
script asks for after it in the same tick happens. Here the revert waits
for the end of the tick and the save was taken first, so the revert
landed on it - 06a's cinematic_skip_stop after x06 then C06_intro's
cinematic_skip_start: the game went back to the second save, reverted,
and C06_intro was skipped */
static boolean main_h2_save_dropped_for_revert(char const *how)
{
	boolean h2_scripts_level(void);

	if (main_globals.revert_map && h2_scripts_level_fast())
	{
		platform_log("checkpoint: %s asked for by %s at tick %ld dropped: a revert waits", how,
			hs_runtime_get_executing_thread_name(), game_in_progress() ? (long)game_time_get() : 0L);
		return TRUE;
	}
	return FALSE;
}
#endif

void main_save_map_nonsafe(
	void)
{
#ifdef HALO_LINUX
	if (main_h2_save_dropped_for_revert("game_save_totally_unsafe"))
		return;
	main_checkpoint_asked("game_save_totally_unsafe");
#endif
	main_globals.saving_map = TRUE;
	main_globals.save_map_safely = FALSE;
	return;
}

void main_respawn(
	boolean in_multiplayer)
{
	if (!main_globals.respawn)
	{
		main_globals.respawn_timer = 0;
		main_respawn_last_tick = game_time_get();
	}
	main_globals.respawn = TRUE;
	if (in_multiplayer)
		main_globals.respawn_timer = 92;
	return;
}

void main_save_core(
	void)
{
	main_globals.save_core = TRUE;
	csstrcpy(main_globals.core_name, "core.bin");
	return;
}

void main_save_core_name(
	char const *core_name)
{
	match_vwarn("c:\\halo\\SOURCE\\main\\main.c", 0x3a5, csstrlen(core_name) < 64, "warning, core file name will be truncated to 63 characters");
	csstrncpy(main_globals.core_name, core_name, 63);
	main_globals.save_core = TRUE;
	return;
}

void main_load_core(
	void)
{
	main_globals.load_core = TRUE;
	csstrcpy(main_globals.core_name, "core.bin");
	return;
}

void main_load_core_at_startup(
	void)
{
	main_globals.load_core_at_startup = TRUE;
	csstrcpy(main_globals.core_name, "core.bin");
	return;
}

void main_load_core_name(
	char const *core_name)
{
	match_vwarn("c:\\halo\\SOURCE\\main\\main.c", 0x3c9, csstrlen(core_name) < 64, "warning, core file name will be truncated to 63 characters");
	csstrncpy(main_globals.core_name, core_name, 63);
	main_globals.load_core = TRUE;
	return;
}

void main_load_core_name_at_startup(
	char const *core_name)
{
	match_vwarn("c:\\halo\\SOURCE\\main\\main.c", 0x3d7, csstrlen(core_name) < 64, "warning, core file name will be truncated to 63 characters");
	csstrncpy(main_globals.core_name, core_name, 63);
	main_globals.load_core_at_startup = TRUE;
	return;
}

void main_switch_structure_bsp(
	short structure_bsp_index)
{
	struct scenario *scenario = global_scenario_get();
	if (structure_bsp_index < 0 || structure_bsp_index >= scenario->structure_bsp_references.count)
	{
		console_warning("tried to switch to invalid structure-bsp %d", structure_bsp_index);
		return;
	}
	if (structure_bsp_index == global_structure_bsp_index)
	{
		console_warning("tried to switch to current structure-bsp %d", structure_bsp_index);
		return;
	}
	main_globals.switch_to_structure_bsp_index = structure_bsp_index;
	hud_load(TRUE);
	return;
}

void main_goto_main_menu(
	void)
{
	main_globals.switch_to_structure_bsp_index = NONE;
	main_globals.saving_map = FALSE;
	main_globals.want_to_be_at_main_menu = TRUE;
	return;
}

static void main_queue_map_private(
	void)
{
	real progress;
	if (cache_files_precache_in_progress() && cache_files_precache_map_status(&progress) == 1)
		cache_files_precache_map_end();
	if (!cache_files_precache_in_progress())
	{
		cache_files_precache_map_begin(main_globals.queued_map_name, FALSE);
		main_globals.queue_map = FALSE;
	}
	return;
}

void main_menu_precache_resources(
	void)
{
	struct scenario *scenario = global_scenario_get();
	if (scenario)
	{
		match_assert("c:\\halo\\SOURCE\\main\\main.c", 0x46d, scenario->type==_scenario_type_main_menu);
		predicted_resources_precache(&scenario->predicted_ui_resources);
	}
	return;
}

void main_menu_unload(
	void)
{
	ui_stop_main_menu_music();
	main_menu_active(FALSE);
	main_globals.main_menu_scenario_loaded = FALSE;
	return;
}

void main_menu_load(
	void)
{
	if (!main_globals.main_menu_scenario_loaded)
		main_load_ui_scenario(FALSE);
	main_screen_shell_load();
	main_menu_precache_resources();
	update_server_delete();
	update_server_new();
	update_server_start();
	game_time_dispose_from_old_map();
	game_time_initialize_for_new_map();
	game_time_start();
	hs_runtime_dispose_from_old_map();
	hs_runtime_initialize_for_new_map();
	main_globals.want_to_be_at_main_menu = FALSE;

	return;
}

static void screenshot_record(
	struct bitmap_data *screen,
	struct file_reference *file)
{
	char const *error_message = tiff_export(file, screen);

	if (error_message)
		error(_error_silent, error_message);
	return;
}

#ifdef HALO_LINUX
/* port/linux/game/field_of_view.c */
real field_of_view_world_scale(short local_player_index, real observer_field_of_view);
real field_of_view_level_aspect_scale(short screen_width, short screen_height);
void field_of_view_h3_reticle_apply(short local_player_index, real vertical_field_of_view, real_vector3d *forward, real_vector3d *up);
#endif

void set_window_camera_values(
	struct render_window *window,
	struct observer_result const *observer)
{
	if (observer)
	{
		real field_of_view_scale = 1.0f;

#ifdef HALO_LINUX
		/* port: the player's Field of view (display.field_of_view,
		port/linux/game/field_of_view.c): the view's tangent widened, 1 at
		the stock 70, zoomed or not a player's view */
		field_of_view_scale = field_of_view_world_scale(
			window->local_player_index,
			observer->field_of_view);
		/* port: a Halo 2 level's cinematic spans its field of view across
		the whole screen's width, as the Xbox's (field_of_view.c
		field_of_view_level_aspect_scale) */
		{
			rectangle2d screen_viewport, screen_window;

			compute_window_bounds(0, 1, &screen_viewport, &screen_window);
			field_of_view_scale *= field_of_view_level_aspect_scale(
				screen_viewport.x1 - screen_viewport.x0,
				screen_viewport.y1 - screen_viewport.y0);
		}
#endif
		window->rasterizer_camera.position = observer->position;
		window->rasterizer_camera.forward = observer->forward;
		window->rasterizer_camera.up = observer->up;
		window->rasterizer_camera.vertical_field_of_view =
			2.0f * arctangent(
				0.75f * render_camera_get_adjusted_field_of_view_tangent(
					observer->field_of_view) * field_of_view_scale,
				1.0f);

		if (window->local_player_index != NONE &&
			!console_is_active() &&
			!game_time_get_paused() &&
			director_get_perspective(window->local_player_index) !=
				_director_perspective_neutral)
		{
			real_matrix4x3 effect_matrix;
			real_matrix4x3 view_matrix;

			player_effect_get_camera_effect_matrix(
				window->local_player_index,
				&effect_matrix);
			matrix4x3_from_point_and_vectors(
				&view_matrix,
				&observer->position,
				&observer->forward,
				&observer->up);
			matrix4x3_multiply(&view_matrix, &effect_matrix, &view_matrix);
			matrix4x3_to_point_and_vectors(
				&view_matrix,
				&window->rasterizer_camera.position,
				&window->rasterizer_camera.forward,
				&window->rasterizer_camera.up);
		}
#ifdef HALO_LINUX
		/* port: Halo 3's lowered reticle - a Halo 3 level's first-person view
		looks above the aim (field_of_view.c) */
		if (window->local_player_index != NONE)
		{
			field_of_view_h3_reticle_apply(
				window->local_player_index,
				window->rasterizer_camera.vertical_field_of_view,
				&window->rasterizer_camera.forward,
				&window->rasterizer_camera.up);
		}
#endif
	}
	else
	{
		window->rasterizer_camera.position = *global_origin3d;
		window->rasterizer_camera.forward = *global_forward3d;
		window->rasterizer_camera.up = *global_up3d;
		window->rasterizer_camera.vertical_field_of_view =
			2.0f * arctangent(
				0.75f * render_camera_get_adjusted_field_of_view_tangent(
					DEGREES_TO_RADIANS(80.0f)),
				1.0f);
	}

	window->rasterizer_camera.mirrored = FALSE;
	window->rasterizer_camera.z_near = rasterizer_globals.near_clip_distance;
	window->rasterizer_camera.z_far = rasterizer_globals.far_clip_distance;
	if (!debug_render_freeze)
		window->render_camera = window->rasterizer_camera;

	return;
}

void main_present_frame(
	void)
{
	struct file_reference reference;
	char path[512];

	render_frame_present(NULL, main_globals.movie);
	if (global_screenshot_count.count <= 0 && main_globals.movie)
	{
		_snprintf(
			path,
			NUMBEROF(path),
			"movie\\frame%06d.tga",
			main_globals.recording_frame_index++);
		file_reference_create_from_path(&reference, path, FALSE);
		screenshot_record(main_globals.movie, &reference);
	}

	return;
}

void main_menu_ensure_player_queues_exist(
	void)
{
	update_server_delete();
	update_server_new();
	update_server_start();
	return;
}

#ifdef HALO_LINUX
/* port: (network_game_globals.c, after main_menu_ensure_player_queues_exist
as the menus let a network client go: the SERVER BROWSER, its network
switched or left) the new queues number their updates from 0, but the main
menu's clock keeps its time there: the local ticks then ran only once the
queues' count had caught up with the clock - tens of seconds to minutes of
a frozen main menu (no ticks: the backdrop's camera, the lobbies' characters
and the ring's script stood still, a30's campaign spot not shown). The
queues start from the clock's time, as a game's start does. Not where the
clock itself starts again from 0 after the queues are made (a screen that
paused the game time closing at the main menu, ui_widget.c): queues filled
to the old time there left the next tick's update missing, and the host's
lobby halted in players_update_before_game */
void main_menu_player_queues_from_clock(
	void)
{
	if (game_in_progress() && game_time_get() > 0)
		update_queues_reset_and_fill_with_lies();
}
#endif

boolean main_menu_fade_active(
	void)
{
	return main_globals.map_change_load_timer != 0;
}

void main_menu_switch_to_single_player(
	void)
{
	main_globals.defer_map_change = TRUE;
	return;
}

void main_set_game_connection_to_film_playback(
	void)
{
	main_globals.playback_last_recording = TRUE;
	return;
}

short main_get_solo_level_from_name(
	char const *name)
{
	char lower_name[128] = { 0 };
	short level;

#ifdef HALO_LINUX
	/* port: a Custom Edition campaign map (custom_maps\firefight-airlock)
	is never one of the campaign's levels, whatever its name holds: not its
	saved game, its progress or its next level (custom_edition_cache.h);
	nor is a mod's map (mods\ruby_a10, custom_edition_mods.h) */
	if (custom_edition_level_name(name) || custom_edition_mods_level_name(name))
		return NONE;
#endif
	csstrncpy(lower_name, name, NUMBEROF(lower_name) - 1);
	lower_name[NUMBEROF(lower_name) - 1] = 0;
	strlwr(lower_name);

	if (strstr(lower_name, "a10"))
		level = 0;
	else if (strstr(lower_name, "a30"))
		level = 1;
	else if (strstr(lower_name, "a50"))
		level = 2;
	else if (strstr(lower_name, "b30"))
		level = 3;
	else if (strstr(lower_name, "b40"))
		level = 4;
	else if (strstr(lower_name, "c10"))
		level = 5;
	else if (strstr(lower_name, "c20"))
		level = 6;
	else if (strstr(lower_name, "c40"))
		level = 7;
	else if (strstr(lower_name, "d20"))
		level = 8;
	else
		level = strstr(lower_name, "d40") ? 9 : NONE;

	return level;
}

short main_get_current_solo_level(
	void)
{
	return main_get_solo_level_from_name(main_globals.soloplayer_map_name);
}

#ifdef HALO_LINUX
/* (port) whether the level being played alone is a Custom Edition campaign
map (custom_maps\...) or an MCC mod's (mods\...): its Save and Quit writes
the custom campaign maps' save (game_state_save_to_persistent_storage) */
boolean main_current_level_is_custom_campaign(
	void)
{
	char const *name = main_globals.soloplayer_map_name;

	return main_globals.connection == _game_connection_local && !game_engine_running() &&
		(custom_edition_level_name(name) || custom_edition_mods_level_name(name) || main_current_level_is_h2_campaign());
}

/* (port) whether the level being played alone is a Halo 2 campaign level
(h2_level.c makes it from the player's own map): it saves and resumes as
a custom campaign map does, in a save of its own (savegame_h2.bin) */
boolean main_current_level_is_h2_campaign(
	void)
{
	boolean h2_rules_level(void);

	return main_globals.connection == _game_connection_local && !game_engine_running() && h2_rules_level();
}
#endif

#ifdef HALO_LINUX
/* (port, game_state.c) whether the checkpoint being taken is also the
profile's save: a Halo 2 campaign level played alone (Halo 2 saves every
checkpoint, Resume loads the latest), not inside a cinematic (its skip save
is the cinematic's own) */
boolean main_port_h2_checkpoints_are_saves(
	void)
{
	boolean cinematic_in_progress(void);
	long h2_campaign_level_index(char const *map_name);

	/* (a campaign level's, not the main menu's or a multiplayer map's) */
	return main_globals.allow_persistent_storage && main_current_level_is_h2_campaign() && player_spawn_count == 1 &&
		global_scenario_index != NONE && h2_campaign_level_index(tag_get_name(global_scenario_index)) != NONE &&
		!cinematic_in_progress();
}
#endif

char const *main_get_solo_level_name(
	short level)
{
	char const *result = NULL;

	if (level >= 0 && level < NUMBEROF(scenario_paths))
		result = scenario_paths[level];

	return result;
}

void main_run_demos(
	void)
{
	main_globals.run_xdemos = TRUE;
	return;
}

static void compute_subframe_counts(
	long num_players,
	long *horizontal_count,
	long *vertical_count)
{
	long horizontal = 1;
	long vertical = 1;
	boolean split_horizontally = TRUE;

	match_assert(
		"c:\\halo\\SOURCE\\main\\main.c",
		1308,
		num_players>0);
	while (horizontal*vertical<num_players)
	{
		boolean add_column = split_horizontally ? horizontal<vertical : horizontal<=vertical;

		if (add_column)
		{
			horizontal++;
		}
		else
		{
			horizontal = 1;
			vertical++;
		}
	}

	*horizontal_count = horizontal;
	*vertical_count = vertical;
	return;
}

void compute_window_bounds(
	long player_index,
	long num_players,
	rectangle2d *pixel_bounds,
	rectangle2d *safe_frame_bounds)
{
	long vertical_count;
	long horizontal_count;
	long horizontal_index;
	long vertical_index;
	long subframe_width;
	long subframe_height;
	short safe_frame_inset;
	boolean first_player_spans_two_columns;

	match_assert(
		"c:\\halo\\SOURCE\\main\\main.c",
		1359,
		player_index<num_players);
	safe_frame_inset = num_players>1 ? 4 : 0;
	first_player_spans_two_columns = FALSE;
	compute_subframe_counts(
		num_players,
		&horizontal_count,
		&vertical_count);

	if (horizontal_count*vertical_count>num_players)
	{
		if (!player_index)
			first_player_spans_two_columns = TRUE;
		else
			player_index++;
	}

	vertical_index = player_index/horizontal_count;
	horizontal_index = player_index-vertical_index*horizontal_count;
	match_assert(
		"c:\\halo\\SOURCE\\main\\main.c",
		1390,
		vertical_index>=0 && vertical_index<vertical_count);
	match_assert(
		"c:\\halo\\SOURCE\\main\\main.c",
		1391,
		horizontal_index>=0 && horizontal_index<horizontal_count);

	subframe_height =
		(rasterizer_globals.reserved04.frame_bounds.y1-
			rasterizer_globals.reserved04.frame_bounds.y0)/vertical_count;
	subframe_width =
		(rasterizer_globals.reserved04.frame_bounds.x1-
			rasterizer_globals.reserved04.frame_bounds.x0)/horizontal_count;
	subframe_width *= first_player_spans_two_columns ? 2 : 1;

	safe_frame_bounds->x0 =
		subframe_width*horizontal_index+
		rasterizer_globals.reserved04.frame_bounds.x0;
	safe_frame_bounds->x1 =
		subframe_width*(horizontal_index+1)+
		rasterizer_globals.reserved04.frame_bounds.x0;
	safe_frame_bounds->y0 =
		subframe_height*vertical_index+
		rasterizer_globals.reserved04.frame_bounds.y0;
	safe_frame_bounds->y1 =
		subframe_height*(vertical_index+1)+
		rasterizer_globals.reserved04.frame_bounds.y0;
	*pixel_bounds = *safe_frame_bounds;

	safe_frame_bounds->x0 += horizontal_index*safe_frame_inset;
	safe_frame_bounds->x1 -= (horizontal_index==0)*safe_frame_inset;
	safe_frame_bounds->y0 += vertical_index*safe_frame_inset;
	safe_frame_bounds->y1 -= (vertical_index==0)*safe_frame_inset;

	if (!horizontal_index)
		pixel_bounds->x0 = rasterizer_globals.reserved04.screen_bounds.x0;
	if ((first_player_spans_two_columns!=FALSE)+horizontal_index+1==horizontal_count)
		pixel_bounds->x1 = rasterizer_globals.reserved04.screen_bounds.x1;
	if (!vertical_index)
		pixel_bounds->y0 = rasterizer_globals.reserved04.screen_bounds.y0;
	if (vertical_index+1==vertical_count)
		pixel_bounds->y1 = rasterizer_globals.reserved04.screen_bounds.y1;

	return;
}

short main_get_window_count(
	void)
{
	boolean single_window = game_engine_force_single_screen() || cinematic_in_progress();

	return single_window ? 1 : PIN(local_player_count(), 1, MAXIMUM_WINDOWS);
}

#ifdef HALO_LINUX
static void main_checkpoint_log_new_map(void);
/* (port/vita/platform/d3d8_gxm.c; absent from the OpenGL build) */
void d3d8_gxm_level_shaders(char const *map_name, int loading) __attribute__((weak));
/* (main_new_map) the last map's load failed */
static boolean main_new_map_failed;
/* (HALO_TEST_COMMANDS' "M" commands) the maps loaded */
static unsigned long main_test_maps_loaded;
#endif

static void main_new_map(
	struct game_options *options)
{
#ifdef HALO_LINUX
	unsigned long long new_map_started = halo_load_profile_now();
	unsigned long long game_load_started;
	boolean loaded;

#endif
	input_flush();
#ifdef HALO_LINUX
	platform_log("new map: loading");
	/* port: (the Vita's Direct3D device, d3d8_gxm.c) the programs this
	level drew before that the VPK lacks, compiled while it loads rather
	than at their first draw in play */
	if (d3d8_gxm_level_shaders)
		d3d8_gxm_level_shaders(options->map_name, 1);
	main_checkpoint_log_new_map();
	game_load_started = halo_load_profile_now();
#ifndef HALO_RELEASE
	/* (debug, the tests) HALO_TEST_UI_LOAD_FAILS=1: the main menu's map's
	first load after another map failed to load is taken as failed, as
	Ben's was */
	{
		static int fail_ui_once = -1;

		if (fail_ui_once < 0)
			fail_ui_once = getenv("HALO_TEST_UI_LOAD_FAILS") && atoi(getenv("HALO_TEST_UI_LOAD_FAILS")) > 0;
		if (fail_ui_once && main_new_map_failed && !csstrcasecmp(tag_name_strip_path(options->map_name), "ui"))
		{
			fail_ui_once = 0;
			platform_log("new map: (test) the main menu's map's load taken as failed");
			loaded = FALSE;
		}
		else
			loaded = game_load(options);
	}
#else
	loaded = game_load(options);
#endif
	/* port: the main menu's own map that did not load - after another map
	failed (Ben's insider.17 Vita, Oct 20 2026: Battle Creek, then Blood
	Gulch, then ui.map "damaged", every read ended by a stopped map copy's
	state, xbox_files.c) - is tried once more with no map copy under way: a
	main menu that cannot load has no menu to go back to (main_menu_load
	then found it "loaded" and the game stood on no map for ever) */
	if (!loaded && !csstrcasecmp(tag_name_strip_path(options->map_name), "ui"))
	{
		platform_log("new map: the main menu's map did not load: the map copy stopped, tried again");
		errors_clear();
		if (cache_files_precache_in_progress())
			cache_files_precache_map_end();
		loaded = game_load(options);
		if (!loaded)
		{
			extern void display_error_damaged_media_reason(char const *format, ...);
			extern void display_error_damaged_media(void);

			platform_log("new map: the main menu's map could not be loaded again: the damaged disc's error");
			display_error_damaged_media_reason("the menus' map ui.map could not be loaded");
			display_error_damaged_media();
		}
	}
	main_new_map_failed = !loaded;
	halo_load_profile_add(_halo_load_game_load, game_load_started, 0);
	/* port: a custom or downloaded map that failed to load for any reason
	(not only the Custom Edition loader's) goes back to the menu with a
	message rather than halting the game (halt_and_catch_fire would crash on
	a handheld): a crafted or damaged map a host sent a joiner, or one copied
	in by hand, must not be able to stop the game. A working install's stock
	maps do not fail here, and a precise reason the loader recorded is kept
	(custom_edition_cache.c, cache_files.c). */
	{
		extern void halo_map_load_refused(char const *map_name, char const *reason);

		if (!loaded)
			halo_map_load_refused(options->map_name, "this map file is damaged or not supported");
	}
	if (loaded)
#else
	if (game_load(options))
#endif
	{
#ifdef HALO_LINUX
		platform_log("new map: loaded, initializing");
#endif
		game_initialize_for_new_map();
	}
#ifdef HALO_LINUX
	/* port: a custom map that cannot be loaded (memory, a protected map, a
	missing resource map): the player is told why, and the menu loaded,
	rather than the game stopped (port/linux/game/custom_edition_cache.c) */
	else if (custom_edition_cache_load_failure_show(options->map_name))
	{
		errors_clear();
		error(_error_silent, "game_load() failed.");
		platform_log("new map: %s could not be loaded; back to the main menu", options->map_name);
		main_globals.want_to_be_at_main_menu = TRUE;
		main_menu_load();

		return;
	}
#endif
	else
	{
		error(_error_immediate, "game_load() failed.");
	}

	if (!errors_handle())
	{
#ifdef HALO_LINUX
		platform_log("new map: players");
#endif
		create_local_players();
		game_time_start();
	}
	else
	{
		error(_error_immediate, "main_new_map() failed.");
	}
#ifdef HALO_LINUX
	platform_log("new map: initial pulse");
#endif
	game_initial_pulse();
#ifdef HALO_LINUX
	platform_log("new map: ready");
	if (d3d8_gxm_level_shaders)
		d3d8_gxm_level_shaders(options->map_name, 0);
	platform_memory_log("loaded", options->map_name);
	main_test_maps_loaded++;
#endif

	main_globals.reset_map = FALSE;
	main_globals.defer_map_change = FALSE;
	main_globals.revert_map = FALSE;
	main_globals.skip_cinematic = FALSE;
	main_globals.saving_map = FALSE;
	main_globals.won_map = FALSE;
	main_globals.lost_map = FALSE;
	main_globals.respawn = FALSE;
	main_globals.save_core = FALSE;
	main_globals.switch_to_structure_bsp_index = NONE;
	main_globals.load_core = main_globals.load_core_at_startup;
	main_globals.load_core_at_startup = FALSE;

	/* port: never a network game (co-op on a campaign level): the campaign
	save is single player's, and a network game neither resumes nor writes
	it (pause_game_quit_to_main_menu) */
	if (main_globals.allow_persistent_storage && main_globals.connection == _game_connection_local)
		game_state_try_and_load_from_persistent_storage();
	ui_widgets_disable_pause_game(30);
#ifdef HALO_LINUX
	halo_load_profile_add(_halo_load_new_map, new_map_started, 0);
#endif

	return;
}

static void main_change_map_name(
	void)
{
	if (main_globals.main_menu_scenario_loaded == TRUE)
	{
		if (!main_globals.map_change_load_timer)
		{
			if (ui_main_menu_music_active() == TRUE)
			{
				main_globals.map_change_load_timer =
					main_globals.frame_start_milliseconds + 1000;
				main_screen_shell_begin_fade(1000);
				ui_widgets_inhibit_processing(TRUE);
				ui_widgets_set_fade_value(0.0f);
			}
		}
		else
		{
			unsigned long remaining_milliseconds =
				main_globals.map_change_load_timer - main_globals.frame_start_milliseconds;

			ui_widgets_set_fade_value(
				1.0f - (real)remaining_milliseconds * 0.001f);
		}
	}
	else
	{
		main_globals.map_change_load_timer = 0;
	}

	if (main_globals.frame_start_milliseconds >= main_globals.map_change_load_timer)
	{
		ui_widgets_set_fade_value(-1.0f);
		ui_stop_main_menu_music();
		main_menu_active(FALSE);
		main_globals.main_menu_scenario_loaded = FALSE;
		ui_widgets_inhibit_processing(FALSE);

		if (game_in_progress() && main_globals.connection == _game_connection_local)
		{
			struct game_options options;
			short local_player_index;

			game_options_new(&options);
			csstrncpy(
				options.map_name,
				main_globals.soloplayer_map_name,
				NUMBEROF(options.map_name) - 1);
			options.map_name[NUMBEROF(options.map_name) - 1] = 0;
			options.difficulty = global_difficulty_level;
			game_dispose_from_old_map();
			game_precache_new_map(options.map_name, TRUE);
			game_unload();
			main_new_map(&options);

			for (local_player_index = 0;
				local_player_index < player_spawn_count;
				local_player_index++)
			{
				player_profile_save_last_level_played(local_player_index);
			}
		}

		main_globals.map_change_load_timer = 0;
	}

	return;
}

/* port: declared, not left implicit: an undeclared call reads its result as a whole
int, where these narrower results fill only part of the register (an x86 build with
link-time optimisation read the rest as garbage: every init.txt command was refused as
"playing in another's game"; the Vita's ARM ABI widens them, but see tools/vita_build.py) */
boolean cache_files_give_time_to_precache(char const *map_name);

void main_set_multiplayer_map_name(
	char const *map_name)
{
	csstrncpy(main_globals.multiplayer_map_name, map_name, NUMBEROF(main_globals.multiplayer_map_name) - 1);
	main_globals.multiplayer_map_name[NUMBEROF(main_globals.multiplayer_map_name) - 1] = 0;
#ifdef HALO_LINUX
	/* (port: a map chosen anew is tried again, though it failed before:
	cache_files_precache_failed) */
	cache_files_precache_failure_forget();
#endif
	cache_files_give_time_to_precache(main_globals.multiplayer_map_name);
	return;
}

void main_set_difficulty(
	short difficulty)
{
	if (difficulty >= _game_difficulty_level_easy && difficulty < NUMBER_OF_GAME_DIFFICULTY_LEVELS)
		global_difficulty_level = difficulty;
	return;
}

static long sort_desired_local_player_controllers(
	short const *a,
	short const *b)
{
	short value_a = *a;
	short value_b = *b;
	if (value_a == NONE && value_b != value_a)
		return 1;
	if (value_a != NONE && value_b == NONE)
		return -1;
	if (value_a > value_b)
		return 1;
	return (value_a >= value_b) - 1;
}

#ifdef HALO_LINUX
/* (port) The checkpoints in the log: who asked for one, how long it waited
and what game_safe_to_save refused meanwhile (game.c), and when it gave up.
A level's scripts ask with game_save (gives up after 240 checks, 8 s at
30 frames a second) or game_save_no_timeout (waits as long as it takes,
and keeps a later request waiting with it): without these lines a log
said nothing between "checkpoint taken" lines, whether no checkpoint was
asked for or one waited minutes for a moment safe enough (GitHub #10) */
void platform_log(const char *format, ...);
char const *game_unsafe_to_save_reason(char *buffer, long size);
static unsigned long checkpoint_log_lines;
static long checkpoint_wait_checks;

/* (the most checkpoint lines a map logs: the count was for the session, and
a long session spent it before the level that needed it - BlazeRed17's
d20 and d40 used up all 96 before the Warthog run of d40, GitHub #10) */
#define CHECKPOINT_LOG_LINES 160

static void main_checkpoint_log_new_map(
	void)
{
	checkpoint_log_lines = 0;
}

static void main_checkpoint_asked(
	char const *how)
{
	if (checkpoint_log_lines++ < CHECKPOINT_LOG_LINES)
		platform_log("checkpoint: %s asked for by %s at tick %ld", how, hs_runtime_get_executing_thread_name(),
			game_in_progress() ? (long)game_time_get() : 0L);
	checkpoint_wait_checks = 0;
}

/* a checkpoint asked for and not yet taken, dropped */
static void main_checkpoint_cancelled(
	char const *by)
{
	if (main_globals.saving_map && checkpoint_log_lines++ < CHECKPOINT_LOG_LINES)
		platform_log("checkpoint: the one asked for cancelled by %s after %ld frames", by, checkpoint_wait_checks);
}

/* who sent the level back (GitHub #10: "the timer ran out on the Warthog
run and it sent me to the start of the level"): a script's game_lost (d40's
cutscene_lose when the timer runs out), game_revert or map_reset, every
player dead, or the pause menu (which logs its own line first). The revert
itself logs which checkpoint it loaded, or that there was none (game_state.c) */
static void main_map_request_log(
	char const *what)
{
	static unsigned long lines;
	char const *by = hs_runtime_get_executing_thread_name();

	if (!csstrcmp(by, "[unknown]"))
	{
		/* (not a script: players.c's every-player-dead check, the pause menu
		or the escape key) */
		by = players_globals && players_globals->all_dead ? "every player dead" : "the game";
	}
	if (lines++ < 160)
		platform_log("%s asked for by %s at tick %ld", what, by, game_in_progress() ? (long)game_time_get() : 0L);
}

static void main_checkpoint_waiting(
	char const *what)
{
	char buffer[256];
	char const *reason = game_unsafe_to_save_reason(buffer, sizeof(buffer));

	if (checkpoint_log_lines++ < CHECKPOINT_LOG_LINES)
		platform_log("checkpoint: %s after %ld frames: not safe: %s", what, checkpoint_wait_checks,
			reason ? reason : "(safe now)");
}
#endif

void main_save_map_safe(
	void)
{
#ifdef HALO_LINUX
	if (main_h2_save_dropped_for_revert("game_save"))
		return;
#endif
	if (!main_globals.saving_map || main_globals.save_map_timeout)
	{
#ifdef HALO_LINUX
		main_checkpoint_asked("game_save");
#endif
		main_globals.saving_map = TRUE;
		main_globals.save_map_safely = TRUE;
		main_globals.save_map_timeout = TRUE;
		main_globals.ticks_until_next_save_check = 0;
		main_globals.ticks_unable_to_save = 0;
		main_globals.safe_intervals = 0;
	}
	return;
}

void main_save_map_no_timeout(
	void)
{
#ifdef HALO_LINUX
	if (main_h2_save_dropped_for_revert("game_save_no_timeout"))
		return;
#endif
	if (!main_globals.saving_map || main_globals.save_map_timeout)
	{
#ifdef HALO_LINUX
		main_checkpoint_asked("game_save_no_timeout");
#endif
		main_globals.saving_map = TRUE;
		main_globals.save_map_safely = TRUE;
		main_globals.ticks_until_next_save_check = 0;
		main_globals.ticks_unable_to_save = 0;
		main_globals.safe_intervals = 0;
	}
	main_globals.save_map_timeout = FALSE;
	return;
}

void main_skip(
	short ticks)
{
	if (ticks <= 15)
	{
		main_globals.skip_ticks = ticks;
		main_globals.skip = TRUE;
	}
	else
	{
		error(_error_silent, "cannot skip more than 15 frames (half a second)");
	}
	return;
}

void main_queue_map_name(
	char const *map_name)
{
	if (map_name)
	{
		csstrncpy(main_globals.queued_map_name, map_name, NUMBEROF(main_globals.queued_map_name) - 1);
		main_globals.queue_map = TRUE;
	}
	else
	{
		main_globals.queued_map_name[0] = 0;
		main_globals.queue_map = FALSE;
	}
	return;
}

boolean main_taking_screenshot(
	void)
{
	return global_screenshot_count.count > 0 || main_globals.movie != NULL;
}

void main_movie_start(
	real frames_per_second)
{
	match_assert("c:\\halo\\SOURCE\\main\\main.c", 2715, main_globals.movie==NULL);

	main_globals.movie = bitmap_2d_new(640, 480, 0, 10);
	if (main_globals.movie)
	{
		directory_create_or_delete_contents("movie");
		main_globals.recording_frame_index = 0;
		if (frames_per_second > 0.0001f)
			main_globals.recording_dt = 1.0f / frames_per_second;
		else
			main_globals.recording_dt = 1.0f / 30.0f;
		game_time_set_speed(1.0f);
	}

	return;
}

void main_movie_stop(
	void)
{
	if (main_globals.movie)
	{
		bitmap_delete(main_globals.movie);
		main_globals.movie = NULL;
	}
	return;
}

void main_print_version(
	void)
{
	console_printf(FALSE, "halobeta xbox 01.01.14.2342 Jan 14 2002 12:49:20");
	return;
}

void main_vertical_blank_interrupt_handler(
	unsigned long context)
{
	rasterizer_globals.frame_and_vertical_blank_index++;
	if (!main_globals.d3d_flip_count)
	{
		rasterizer_globals.previous_frame_and_vertical_blank_index =
			rasterizer_globals.frame_and_vertical_blank_index;
	}
	else if (*main_globals.d3d_flip_count != rasterizer_globals.d3d_flip_count)
	{
		main_globals.vblank_flip_deltas[main_globals.vblank_flip_delta_index] =
			(short)((short)rasterizer_globals.frame_and_vertical_blank_index -
				(short)rasterizer_globals.previous_frame_and_vertical_blank_index);
		main_globals.vblank_flip_delta_index =
			(short)((main_globals.vblank_flip_delta_index + 1) % 15);
		rasterizer_globals.previous_frame_and_vertical_blank_index =
			rasterizer_globals.frame_and_vertical_blank_index;
		rasterizer_globals.d3d_flip_count = *main_globals.d3d_flip_count;
	}

	input_vertical_blank_interrupt();
	return;
}

void main_save_current_solo_map(
	char const *map_name)
{
	FILE *file;

	if ((short)main_get_solo_level_from_name(map_name) != NONE)
	{
		file = fopen("z:\\last_solo.txt", "w");
		if (file)
		{
			fwrite(map_name, 1, csstrlen(map_name) + 1, file);
			fclose(file);
		}
		else
		{
			error(_error_silent, "Couldn't create a file to write the current solo map to");
		}
	}

	return;
}

void main_load_last_solo_map(
	void)
{
	char map_name[256];
	boolean valid_map_name = FALSE;

	if (main_globals.load_last_solo_level && !bink_playback_active())
	{
		FILE *file;

		file = fopen("z:\\last_solo.txt", "r");

		if (file)
		{
			long character_count;

			character_count = fread(map_name, 1, 255, file);
			fclose(file);
			map_name[MIN(character_count, 255)] = 0;
			valid_map_name = main_get_solo_level_from_name(map_name) != NONE;
		}

		if (valid_map_name)
			main_set_map_name(map_name);
		else
			main_set_map_name(scenario_paths[0]);
		main_globals.defer_map_change = FALSE;
		main_globals.load_last_solo_level = FALSE;
	}

	return;
}

void main_load_ui_scenario(
	boolean precache_resources)
{
	struct game_options options;

	game_precache_new_map("levels\\ui\\ui", TRUE);
	match_assert("c:\\halo\\SOURCE\\main\\main.c", 1092,
		!main_globals.main_menu_scenario_loaded);
	game_options_new(&options);
	csstrncpy(options.map_name, "levels\\ui\\ui", NUMBEROF(options.map_name) - 1);
	options.map_name[NUMBEROF(options.map_name) - 1] = 0;
	game_precache_new_map(options.map_name, TRUE);
	game_dispose_from_old_map();
	game_unload();
	game_engine_dispose();
	game_set_game_variant(NULL);
	main_globals.main_menu_scenario_loaded = TRUE;
	main_new_map(&options);
	director_script_camera(TRUE);
	scripted_camera_set(0, 0, NONE);
	main_menu_active(TRUE);
	main_globals.load_last_solo_level = TRUE;
	if (precache_resources)
		main_menu_precache_resources();

	return;
}

void main_roll_credits(
	void)
{
	error(_error_silent, "congratulations, you won the game!");
	main_menu_load();
	game_end_credits_start();
	return;
}

void main_pregame_render(
	void)
{
	/* Name, type and function scope from the 2003 PC demo PDB and the HCEX PDB (static local
	   struct render_window window of main_pregame_render). Neither PDB records the block: placing it
	   at the top of the function is unattested. January corroborates: .bss +0, the 0xAC-byte window
	   padded to 0xB0 before main_globals, referenced only by this function. */
	static struct render_window window;

	collision_log_continue_period(TRUE);
	sound_render();
	{
		real_point3d position = { 0.0f, 0.0f, 0.0f };
		real_vector3d forward = { 0.0f, 0.0f, 1.0f };
		real_vector3d up = { 0.0f, 1.0f, 0.0f };

		window.local_player_index = NONE;
		window.console_window = TRUE;
		window.rasterizer_camera.position = position;
		window.rasterizer_camera.forward = forward;
		window.rasterizer_camera.up = up;
		window.rasterizer_camera.mirrored = FALSE;
		window.rasterizer_camera.vertical_field_of_view =
			2.0f * arctangent(
				0.75f * render_camera_get_adjusted_field_of_view_tangent(
					DEGREES_TO_RADIANS(80.0f)),
				1.0f);
		compute_window_bounds(
			0,
			1,
			&window.rasterizer_camera.viewport_bounds,
			&window.rasterizer_camera.window_bounds);
		window.rasterizer_camera.z_near = 0.01f;
		window.rasterizer_camera.z_far = 1.0f;
		window.render_camera = window.rasterizer_camera;
		render_frame_pregame(
			&window,
			main_globals.movie);
	}
	collision_log_end_period();

	return;
}

/* port: a network co-op host reverts to its last saved state with its
clock kept going forward, and the clients follow through the co-op syncs
(network_coop.c). FALSE without a saved state, which would reset the map
on the host alone. */
static boolean main_coop_host_revert(
	void)
{
	long now = game_time_get();

	if (!game_state_port_saved_game_valid())
		return FALSE;
	game_state_revert();
	network_coop_reverted(now);
	ui_widgets_disable_pause_game(30);
	return TRUE;
}

static boolean main_coop_host(
	void)
{
	return game_connection() == _game_connection_network_server && network_coop_active();
}

static void main_revert_map_private(
	void)
{
	/* (a network client never reverts on its own: its game is the host's) */
	if (main_coop_host())
		main_coop_host_revert();
	else if (game_connection() != _game_connection_network_client)
	{
		game_state_revert();
		ui_widgets_disable_pause_game(30);
	}
	main_globals.revert_map = FALSE;
	return;
}

static void main_skip_cinematic_private(
	void)
{
	/* port: only a local game or a network co-op host reverts to skip; a
	network game's other machines would be left out of step */
	boolean skippable = cinematic_can_be_skipped();
	boolean skipped = FALSE;

	if (skippable && main_coop_host())
	{
		skipped = main_coop_host_revert();
		if (skipped)
			network_coop_skip_done();
	}
	else if (skippable && game_connection() == _game_connection_local)
	{
		game_state_revert();
		ui_widgets_disable_pause_game(30);
		skipped = TRUE;
	}
	if (skipped)
		main_globals.revert_map = FALSE;
	else if (main_coop_host())
	{
		error(_error_silent, "co-op: cutscene not skipped (skippable %d, saved state %d)",
			skippable, game_state_port_saved_game_valid());
	}
	main_globals.skip_cinematic = FALSE;
	return;
}

static void main_skip_private(
	void)
{
	if (main_globals.skip_ticks && cinematic_in_progress())
	{
		real saved_speed = game_time_get_speed();

		game_time_set_speed(1.0f);
		while (main_globals.skip_ticks-- > 0)
			game_time_update(1.0f / TICKS_PER_SECOND);
		game_time_set_speed(saved_speed);
	}
	else
	{
		error(
			_error_silent,
			"manual skipping doesn't work outside of cinemtatic start/stop...");
	}

	main_globals.skip_ticks = 0;
	main_globals.skip = FALSE;

	return;
}

static void main_saving_map_private(
	void)
{
	game_state_save();
	hud_autosave(FALSE);
	main_globals.save_map_completed = FALSE;
	return;
}

static void main_save_map_private(
	void)
{
	if (!game_time_get_paused())
	{
		boolean save_map_safely = main_globals.save_map_safely;
		boolean save_map = FALSE;

		if (save_map_safely)
		{
#ifdef HALO_LINUX
			checkpoint_wait_checks++;
#endif
			if (main_globals.ticks_unable_to_save++ >= 240 &&
				main_globals.save_map_timeout)
			{
#ifdef HALO_LINUX
				main_checkpoint_waiting("given up");
#endif
				if (debug_game_save)
					console_printf(FALSE, "gave up trying to save");
				main_globals.saving_map = FALSE;
				return;
			}
			else if (main_globals.ticks_until_next_save_check-- <= 0)
			{
				if (game_safe_to_save())
				{
					if (main_globals.safe_intervals++ >= 3)
						save_map = TRUE;
				}
				else
				{
					main_globals.safe_intervals = 0;
#ifdef HALO_LINUX
					/* (every 30 s of waiting: a checkpoint without a
					timeout can wait for the rest of the level) */
					if (checkpoint_wait_checks >= 900 && checkpoint_wait_checks % 900 < 10)
						main_checkpoint_waiting("waiting");
#endif
				}
				main_globals.ticks_until_next_save_check = 10;
			}
		}
		else
		{
			if (debug_game_save)
				console_printf(FALSE, "unsafe save");
			save_map = TRUE;
#ifdef HALO_LINUX
			/* port: on a Halo 2 level, an unsafe save (a script's
			game_save_immediate, a cinematic's skip save) is not taken while
			the game is lost (every player dead): it would bring the dead back
			after each revert - 04b looped on one checkpoint, dying right
			after each revert */
			{
				boolean h2_scripts_level(void);
				boolean main_port_map_lost(void);

				if (h2_scripts_level_fast() && main_port_map_lost())
				{
					platform_log("checkpoint: an unsafe save not taken: the game is lost");
					save_map = FALSE;
					main_globals.saving_map = FALSE;
				}
			}
#endif
		}

		if (save_map)
		{
#ifdef HALO_LINUX
			if (save_map_safely && checkpoint_wait_checks >= 300 && checkpoint_log_lines++ < CHECKPOINT_LOG_LINES)
				platform_log("checkpoint: safe after %ld frames", checkpoint_wait_checks);
#endif
			/* port: remember where the players are, for network co-op respawns */
			players_note_checkpoint();
			hud_autosave(TRUE);
			main_globals.save_map_completed = TRUE;
			main_globals.saving_map = FALSE;
		}
	}

	return;
}

static void main_switch_to_structure_bsp_private(
	void)
{
	scenario_switch_structure_bsp(main_globals.switch_to_structure_bsp_index);
	main_globals.switch_to_structure_bsp_index = NONE;
	hud_load(0);
	return;
}

/* The original post-increment test expires on its 92nd 30 Hz update.
   Render-only frames must not advance it. Saturate so blocked co-op
   respawns can retry indefinitely without overflowing the short counter. */
static boolean main_death_timer_expired(
	short *timer,
	long *last_tick,
	boolean advance)
{
	long current_tick = game_time_get();
	unsigned long elapsed_ticks = 0;

	if (current_tick < *last_tick)
	{
		/* A checkpoint/core load can move the simulation clock backwards. */
		*timer = 0;
	}
	else
	{
		elapsed_ticks = (unsigned long)current_tick - (unsigned long)*last_tick;
	}
	*last_tick = current_tick;

	if (!advance)
		return FALSE;

	*timer = (short)MIN(92, (unsigned long)*timer + elapsed_ticks);
	return *timer >= 92;
}

static void main_lost_map_private(
	void)
{
#ifdef HALO_LINUX
	/* port: on a Halo 2 campaign level the death camera stays on the body
	about 6 s before the cut back to the checkpoint (the Xbox's footage: ~5 s
	on the body, a straight cut), not 3 s */
	{
		boolean h2_scripts_level(void);

		if (h2_scripts_level_fast() && main_globals.loss_timer < 92)
		{
			long now = game_time_get();

			if (now < main_loss_last_tick)
				main_loss_last_tick = now;
			if (now - main_loss_last_tick < 180)
				return;
		}
	}
#endif
	if (main_death_timer_expired(
		&main_globals.loss_timer, &main_loss_last_tick,
		!game_time_get_paused()))
	{
		main_globals.lost_map = FALSE;
		main_globals.loss_timer = 0;
		/* port: in network co-op, everyone dying respawns the players where
		they were at the last checkpoint, without a revert. A mission the
		scripts failed (game_lost, with players still alive: d40's timer,
		a50's Keyes) does revert, or its failure cutscene would never end. */
		if (game_connection() != _game_connection_network_server)
			game_state_revert();
		else if (players_are_all_dead() || !main_coop_host_revert())
			players_respawn_at_checkpoint();
	}
	return;
}

static void main_respawn_private(
	void)
{
	if (main_death_timer_expired(
		&main_globals.respawn_timer, &main_respawn_last_tick,
		!game_time_get_paused() && !cinematic_in_progress()) &&
		players_respawn_coop())
	{
		main_globals.respawn = FALSE;
		main_globals.respawn_timer = 0;
	}
	return;
}

static void main_load_core_private(
	void)
{
	game_state_load_core(main_globals.core_name);
	main_globals.load_core = FALSE;
	return;
}

static void main_save_core_private(
	void)
{
	game_state_save_core(main_globals.core_name);
	main_globals.save_core = FALSE;
	return;
}

static void main_run_demos_private(
	void)
{
	main_globals.run_xdemos = FALSE;
	xbox_demos_launch();
	return;
}

static void main_frame_rate_debug(
	void)
{
	char sample_index;

	if (global_screenshot_count.framerate_reset)
	{
		if (debug_frame_rate)
		{
			sample_index = global_screenshot_count.framerate_sample_index;
		}
		else
		{
			global_screenshot_count.framerate_reset = FALSE;
			csmemset(
				global_screenshot_count.framerate_samples,
				0,
				sizeof(global_screenshot_count.framerate_samples));
			sample_index = 0;
			global_screenshot_count.framerate_flags = 0;
			global_screenshot_count.framerate_sample_index = sample_index;
			global_screenshot_count.framerate_active = FALSE;
			global_screenshot_count.framerate_counter = 0;
			global_screenshot_count.framerate_reset = FALSE;
		}
	}
	else
	{
		sample_index = global_screenshot_count.framerate_sample_index;
	}

	if (debug_frame_rate)
	{
		global_screenshot_count.framerate_samples[sample_index] =
			main_globals.seconds_elapsed;
		SET_FLAG(
			global_screenshot_count.framerate_flags,
			sample_index,
			main_globals.seconds_elapsed > 1.08/TICKS_PER_SECOND);

		sample_index++;
		sample_index = (char)(sample_index % (long)NUMBEROF(global_screenshot_count.framerate_samples));
		global_screenshot_count.framerate_sample_index = sample_index;
		global_screenshot_count.framerate_reset = TRUE;

		if (global_screenshot_count.framerate_active)
		{
			if (global_screenshot_count.framerate_sample_index == 0)
			{
				if (global_screenshot_count.framerate_flags == 0)
				{
					if (++global_screenshot_count.framerate_counter >= 60)
					{
						global_screenshot_count.framerate_counter = 0;
						global_screenshot_count.framerate_active = FALSE;
						return;
					}
				}
				else
				{
					global_screenshot_count.framerate_counter = 0;
					return;
				}
			}
		}
		else if (global_screenshot_count.framerate_flags == 0xFF)
		{
			SYSTEMTIME system_time;
			char core_name[256];
			char init_file_name[260];
			char const *scenario_name =
				tag_name_strip_path(tag_get_name(global_scenario_index));
			FILE *file;

			GetSystemTime(&system_time);
			sprintf(
				core_name,
				"%s_slow_%d_%d_%d_%d_%d_%d.bin",
				scenario_name,
				system_time.wMonth,
				system_time.wDay,
				system_time.wYear,
				system_time.wHour,
				system_time.wMinute,
				system_time.wSecond);
			game_state_save_core(core_name);
			sprintf(init_file_name, "d:\\%s_init.txt", scenario_name);

			file = fopen(init_file_name, "r");
			if (!file)
			{
				file = fopen(init_file_name, "wt");
				fprintf(file, "map_name %s\n", scenario_name);
			}
			else
			{
				fclose(file);
				file = fopen(init_file_name, "a+t");
			}

			fprintf(file, ";core_load_name_at_startup %s\n", core_name);
			fflush(file);
			fclose(file);
			global_screenshot_count.framerate_active = TRUE;
		}
	}

	return;
}

#if defined(HALO_LINUX) && !defined(HALO_RELEASE)
/* (the campaign auto-run harness's: main_test_h2run_update) */
static int main_h2run_mode;
static int main_h2run_won;
void h2_run_log(char const *kind, char const *format, ...);
#elif defined(HALO_RELEASE)
/* (a release build has no auto-run harness: the autoplay's steps for it -
main_test_autoplay_volume's, which release builds keep - never taken) */
#define main_h2run_mode 0
#endif

static void main_won_map_private(
	void)
{
	short level;
	short local_player_index;

#if defined(HALO_LINUX) && !defined(HALO_RELEASE)
	h2_run_log("won", "level won (%s)", main_globals.soloplayer_map_name);
	if (main_h2run_mode)
		main_h2run_won = 1;
#endif

	/* port: when a network co-op level is won, the round ends for everyone as
	in multiplayer, back to the lobby, and the next round is the campaign's
	next level (The Maw's: The Pillar of Autumn). A level not in the campaign
	repeats. */
	if (game_connection() == _game_connection_network_server && network_coop_active())
	{
		struct network_game *game = network_game_get_game();

		main_globals.won_map = FALSE;
		level = game ? main_get_solo_level_from_name(game->map.name) : NONE;
#ifdef HALO_LINUX
		/* port: the level from the network game's map (the solo map name a
		network game never sets: nothing was recorded), in every local
		player's profile (coop_progress.c) */
		coop_progress_host_won(game ? game->map.name : NULL, game_difficulty_level_get());
#else
		player_profile_save_level_completed(0);
#endif
		network_game_server_port_cooperative_won(level != NONE ?
			main_get_solo_level_name((level + 1) % NUMBER_OF_SINGLE_PLAYER_LEVELS) : NULL);
		return;
	}
#ifdef HALO_LINUX
	/* port: a Halo 2 campaign level won once the main menu is on its way
	(Save and Quit's revert, when it has no checkpoint copy to write from,
	runs the level on from its checkpoint for a tick: 00a's is its
	cinematic's skip save, whose script goes on to game_won) is not won:
	no progress, the main menu kept */
	if (main_globals.want_to_be_at_main_menu && main_current_level_is_h2_campaign())
	{
		main_globals.won_map = FALSE;
		error(_error_silent, "won '%s' on the way to the main menu: not won, the main menu kept", main_globals.soloplayer_map_name);
		return;
	}
#endif
	main_globals.want_to_be_at_main_menu = TRUE;
	main_globals.won_map = FALSE;
	level = main_get_solo_level_from_name(main_globals.soloplayer_map_name);
#ifdef HALO_LINUX
	/* port: a level not in the campaign (a Custom Edition campaign map's)
	is no profile's progress and has no next level: won, it goes back to the
	main menu, where NONE + 1 would have gone on to The Pillar of Autumn
	(OpenCE's main.c, ce41b41d, rolls the credits instead) */
	if (level == NONE)
	{
		/* port: a mod's campaign rebuilt as Custom Edition maps (ruby_a10,
		ruby_a30 ...: custom_edition_maps_campaign_next_level) goes on to
		its next map */
		char const *next_level_name = custom_edition_maps_campaign_next_level(main_globals.soloplayer_map_name);

		/* port: a Halo 2 campaign level won is the profile's progress: the
		next level unlocked, the difficulty kept (h2_progress.c) */
		if (!next_level_name && main_current_level_is_h2_campaign())
		{
			long h2_progress_level_won(char const *map_name);

			h2_progress_level_won(main_globals.soloplayer_map_name);
		}

		/* port: a Halo 2 campaign level goes on to Halo 2's next
		(h2_campaign.c) */
		if (!next_level_name)
		{
			char const *h2_campaign_next_level(char const *map_name);

			next_level_name = h2_campaign_next_level(main_globals.soloplayer_map_name);
		}
		if (next_level_name)
		{
			error(_error_silent, "won '%s': on to '%s'", main_globals.soloplayer_map_name, next_level_name);
			main_set_map_name(next_level_name);
			return;
		}
		error(_error_silent, "won '%s', not a campaign level: back to the main menu", main_globals.soloplayer_map_name);
		return;
	}
#endif
	level = level + 1;
	if (level >= 10)
		level = NONE;
	for (local_player_index = 0; local_player_index < player_spawn_count; local_player_index++)
		player_profile_save_level_completed(local_player_index);
	ui_set_next_level(level);
	return;
}

void main_set_map_name(
	char const *map_name)
{
#ifdef HALO_LINUX
	/* port: a campaign level of the Xbox's the machine has no map for, in the
	Halo content folder (MCC's), as the classic menus' level lists and the
	new campaign name them (custom_edition_cache.c) */
	{
		extern boolean custom_edition_cache_campaign_level_translate(char const *level_name, char *out, long out_size);
		char translated[64];

		if (map_name && custom_edition_cache_campaign_level_translate(map_name, translated, sizeof(translated)))
		{
			map_name = translated;
		}
	}
#endif
	main_globals.want_to_be_at_main_menu = FALSE;
	csstrncpy(main_globals.soloplayer_map_name, map_name, NUMBEROF(main_globals.soloplayer_map_name) - 1);
	main_globals.soloplayer_map_name[NUMBEROF(main_globals.soloplayer_map_name) - 1] = 0;
	main_globals.allow_persistent_storage = TRUE;
	if ((game_in_editor() || game_in_progress()) && main_globals.connection == _game_connection_local)
		main_globals.defer_map_change = TRUE;
	return;
}

static void main_exit(
	void)
{
	switch (main_globals.connection)
	{
	case _game_connection_network_server:
		dispose_global_network_game_client();
		dispose_global_network_game_server();
		break;
	case _game_connection_network_client:
		dispose_global_network_game_client();
		break;
	}

	game_dispose_from_old_map();
	game_dispose();
	debug_keys_dispose();
	console_dispose();

	return;
}

static void main_reset_time(
	void)
{
	main_globals.frame_start_milliseconds = system_milliseconds();
	main_globals.rasterizer_target_index = rasterizer_globals.vertical_blank_index;
	return;
}

static boolean main_framerate_throttle_enabled(
	void)
{
	return rasterizer_globals.framerate_throttle;
}

#ifdef HALO_LINUX
/* The native ports draw a frame whenever the display can show one, paced
by vsync, and frames fall between the 30 Hz ticks
(port/linux/game/render_interpolation.c): no vertical blank throttle, and
the frame is timed with the performance counter. The same without
interpolation when display.vsync is off (HALO_NO_VSYNC=1): on the Vita the
Xbox throttle busy-waited 10-20 ms a frame on an emulated vertical blank
whose thread the busy cores starved. */
int config_boolean(const char *name);
static boolean halo_frame_unthrottled(
	void)
{
	static int unthrottled = -1;

	if (unthrottled < 0)
		unthrottled = !config_boolean("display.vsync");
	return halo_interpolation_enabled() || unthrottled;
}

/* (harness) HALO_FIXED_DT=1: a repeatable run - every frame is a
thirtieth of a second of game time whatever the clock says, the texture
cache waits for every texture it starts loading and the local random seed
is fixed. With HALO_TICK_THREAD=0 a run then repeats frame for frame, so
two builds' draw hashes (HALO_DRAW_HASH, the null renderer) compare. */
int halo_repeatable_run(void)
{
	extern char *getenv(const char *name);
	extern int atoi(const char *text);
	static int repeatable = -1;

	if (repeatable < 0)
	{
		const char *setting = getenv("HALO_FIXED_DT");

		repeatable = setting && atoi(setting) != 0;
	}
	return repeatable;
}

/* HALO_TICK_CATCH_UP: 1 (the default) runs as many ticks a frame as the
time elapsed asks for (up to two), 0 at most one (main_update_time_unthrottled);
read again when the settings panel changes it */
static boolean main_tick_catch_up(
	void)
{
	extern volatile unsigned long halo_settings_generation;
	extern char *getenv(const char *name);
	extern int atoi(const char *text);
	static unsigned long settings_seen;
	static int catch_up = -1;

	if (catch_up < 0 || settings_seen != halo_settings_generation)
	{
		const char *setting = getenv("HALO_TICK_CATCH_UP");

		settings_seen = halo_settings_generation;
		catch_up = !setting || atoi(setting) != 0;
	}
	return catch_up != 0;
}

/* (port) HALO_NET_CATCH_UP_TICKS: the most ticks a frame of a distributed
network game runs to catch up with real time (main_update_time_unthrottled);
2 by default, as a local game; 30 the Xbox's network game */
static long main_network_catch_up_ticks(
	void)
{
	extern char *getenv(const char *name);
	extern int atoi(const char *text);
	static long ticks = -1;

	if (ticks < 0)
	{
		const char *setting = getenv("HALO_NET_CATCH_UP_TICKS");

		ticks = setting && atoi(setting) > 0 ? atoi(setting) : 2;
		if (ticks > TICKS_PER_SECOND)
			ticks = TICKS_PER_SECOND;
	}
	return ticks;
}

/* (port) HALO_TICK_OVERLAP: tick pacing for a game that cannot keep up.
With the tick on its own thread (tick_thread.c) a frame takes the longer of
its render and its update, the update's ticks one after another while the
render draws. A frame that runs two ticks to catch up with real time gains
game time only while the render covers them: once a tick takes longer than
its 33 ms share of real time and the update is longer than the render, a
second tick makes the frame nearly twice as long for little more game time
- only the update's per-frame work (particles, sounds, the netcode's: ~7 ms
on the Vita) is shared by its ticks (the Vita in a Custom Edition AI war:
50 ms ticks, a 30 ms render, two ticks a frame: 9 fps at 18.6 ticks a
second; one tick a frame: 17.5 fps at 17.5 ticks a second). So, from the
ticks', the per-frame work's and the render's times averaged over the last
frames, a frame runs one tick while that plays at most a fifth slower than
two would (a game already slower than real time, which then plays at up to
twice the frame rate) and while it is quicker.

1 (on everywhere) or 0 (off everywhere); unset, on for a multiplayer game
this machine plays alone (a local game, or a host no other machine has
joined: the Vita's way to play a Custom Edition map), where only the frame
rate is at stake, and off for the campaign and for network games with
other machines, whose pace stays real time as long as two ticks a frame
can keep it. Each tick's simulation is the same either way. */
static struct
{
	unsigned long long started_us;
	unsigned long long render_us;
	unsigned long long ticks_us_at_start;
	real tick_ms;
	real frame_work_ms;
	real render_ms;
	long frames;
	boolean one_tick;
	long changes_logged;
} main_tick_pacing;

/* network_distributed.c */
boolean network_distributed_host_alone(void);
/* game_time.c */
extern volatile unsigned long long halo_game_ticks_us;

static void main_tick_pacing_tick_started(
	void)
{
	extern unsigned long long vita_host_time_us(void) __attribute__((weak));

	main_tick_pacing.started_us = vita_host_time_us ? vita_host_time_us() : 0;
	main_tick_pacing.render_us = 0;
	main_tick_pacing.ticks_us_at_start = halo_game_ticks_us;
}

/* the frame is presented: its render's time, from the tick's start */
static void main_tick_pacing_presented(
	void)
{
	extern unsigned long long vita_host_time_us(void) __attribute__((weak));

	if (main_tick_pacing.started_us && vita_host_time_us)
		main_tick_pacing.render_us = vita_host_time_us() - main_tick_pacing.started_us;
}

/* the update is joined: its ticks' time each and its per-frame work's */
static void main_tick_pacing_joined(
	void)
{
	extern volatile short halo_render_elapsed_ticks;
	short ticks = halo_render_elapsed_ticks;

	if (ticks > 0 && main_tick_pacing.render_us)
	{
		real update_ms = (real)halo_tick_thread_last_us() / 1000.0f;
		real ticks_ms = (real)(halo_game_ticks_us - main_tick_pacing.ticks_us_at_start) / 1000.0f;
		real tick_ms = ticks_ms / (real)ticks;
		real frame_work_ms = update_ms > ticks_ms ? update_ms - ticks_ms : 0.0f;
		real render_ms = (real)main_tick_pacing.render_us / 1000.0f;

		if (main_tick_pacing.frames++ == 0)
		{
			main_tick_pacing.tick_ms = tick_ms;
			main_tick_pacing.frame_work_ms = frame_work_ms;
			main_tick_pacing.render_ms = render_ms;
		}
		else
		{
			main_tick_pacing.tick_ms += (tick_ms - main_tick_pacing.tick_ms) * 0.125f;
			main_tick_pacing.frame_work_ms += (frame_work_ms - main_tick_pacing.frame_work_ms) * 0.125f;
			main_tick_pacing.render_ms += (render_ms - main_tick_pacing.render_ms) * 0.125f;
		}
	}
	main_tick_pacing.started_us = 0;
}

static boolean main_tick_pacing_one_tick(
	void)
{
	extern char *getenv(const char *name);
	extern int atoi(const char *text);
	static int overlap = -2;
	boolean one_tick = FALSE;

	if (overlap == -2)
	{
		const char *setting = getenv("HALO_TICK_OVERLAP");

		overlap = setting ? atoi(setting) != 0 : -1;
	}
	/* (with some hysteresis, so a frame rate near the boundary does not
	switch back and forth) */
	if (overlap != 0 && halo_tick_thread_enabled() && main_tick_pacing.frames >= 8 &&
		main_tick_pacing.tick_ms > (main_tick_pacing.one_tick ? 0.95f : 1.0f) * 1000.0f / TICKS_PER_SECOND)
	{
		boolean wanted = overlap > 0;

		/* (unset: a multiplayer game nobody else plays in) */
		if (overlap < 0)
		{
			wanted = game_engine_running() &&
				(main_globals.connection == _game_connection_local ||
					(main_globals.connection == _game_connection_network_server &&
						(network_game_is_splitscreen_local() || network_distributed_host_alone())));
		}
		if (wanted)
		{
			/* (ticks a second either way: a frame lasts the longer of the
			render and the update) */
			real one = main_tick_pacing.frame_work_ms + main_tick_pacing.tick_ms;
			real two = main_tick_pacing.frame_work_ms + 2.0f * main_tick_pacing.tick_ms;

			if (one < main_tick_pacing.render_ms)
				one = main_tick_pacing.render_ms;
			if (two < main_tick_pacing.render_ms)
				two = main_tick_pacing.render_ms;
			one_tick = 1.0f / one >= (main_tick_pacing.one_tick ? 0.75f : 0.8f) * 2.0f / two;
		}
	}
	if (one_tick != main_tick_pacing.one_tick)
	{
		main_tick_pacing.one_tick = one_tick;
		if (main_tick_pacing.changes_logged < 40)
		{
			main_tick_pacing.changes_logged++;
			platform_log("tick pacing: %s a frame (tick %.1f ms, the update's other work %.1f ms, render %.1f ms)",
				one_tick ? "one tick" : "up to two ticks", main_tick_pacing.tick_ms,
				main_tick_pacing.frame_work_ms, main_tick_pacing.render_ms);
		}
	}
	return one_tick;
}

/* (port) frame interpolation's pacing: the settings panel's Frame
interpolation (HALO_INTERPOLATION, port/linux/game/render_interpolation.c).
The game still ticks 30 times a second; a frame draws the world between the
last two ticks, and up to two frames are drawn a tick, one as the tick
starts and one half a tick on. A frame drawn between ticks costs a render of
its own (and its update's per-frame work: game_frame, the sounds), so two
frames a tick only while both fit in half a tick each: from the frames'
busy times (less the pacing's sleep) averaged, those whose update ran a
tick and those that ran none, and the game thread's own part of a frame
(less its wait for the tick: what a frame between ticks would take). Else
one frame a tick, still blended, phase-locked half a tick past each tick as
the 30 FPS cap is: the game's rate is never lowered for the frames between,
and the dynamic resolution's budget stays the tick's (d3d8_gxm.c). Back to
two a tick only after a wait that doubles each time the two did not fit
(2 s, up to 32 s), so a scene at the edge does not switch back and forth.

HALO_INTERPOLATION_RATE (debug): 2 always two frames a tick, 1 always one.
With the performance logging the frame-timing line counts the frames
presented, those that drew a new tick and those drawn between ticks
(frame_timing.c), and each switch is logged. */
#define INTERPOLATION_HALF_TICK_MS (500.0f / TICKS_PER_SECOND)

static struct
{
	boolean two_a_tick;
	/* busy times averaged: frames whose update ran ticks, those that ran
	none, and the game thread's own part of any */
	real tick_frame_ms, between_frame_ms, own_ms;
	long measured, frames_in_mode, overruns;
	/* this frame: its start, its sleep, its wait for the tick, its update's
	clock sample and ticks */
	unsigned long long frame_started_us, slept_us, joined_us, update_us;
	short update_ticks;
	/* the game clock: the fraction of a tick an update left over, and when
	that update's time was taken (main_update_time_unthrottled) */
	real reference_fraction;
	unsigned long long reference_us;
	boolean reference_valid;
	/* the end of the last paced frame */
	unsigned long long paced_us;
	/* two a tick again not before retry_us; the wait after the next miss;
	when the mode last changed */
	unsigned long long retry_us, retry_wait_us, changed_us;
	long changes_logged;
} main_interpolation_pacing;

int halo_fixed_tick(void);
int halo_fixed_tick_frames(void);
int halo_repeatable_run(void);

/* HALO_INTERPOLATION_RATE: 0 adaptive (unset), 1 or 2 frames a tick */
static int main_interpolation_rate(
	void)
{
	extern char *getenv(const char *name);
	extern int atoi(const char *text);
	static int rate = -1;

	if (rate < 0)
	{
		const char *setting = getenv("HALO_INTERPOLATION_RATE");

		rate = setting && (atoi(setting) == 1 || atoi(setting) == 2) ? atoi(setting) : 0;
	}
	return rate;
}

static boolean main_interpolation_two_a_tick(
	void)
{
	if (main_interpolation_rate())
		return main_interpolation_rate() == 2;
	return main_interpolation_pacing.two_a_tick;
}

/* the clock as an update left it (its leftover; 1 when paused or no game) */
static void main_interpolation_reference(
	real fraction)
{
	main_interpolation_pacing.reference_fraction = fraction;
	main_interpolation_pacing.reference_us = main_interpolation_pacing.update_us;
	main_interpolation_pacing.reference_valid = fraction >= 0.0f && fraction < 1.0f && game_in_progress();
}

/* (main_rasterizer_throttle) the frame ends at the next slot: half a slot
past a tick (one a tick) or past a tick and past its half (two) */
static void main_interpolation_sleep(
	void)
{
	extern unsigned long long vita_host_time_us(void) __attribute__((weak));
	extern void vita_host_sleep_us(unsigned long microseconds) __attribute__((weak));
	real slot = main_interpolation_two_a_tick() ? 0.5f : 1.0f;
	unsigned long long period = (unsigned long long)(slot * 1000000.0f / TICKS_PER_SECOND);
	unsigned long long now, target;

	if (!vita_host_time_us || !vita_host_sleep_us || halo_fixed_tick() || halo_repeatable_run())
		return;
	now = vita_host_time_us();
	/* (only for a frame that fit in its slot, as the 30 FPS cap's phase
	lock: a longer one is shown at once) */
	if (main_interpolation_pacing.paced_us && now - main_interpolation_pacing.paced_us < period)
	{
		target = main_interpolation_pacing.paced_us + period;
		if (main_interpolation_pacing.reference_valid)
		{
			/* (the clock at the last frame's end, from the last update's) */
			real fraction = main_interpolation_pacing.reference_fraction +
				(real)((double)(long long)(main_interpolation_pacing.paced_us - main_interpolation_pacing.reference_us) *
					(TICKS_PER_SECOND / 1000000.0));
			real phase = fraction - slot * (real)floor(fraction / slot);

			if (phase >= 0.0f && phase < slot)
			{
				target = main_interpolation_pacing.paced_us +
					(unsigned long long)((1.5f * slot - phase) * (1000000.0f / TICKS_PER_SECOND));
			}
		}
		if (target > now)
		{
			vita_host_sleep_us((unsigned long)(target - now));
			main_interpolation_pacing.slept_us += vita_host_time_us() - now;
			now = vita_host_time_us();
		}
	}
	main_interpolation_pacing.paced_us = now;
}

static void main_interpolation_switch(
	boolean two_a_tick,
	unsigned long long now)
{
	if (two_a_tick == main_interpolation_pacing.two_a_tick)
		return;
	if (!two_a_tick)
	{
		/* (the two did not fit: the next try waits longer) */
		main_interpolation_pacing.retry_wait_us = main_interpolation_pacing.retry_wait_us ?
			main_interpolation_pacing.retry_wait_us * 2 : 2000000ull;
		if (main_interpolation_pacing.retry_wait_us > 32000000ull)
			main_interpolation_pacing.retry_wait_us = 32000000ull;
		main_interpolation_pacing.retry_us = now + main_interpolation_pacing.retry_wait_us;
	}
	if (main_interpolation_pacing.changes_logged < 60)
	{
		main_interpolation_pacing.changes_logged++;
		platform_log("frame interpolation: %s a tick (frames that ran a tick %.1f ms, between ticks %.1f ms, "
			"the game thread's own %.1f ms)",
			two_a_tick ? "two frames" : "one frame", main_interpolation_pacing.tick_frame_ms,
			main_interpolation_pacing.between_frame_ms, main_interpolation_pacing.own_ms);
	}
	main_interpolation_pacing.two_a_tick = two_a_tick;
	main_interpolation_pacing.frames_in_mode = 0;
	main_interpolation_pacing.overruns = 0;
	main_interpolation_pacing.changed_us = now;
}

/* the frame is over: its times measured, the number of frames a tick
decided for the next */
static void main_interpolation_frame_end(
	boolean rendered)
{
	extern unsigned long long vita_host_time_us(void) __attribute__((weak));
	unsigned long long now, busy_us;
	real busy_ms, own_ms;

	if (!vita_host_time_us || !main_interpolation_pacing.frame_started_us)
		return;
	now = vita_host_time_us();
	busy_us = now - main_interpolation_pacing.frame_started_us;
	busy_us = busy_us > main_interpolation_pacing.slept_us ? busy_us - main_interpolation_pacing.slept_us : 0;
	busy_ms = (real)busy_us / 1000.0f;
	own_ms = busy_us > main_interpolation_pacing.joined_us ?
		(real)(busy_us - main_interpolation_pacing.joined_us) / 1000.0f : 0.0f;
	main_interpolation_pacing.frame_started_us = 0;
	/* (frames of a running game only: a paused one's frames are light) */
	if (!halo_interpolation_enabled() || !rendered || !game_in_progress() || game_time_get_paused())
		return;
	if (main_interpolation_pacing.update_ticks > 0)
	{
		main_interpolation_pacing.tick_frame_ms += main_interpolation_pacing.tick_frame_ms > 0.0f ?
			(busy_ms - main_interpolation_pacing.tick_frame_ms) * 0.125f : busy_ms;
	}
	else
	{
		main_interpolation_pacing.between_frame_ms += main_interpolation_pacing.between_frame_ms > 0.0f ?
			(busy_ms - main_interpolation_pacing.between_frame_ms) * 0.125f : busy_ms;
	}
	main_interpolation_pacing.own_ms += main_interpolation_pacing.measured ?
		(own_ms - main_interpolation_pacing.own_ms) * 0.125f : own_ms;
	main_interpolation_pacing.measured++;
	main_interpolation_pacing.frames_in_mode++;
	if (main_interpolation_rate())
		return;
	if (main_interpolation_pacing.two_a_tick)
	{
		main_interpolation_pacing.overruns = busy_ms > 1.3f * INTERPOLATION_HALF_TICK_MS ?
			main_interpolation_pacing.overruns + 1 : 0;
		if (main_interpolation_pacing.overruns >= 3 ||
			(main_interpolation_pacing.frames_in_mode >= 8 &&
				(main_interpolation_pacing.tick_frame_ms > 1.05f * INTERPOLATION_HALF_TICK_MS ||
					main_interpolation_pacing.between_frame_ms > 1.05f * INTERPOLATION_HALF_TICK_MS)))
		{
			main_interpolation_switch(FALSE, now);
		}
		else if (now - main_interpolation_pacing.changed_us > 10000000ull)
		{
			/* (ten seconds of two a tick: the next miss waits 2 s again) */
			main_interpolation_pacing.retry_wait_us = 0;
		}
	}
	else if (main_interpolation_pacing.frames_in_mode >= 30 && now >= main_interpolation_pacing.retry_us &&
		main_interpolation_pacing.tick_frame_ms <= 0.85f * INTERPOLATION_HALF_TICK_MS &&
		main_interpolation_pacing.own_ms <= 0.85f * INTERPOLATION_HALF_TICK_MS)
	{
		main_interpolation_switch(TRUE, now);
	}
}

/* (port) frame interpolation keeps real time through a hitch. A local
game's frame elapses at most two ticks (main_update_time_unthrottled: the
heavy frames' spiral), so the time of a frame longer than that - a settings
change remaking the screen's targets, a burst of texture decodes, 150-300
ms on the Vita - was dropped, and the game fell behind real time by it each
time (the harness, a 250 ms hitch a second: 23.6 ticks a second, on or off).
With frame interpolation on, that time is kept and the frames after it each
run up to two ticks until it is caught up (no more than a second of it; a
frame of over half a second - a load, a checkpoint written - is a stall,
dropped as before), so the
game keeps its 30 ticks a second through hitches and the frames between
ticks hide the extra tick. Not in a network game (its own pacing), with one
tick a frame asked for (HALO_TICK_CATCH_UP=0, HALO_TICK_OVERLAP), paused,
or in a film. */
#define INTERPOLATION_CATCH_UP_MAXIMUM 1.0f
#define INTERPOLATION_STALL 0.5f

static real main_interpolation_catch_up(
	real wanted,
	real allowed)
{
	static real owed;
	static long dropped_logged;
	const real most = 0.06666667014360428f;

	if (!halo_interpolation_enabled() || !main_tick_catch_up() || main_tick_pacing.one_tick ||
		!game_in_progress() || game_time_get_paused() ||
		!(main_globals.connection == _game_connection_local ||
			(main_globals.connection == _game_connection_network_server && network_game_is_splitscreen_local())))
	{
		owed = 0.0f;
		return allowed;
	}
	if (wanted - allowed > INTERPOLATION_STALL)
	{
		/* (a stall, not a hitch: dropped, as before, with what was owed) */
		if (dropped_logged++ < 20)
			platform_log("frame interpolation: a %.0f ms stall not caught up", wanted * 1000.0f);
		owed = 0.0f;
	}
	else if (wanted > allowed)
	{
		owed += wanted - allowed;
		if (owed > INTERPOLATION_CATCH_UP_MAXIMUM)
			owed = INTERPOLATION_CATCH_UP_MAXIMUM;
	}
	if (owed > 0.0f && allowed < most)
	{
		real paid = most - allowed < owed ? most - allowed : owed;

		allowed += paid;
		owed -= paid;
	}
	return allowed;
}

/* (harness) HALO_TEST_HITCH=<every ms>:<ms>: the game thread stalls that
long that often (as a settings change remaking the screen's targets or a
burst of texture decodes does on the Vita), for the pacing's test that the
game keeps real time through hitches (port/vita/tests/run_hitch_pacing_test.sh) */
static void main_test_hitch(
	void)
{
	extern unsigned long long vita_host_time_us(void) __attribute__((weak));
	extern void vita_host_sleep_us(unsigned long microseconds) __attribute__((weak));
	extern char *getenv(const char *name);
	extern long atol(const char *text);
	static long every = -1, length;
	static unsigned long long next_us;

	if (every < 0)
	{
		const char *setting = getenv("HALO_TEST_HITCH");
		const char *colon = setting ? strchr(setting, ':') : NULL;

		every = colon ? atol(setting) : 0;
		length = colon ? atol(colon + 1) : 0;
	}
	if (every > 0 && length > 0 && vita_host_time_us && vita_host_sleep_us && game_in_progress())
	{
		unsigned long long now = vita_host_time_us();

		if (!next_us)
			next_us = now + (unsigned long long)every * 1000;
		else if (now >= next_us)
		{
			vita_host_sleep_us((unsigned long)length * 1000);
			next_us = now + (unsigned long long)every * 1000;
		}
	}
}

static void main_update_time_unthrottled(
	void)
{
	static LARGE_INTEGER previous_counter;
	LARGE_INTEGER counter;
	LARGE_INTEGER frequency;
	real seconds_elapsed = 0.0f;
	real raw_seconds_elapsed = 0.0f;

	QueryPerformanceCounter(&counter);
	QueryPerformanceFrequency(&frequency);
	if (previous_counter.QuadPart && frequency.QuadPart)
	{
		seconds_elapsed = (real)((double)(counter.QuadPart - previous_counter.QuadPart) /
			(double)frequency.QuadPart);
	}
	previous_counter = counter;

	if (main_globals.movie)
	{
		seconds_elapsed = main_globals.recording_dt;
	}
	else
	{
		seconds_elapsed = PIN(seconds_elapsed, 0.0f, 1.0f);
		raw_seconds_elapsed = seconds_elapsed;
		/* (port) a split screen game - the Vita's solo multiplayer: a host
		with its own client on one machine and no other - is paced as a
		local game, at most two ticks a frame. As a network server it took
		up to a second's ticks (30) a frame to catch up with real time; a
		frame slowed by a heavy moment then ran more ticks, which made the
		next frame slower still, until frames of 1.3-1.7 s (Blood Gulch on
		the Vita). With no other machine there is nobody to keep up with. */
		if (main_globals.connection == _game_connection_local ||
			(main_globals.connection == _game_connection_network_server && network_game_is_splitscreen_local()))
		{
			if (debug_force_frame_rate_update)
				seconds_elapsed = CEILING(seconds_elapsed, 0.03333333507180214f);
			else
				seconds_elapsed = CEILING(seconds_elapsed, 0.06666667014360428f);
			/* (port) HALO_TICK_CATCH_UP=0 (the Vita's settings panel: Heavy
			scenes, Slow down): a frame elapses at most one tick, so when a
			tick takes longer than a frame's share the game plays slower
			than real time instead of running two ticks a frame and waiting
			for both (the frame rate halves then). Each tick is the same
			either way; only the pacing changes. Local games only (the
			connection test above: players of a networked game stay in
			step), and not in a cinematic, whose sound runs in real time. */
			if (seconds_elapsed > 0.03333333507180214f && !main_tick_catch_up() && game_in_progress() &&
				!cinematic_in_progress())
			{
				seconds_elapsed = 0.03333333507180214f;
			}
		}
		/* (port) a distributed network game - System Link and online play's
		netcode (NETCODE.md) - the same: its machines tick on their own
		clocks and nobody waits for anybody, but as a network server or
		client each took up to a second's ticks (30) a frame to catch up
		with real time, the spiral the split screen game had above. A host
		whose tick nears a tick's 33 ms - the Vita's, with a client, whose
		players it simulates and whose objects and corrections it sends
		every tick - fell behind, ran more ticks the next frame, and slower
		still: 1-5 fps for the host, and for its clients the host's players
		and objects frozen, then jumping a second on (the host's ticks
		and their updates came in bursts). Now at most two ticks a frame
		(HALO_NET_CATCH_UP_TICKS): a machine that cannot keep up plays
		slower than real time for a moment, as the campaign does; the
		others take its updates as they come (each stamped with its tick).
		Every network game is distributed now - System Link, online play
		and ad hoc alike (protocol 9 has no lockstep path) - so every one is
		paced so; a client left more than a second behind the host takes
		the host's clock at its next update (network_client_manager.c). */
		else if (main_globals.connection == _game_connection_network_server ||
			main_globals.connection == _game_connection_network_client)
		{
			seconds_elapsed = CEILING(seconds_elapsed, (real)main_network_catch_up_ticks() * 0.03333333507180214f);
			/* (port) HALO_TICK_CATCH_UP=0 for a host with no other machine
			in its game (a System Link game hosted to play a multiplayer
			map alone, as the Vita does): nobody to keep up with, so paced
			as the local game above */
			if (main_globals.connection == _game_connection_network_server &&
				seconds_elapsed > 0.03333333507180214f && !main_tick_catch_up() && game_in_progress() &&
				!cinematic_in_progress() && network_distributed_host_alone())
			{
				seconds_elapsed = 0.03333333507180214f;
			}
			/* (a co-op client too far ahead of a slow host waits for it) */
			if (main_globals.connection == _game_connection_network_client && network_coop_client_hold())
				seconds_elapsed = 0.0f;
		}
		/* (port) one tick a frame while two would not play faster
		(HALO_TICK_OVERLAP, above) */
		if (seconds_elapsed > 0.03333333507180214f && main_tick_pacing_one_tick())
			seconds_elapsed = 0.03333333507180214f;
		/* (port) frame interpolation: the time past those two ticks a frame
		caught up with in the frames after it */
		seconds_elapsed = main_interpolation_catch_up(raw_seconds_elapsed, seconds_elapsed);
	}
	{
		int halo_repeatable_run(void);

		if (halo_repeatable_run())
			seconds_elapsed = 1.0f / 30.0f;
	}

	{
		/* (debug) HALO_FIXED_TICK=1: every frame elapses exactly one tick,
		whatever the real time, so a run's simulation does not depend on the
		machine's speed (tick_hash.c compares runs tick by tick) */
		int halo_fixed_tick(void);

		if (halo_fixed_tick() && !main_globals.movie)
			seconds_elapsed = 1.0f / TICKS_PER_SECOND;
		/* (debug) HALO_FIXED_TICK_FRAMES=<n>: n frames a tick instead
		(tick_hash.c), the frames between drawn with frame interpolation */
		if (halo_fixed_tick() && !main_globals.movie && halo_fixed_tick_frames() > 1)
			seconds_elapsed = 0.03333333507180214f / (real)halo_fixed_tick_frames();
	}
	{
		/* (frame interpolation's pacing: when this frame's time was taken) */
		extern unsigned long long vita_host_time_us(void) __attribute__((weak));

		main_interpolation_pacing.update_us = vita_host_time_us ? vita_host_time_us() : 0;
	}

	main_globals.frame_start_milliseconds = system_milliseconds();
	main_globals.seconds_elapsed = seconds_elapsed;
	profile_seconds_elapsed(seconds_elapsed);
	main_globals.rasterizer_initial_index =
		rasterizer_globals.frame_and_vertical_blank_index;
}

#endif
static void main_update_time(
	void)
{
	unsigned long end_milliseconds;
	long milliseconds_elapsed;
	short requested_rate;
	short requested_interval;
	short elapsed_game_ticks;
	short slot;
	boolean framerate_throttle;
	__int64 target_index;
	__int64 minimum_target_index;
	short short_target_index;
	real seconds_elapsed;

#ifdef HALO_LINUX
	if (halo_frame_unthrottled())
	{
		main_update_time_unthrottled();
		return;
	}
#endif
	end_milliseconds = system_milliseconds();
	minimum_target_index = MAX(
		main_globals.rasterizer_target_index,
		main_globals.rasterizer_throttle_end_index);
	target_index = minimum_target_index;
	framerate_throttle = main_framerate_throttle_enabled();

	if (framerate_throttle)
	{
		csstrcpy(main_globals.vblank_debug_string, "");
		if (global_frame_rate_throttle && rasterizer_globals.framerate_throttle_target >= 0)
		{
			requested_interval = (short)(
				60 / (rasterizer_globals.framerate_throttle_target ? rasterizer_globals.framerate_throttle_target : 30));
			main_globals.vblank_interval_requested = requested_interval;

			if (rasterizer_globals.framerate_throttle_debug)
			{
				short best_interval;
				short current_interval;

				elapsed_game_ticks = game_time_get_elapsed();

				_snprintf(
					main_globals.vblank_debug_string + csstrlen(main_globals.vblank_debug_string),
					sizeof(main_globals.vblank_debug_string) - csstrlen(main_globals.vblank_debug_string),
					"last%6I64d init%6I64d achv%6I64d pres%6I64d g%d cur%d... ",
					main_globals.rasterizer_target_index,
					main_globals.rasterizer_initial_index,
					main_globals.rasterizer_throttle_start_index,
					main_globals.rasterizer_throttle_end_index,
					elapsed_game_ticks,
					main_globals.vblank_interval_current);

				best_interval = 5;
				short_target_index = (short)minimum_target_index;
				for (slot = 5; slot > 0; slot--)
				{
					short displayed_failure_count;
					short target_age;
					short slot_bucket;
					boolean ignore_failure;
					char const *label;
					__int64 last_failure_index;
					__int64 target_age_raw;

					ignore_failure = FALSE;
					displayed_failure_count = main_globals.vblank_failure_counts[slot];
					if (displayed_failure_count >= 99)
						displayed_failure_count = 99;

					last_failure_index = main_globals.vblank_last_failure_indices[slot];
					target_age_raw = short_target_index - last_failure_index;
					if (target_age_raw < 99)
						target_age = (short)target_age_raw;
					else
						target_age = 99;

					slot_bucket = (short)((slot + 1) / 2);
					current_interval = main_globals.vblank_interval_current;
					if ((short)((current_interval + 1) / 2) > slot_bucket &&
						(short)(current_interval / 2) <= slot_bucket &&
						elapsed_game_ticks > slot_bucket)
					{
						ignore_failure = TRUE;
					}

					if (main_globals.rasterizer_throttle_start_index >
						main_globals.rasterizer_initial_index + slot)
					{
						if (!ignore_failure)
						{
							long failure_count;

							failure_count = main_globals.vblank_failure_counts[slot];
							main_globals.vblank_failure_counts[slot] =
								(short)(failure_count + 1);
							main_globals.vblank_last_failure_indices[slot] = minimum_target_index;
						}

						_snprintf(
							main_globals.vblank_debug_string + csstrlen(main_globals.vblank_debug_string),
							sizeof(main_globals.vblank_debug_string) - csstrlen(main_globals.vblank_debug_string),
							"(%s%2d) ",
							ignore_failure ? "ignor" : "fail ",
							displayed_failure_count);
					}
					else
					{
						if (minimum_target_index >= last_failure_index + 15)
						{
							main_globals.vblank_failure_counts[slot] = 0;
							_snprintf(
								main_globals.vblank_debug_string + csstrlen(main_globals.vblank_debug_string),
								sizeof(main_globals.vblank_debug_string) - csstrlen(main_globals.vblank_debug_string),
								"(ok   %2d) ",
								target_age);
						}
						else
						{
							label = main_globals.vblank_failure_counts[slot] >= 4 ? "dn" : "wt";
							_snprintf(
								main_globals.vblank_debug_string + csstrlen(main_globals.vblank_debug_string),
								sizeof(main_globals.vblank_debug_string) - csstrlen(main_globals.vblank_debug_string),
								"(%s%2d/%2d) ",
								label,
								displayed_failure_count,
								target_age);
						}
					}

					if (slot >= main_globals.vblank_interval_requested &&
						main_globals.vblank_failure_counts[slot] < 4)
					{
						best_interval = slot;
					}
				}

				if (best_interval == 0)
					requested_rate = 999;
				else
					requested_rate = (short)(60 / best_interval);

				if (main_globals.vblank_interval_current < best_interval)
				{
					_snprintf(
						main_globals.vblank_debug_string + csstrlen(main_globals.vblank_debug_string),
						sizeof(main_globals.vblank_debug_string) - csstrlen(main_globals.vblank_debug_string),
						" FAILDOWN %d",
						requested_rate);
				}
				else if (best_interval < main_globals.vblank_interval_current)
				{
					_snprintf(
						main_globals.vblank_debug_string + csstrlen(main_globals.vblank_debug_string),
						sizeof(main_globals.vblank_debug_string) - csstrlen(main_globals.vblank_debug_string),
						" RESTORE  %d",
						requested_rate);
				}
				else
				{
					_snprintf(
						main_globals.vblank_debug_string + csstrlen(main_globals.vblank_debug_string),
						sizeof(main_globals.vblank_debug_string) - csstrlen(main_globals.vblank_debug_string),
						" MAINTAIN %d",
						requested_rate);
				}

				_snprintf(
					main_globals.vblank_debug_string + csstrlen(main_globals.vblank_debug_string),
					sizeof(main_globals.vblank_debug_string) - csstrlen(main_globals.vblank_debug_string),
					" des %d targ%6I64d",
					best_interval,
					minimum_target_index + best_interval);
				main_globals.vblank_interval_current = best_interval;
			}
			else
			{
				main_globals.vblank_interval_current = requested_interval;
			}

			target_index += main_globals.vblank_interval_current;
		}
	}
	else
	{
		milliseconds_elapsed = (long)(real)(
			(long)end_milliseconds - (long)main_globals.frame_start_milliseconds);
		main_globals.vblank_interval_held = FALSE;
		if (milliseconds_elapsed < 33)
		{
			profile_idle_start();
			if (global_frame_rate_throttle)
				Sleep(33 - milliseconds_elapsed);
			profile_idle_end();
		}
		else
		{
			profile_lapsed_msec(milliseconds_elapsed - 33);
		}
	}

	end_milliseconds = system_milliseconds();
	if ((__int64)rasterizer_globals.frame_and_vertical_blank_index > target_index)
		target_index = (__int64)rasterizer_globals.frame_and_vertical_blank_index;

	if (framerate_throttle)
	{
		seconds_elapsed =
			(real)(target_index - (__int64)main_globals.rasterizer_target_index) *
			0.01666666753590107f;
	}
	else
	{
		seconds_elapsed =
			(real)(end_milliseconds - main_globals.frame_start_milliseconds) *
			0.001000000047497451f;
	}

	if (main_globals.movie)
	{
		seconds_elapsed = main_globals.recording_dt;
	}
	else
	{
		seconds_elapsed = PIN(seconds_elapsed, 0.0f, 1.0f);
		if (main_globals.connection == _game_connection_local)
		{
			if (debug_force_frame_rate_update)
				seconds_elapsed = CEILING(seconds_elapsed, 0.03333333507180214f);
			else
				seconds_elapsed = CEILING(seconds_elapsed, 0.06666667014360428f);
		}
	}

	main_globals.frame_start_milliseconds = end_milliseconds;
	main_globals.rasterizer_target_index = target_index;
	main_globals.seconds_elapsed = seconds_elapsed;
	profile_seconds_elapsed(seconds_elapsed);
	main_globals.rasterizer_initial_index =
		rasterizer_globals.frame_and_vertical_blank_index;

	return;
}

void main_rasterizer_throttle(
	void)
{
	__int64 entry_index;
	__int64 target_index;
	__int64 end_index;
	__int64 index_delta;
	__int64 elapsed_index;
	unsigned long start_milliseconds;
	short lapsed_frames;
	boolean did_throttle;
	boolean precache_in_progress;
	boolean synchronized;
	char const *description;

	entry_index = rasterizer_globals.frame_and_vertical_blank_index;
	did_throttle = FALSE;
	main_globals.rasterizer_throttle_start_index =
		rasterizer_globals.frame_and_vertical_blank_index + 1;
#ifdef HALO_LINUX
	if (rasterizer_globals.framerate_throttle && !halo_frame_unthrottled())
#else
	if (rasterizer_globals.framerate_throttle)
#endif
	{
		target_index = main_globals.rasterizer_target_index;
		target_index--;
		if ((__int64)rasterizer_globals.frame_and_vertical_blank_index < target_index)
		{
			start_milliseconds = system_milliseconds();
			precache_in_progress = cache_files_precache_in_progress();
			did_throttle = TRUE;
			profile_idle_start();
			while ((__int64)rasterizer_globals.frame_and_vertical_blank_index < target_index)
			{
#ifdef HALO_LINUX
				/* port (from OpenCE e799d081): the native builds sleep
				between looks. The Xbox spun here; on a port each look at the
				clock is a system call, and a game held to the vertical blank
				(display.vsync on, display.interpolation off) spent its main
				thread asking the time, on the Vita while the vertical blank's
				own thread waited for a core. A millisecond is well inside a
				frame */
				(void)precache_in_progress;
				Sleep(1);
#else
				if (precache_in_progress)
				{
					Sleep(1);
				}
#endif
				if (system_milliseconds() > start_milliseconds + 1000)
				{
					console_warning(
						"stuck waiting for VBLANK callback! disabling rasterizer framerate control");
					rasterizer_globals.framerate_throttle = FALSE;
					break;
				}
			}
			profile_idle_end();
		}
	}

#ifdef HALO_LINUX
	if (halo_frame_unthrottled() && halo_interpolation_enabled())
	{
		/* (port) frame interpolation: one or two frames a tick, each ending
		at its slot of the tick (main_interpolation_pacing), whatever
		display.frame_cap says */
		main_interpolation_sleep();
	}
	else if (halo_frame_unthrottled() && !halo_interpolation_enabled())
	{
		/* (port) unthrottled without interpolation: the picture changes only
		with the 30 Hz ticks, so frames are capped at 30 a second by sleeping
		(a light view would otherwise loop at hundreds a second, drawing the
		same image) - display.frame_cap, 0 for none */
		extern unsigned long long vita_host_time_us(void) __attribute__((weak));
		extern void vita_host_sleep_us(unsigned long microseconds) __attribute__((weak));
		extern char *getenv(const char *name);
		extern long atol(const char *text);
		static unsigned long long previous_us;
		static long cap = -1;
		static unsigned long settings_seen;
		extern volatile unsigned long halo_settings_generation;

		if (cap < 0 || settings_seen != halo_settings_generation)
		{
			settings_seen = halo_settings_generation;
			const char *setting = getenv("HALO_FRAME_CAP");
			cap = setting ? atol(setting) : 30;
		}
#ifdef HALO_DEDICATED_SERVER
		/* (a dedicated server: the tick rate with machines connected, a few
		frames a second without) */
		cap = dedicated_server_frame_cap();
#endif
		if (cap > 0 && vita_host_time_us && vita_host_sleep_us)
		{
			unsigned long long period = 1000000ull / (unsigned long long)cap;
			unsigned long long now = vita_host_time_us();

			/* (port) capped at the tick rate, a frame ends half a tick
			after the last tick boundary, not a fixed period after the frame
			before. The game runs as many ticks as whole ticks have passed
			since the last frame (game_time_update's leftover): frames a
			period apart sat wherever their phase drifted to, and near a
			tick boundary the sleep's jitter (and anything else that moved a
			frame by a millisecond) gave a frame no tick, so the same picture
			twice, and the next two - the uneven motion of the weapon and
			the view at a steady 30 a second. Half a tick away from either
			boundary, each frame runs one. HALO_FRAME_PHASE_LOCK=0: the fixed
			period again. */
			{
				extern real game_time_get_tick_fraction(void);
				static int phase_lock = -1;

				if (phase_lock < 0)
				{
					const char *setting = getenv("HALO_FRAME_PHASE_LOCK");

					phase_lock = !setting || atol(setting) != 0;
				}
				/* (only for a frame that fit in the period: one that took
				longer waited for nothing before, and would now wait up to
				half a tick more whenever its end fell early in a tick - a
				steady 40 ms frame ran at 24 a second instead of 25) */
				if (phase_lock && cap == TICKS_PER_SECOND && previous_us && now - previous_us < period)
				{
					real fraction = game_time_get_tick_fraction();

					/* (1: no game running, or paused; the test also keeps
					the period within half a tick to a tick and a half) */
					if (fraction >= 0.0f && fraction < 1.0f)
						period = (unsigned long long)((1.5f - fraction) * (1000000.0f / TICKS_PER_SECOND));
				}
			}
			if (previous_us && now - previous_us < period)
			{
				vita_host_sleep_us((unsigned long)(period - (now - previous_us)));
				now = vita_host_time_us();
			}
			previous_us = now;
		}
	}
#endif
	end_index = rasterizer_globals.frame_and_vertical_blank_index + 1;
	synchronized =
		main_globals.vblank_interval_current == main_globals.vblank_interval_requested;
	main_globals.rasterizer_throttle_end_index = end_index;
	index_delta = end_index - main_globals.rasterizer_target_index;
	lapsed_frames = (short)PIN(index_delta, 0, 0x7FFF);

	if (did_throttle)
	{
		elapsed_index = rasterizer_globals.frame_and_vertical_blank_index - entry_index;
		description = "THROTTLE";
	}
	else
	{
		elapsed_index = lapsed_frames;
		description = lapsed_frames == 0 ? "SYNCED  " : "LAPSED  ";
	}

	_snprintf(
		main_globals.vblank_debug_string + csstrlen(main_globals.vblank_debug_string),
		sizeof(main_globals.vblank_debug_string) - csstrlen(main_globals.vblank_debug_string),
		"%6I64d(targ%6I64d %s%2d)",
		entry_index,
		main_globals.rasterizer_target_index,
		description,
		elapsed_index);
	main_globals.vblank_interval_held =
		main_globals.vblank_interval_current > 0 && lapsed_frames == 0;
	profile_lapsed_frames(
		lapsed_frames,
		synchronized,
		main_globals.vblank_debug_string);

	return;
}

static void main_setup_connection(
	void)
{
	struct game_options options;

	if (main_globals.playback_last_recording)
		main_globals.want_to_be_at_main_menu = FALSE;

	if (main_globals.want_to_be_at_main_menu)
	{
		main_menu_load();
		return;
	}

	if (main_globals.playback_last_recording)
	{
		main_globals.connection = _game_connection_film_playback;
		error(_error_silent, "error opening saved film");
		main_globals.want_to_be_at_main_menu = TRUE;
		main_menu_load();
	}
	else
	{
		main_globals.connection = _game_connection_local;
		game_options_new(&options);
		csstrncpy(
			options.map_name,
			main_globals.soloplayer_map_name,
			NUMBEROF(options.map_name) - 1);
		options.map_name[NUMBEROF(options.map_name) - 1] = 0;
		options.difficulty = global_difficulty_level;
#ifdef HALO_LINUX
		platform_log("new map: precaching %s", options.map_name);
#endif
		game_precache_new_map(options.map_name, TRUE);
#ifdef HALO_LINUX
		platform_log("new map: disposing of the old map");
#endif
		game_dispose_from_old_map();
		main_new_map(&options);
	}

	return;
}

static void main_initialize_time(
	void)
{
	main_globals.frame_start_milliseconds = system_milliseconds();
	main_globals.rasterizer_target_index = 0;
	rasterizer_set_vblank_callback(main_vertical_blank_interrupt_handler);
	main_globals.vblank_flip_delta_index = 0;
	csmemset(main_globals.vblank_flip_deltas, 0, sizeof(main_globals.vblank_flip_deltas));
	main_globals.d3d_flip_count = d3d_find_flipcount();
	return;
}

static void main_reset_map_private(
	void)
{
	if (!game_time_get_paused())
	{
#ifdef HALO_LINUX
		/* (port: a Forge game's layout taken while its objects are there,
		placed again once the reset map's player has spawned:
		port/linux/game/forge.c, the Forge menu's NEW ROUND) */
		void forge_map_resetting(void);
		void forge_map_reset(void);

		forge_map_resetting();
#endif
		scenario_switch_structure_bsp(0);
		game_dispose_from_old_map();
		input_flush();
		game_initialize_for_new_map();
		create_local_players();
#ifdef HALO_LINUX
		forge_map_reset();
#endif
		game_time_start();
		game_initial_pulse();
		ui_widgets_disable_pause_game(30);

		main_globals.reset_map = FALSE;
#ifdef HALO_LINUX
		platform_log("map reset: the level started over");
#endif
	}

	return;
}

static void screenshot_render(
	struct render_window *windows)
{
	char path[512];
	struct file_reference reference;
	point2d screenshot_page_index;
	point2d screenshot_index;
	struct bitmap_data *bitmap;
	long screenshot_width;
	long screenshot_height;

	global_screenshot_size = PIN(global_screenshot_size, 1, 3);
	screenshot_width =
		rasterizer_globals.reserved04.screen_bounds.x1 -
		rasterizer_globals.reserved04.screen_bounds.x0;
	screenshot_height =
		rasterizer_globals.reserved04.screen_bounds.y1 -
		rasterizer_globals.reserved04.screen_bounds.y0;
	bitmap = bitmap_2d_new(
		global_screenshot_size * screenshot_width,
		global_screenshot_size * screenshot_height,
		0,
		_bitmap_format_x8r8g8b8);

	if (bitmap && bitmap->base_address)
	{
		console_printf(TRUE, "");
		console_close();

		for (screenshot_page_index.y = 0;
			screenshot_page_index.y < global_screenshot_count.count;
			screenshot_page_index.y++)
		{
			for (screenshot_page_index.x = 0;
				screenshot_page_index.x < global_screenshot_count.count;
				screenshot_page_index.x++)
			{
				for (screenshot_index.y = 0;
					screenshot_index.y < global_screenshot_size;
					screenshot_index.y++)
				{
					for (screenshot_index.x = 0;
						screenshot_index.x < global_screenshot_size;
						screenshot_index.x++)
					{
						if (global_screenshot_count.count > 1 ||
							global_screenshot_size > 1)
						{
							render_frame(
								windows,
								1,
								&screenshot_page_index,
								&screenshot_index,
								bitmap,
								0.0f);
							render_frame_present(&screenshot_index, bitmap);
						}
						else
						{
							render_frame(windows, 1, NULL, NULL, bitmap, 0.0f);
							render_frame_present(NULL, bitmap);
						}
					}
				}

				sprintf(
					path,
					"%dscreenshot%d%d.tif",
					main_globals.screenshot_identifier,
					screenshot_page_index.y,
					screenshot_page_index.x);
				file_reference_create_from_path(&reference, path, FALSE);
				screenshot_record(bitmap, &reference);
			}
		}

		main_globals.screenshot_identifier++;
		bitmap_delete(bitmap);
	}

	global_screenshot_count.count = 0;
	return;
}

void main_framerate_render(
	void)
{
#ifdef HALO_VITA
	{
		/* (port) the Vita's settings panel has an "FPS counter" switch,
		HALO_FRAMERATE_COUNTER: it has the last word over init.txt's
		display_framerate, read again after each change in the panel */
		extern char *getenv(const char *name);
		extern int atoi(const char *text);
		extern volatile unsigned long halo_settings_generation;
		static unsigned long settings_seen = (unsigned long)-1;

		if (settings_seen != halo_settings_generation)
		{
			const char *setting = getenv("HALO_FRAMERATE_COUNTER");

			settings_seen = halo_settings_generation;
			if (setting)
				display_framerate = atoi(setting) != 0;
		}
	}
#endif
	if (display_framerate)
	{
		long font_tag_index;

		font_tag_index = hud_globals->messaging.single_player_font.index;
		if (font_tag_index != NONE)
		{
			real frame_seconds;
			real frame_rate_real;
			long frame_rate;
			rectangle2d bounds;
#ifdef HALO_LINUX
			/* room for three digits under C99 snprintf, which (unlike MSVC's
			_snprintf) keeps a byte of the count for the terminator */
			char frame_rate_string[8];
#else
			char frame_rate_string[4];
#endif

			bounds = render.camera.window_bounds;
#ifdef HALO_LINUX
			/* The native ports draw at the display's refresh rate, up to
			hundreds of frames a second: show frames per second averaged over
			half a second, counting each frame once (split screen draws this
			once per view), with no 100 cap. */
			{
				static unsigned long counted_frame_start = 0;
				static real window_seconds = 0.0f;
				static long window_frames = 0;
				static long average_frame_rate = 0;

				if (main_globals.frame_start_milliseconds != counted_frame_start)
				{
					counted_frame_start = main_globals.frame_start_milliseconds;
					window_seconds += main_globals.seconds_elapsed;
					window_frames++;
					if (window_seconds >= 0.5f)
					{
						average_frame_rate = fast_ftol(window_frames / window_seconds);
						window_seconds = 0.0f;
						window_frames = 0;
					}
				}
				frame_rate = PIN(average_frame_rate, 0, 999);
				(void)frame_seconds;
				(void)frame_rate_real;
			}
#else
			frame_seconds = MAX(main_globals.seconds_elapsed, 0.01f);
			frame_rate_real = 1.0f / frame_seconds;
			frame_rate = fast_ftol(frame_rate_real);
			if (main_globals.vblank_interval_held)
				frame_rate = 60 / main_globals.vblank_interval_current;
#endif

			_snprintf(
				frame_rate_string,
				NUMBEROF(frame_rate_string) - 1,
				"%d",
				(short)frame_rate);
			frame_rate_string[NUMBEROF(frame_rate_string) - 1] = 0;
			bounds.x0 = (short)(bounds.x1 - 50);
			bounds.y0 = (short)(bounds.y1 - 50);
			draw_string_set_format(NONE, _text_justification_left, 0);
			draw_string_set_color(
				(short)frame_rate >= 30 ? global_real_argb_green : global_real_argb_red);
			draw_string_set_font(font_tag_index);
			rasterizer_draw_string(&bounds, NULL, NULL, 0, frame_rate_string);
		}
	}

	if (display_vblank_deltas)
	{
		long font_tag_index;

		font_tag_index = hud_globals->messaging.single_player_font.index;
		if (font_tag_index != NONE)
		{
			short index;
			rectangle2d bounds;
			char delta_string[4];

			bounds = render.camera.window_bounds;
			bounds.x0 = (short)(bounds.x1 - 50);
			bounds.y0 = (short)(bounds.y1 - 50);
			index = (short)((main_globals.vblank_flip_delta_index + 14) % 15);
			while (index != main_globals.vblank_flip_delta_index)
			{
				bounds.y0 -= 20;
				bounds.y1 -= 20;
				_snprintf(
					delta_string,
					NUMBEROF(delta_string) - 1,
					"%d",
					main_globals.vblank_flip_deltas[index]);
				delta_string[NUMBEROF(delta_string) - 1] = 0;
				draw_string_set_format(NONE, _text_justification_right, 0);
				draw_string_set_font(font_tag_index);
				draw_string_set_color(
					main_globals.vblank_flip_deltas[index] == 2
						? global_real_argb_white
						: global_real_argb_red);
				rasterizer_draw_string(&bounds, NULL, NULL, 0, delta_string);
				index = (short)((index + 14) % 15);
			}
		}
	}

	if (display_precache_progress && cache_files_precache_in_progress())
	{
		long font_tag_index;

		font_tag_index = hud_globals->messaging.single_player_font.index;
		if (font_tag_index != NONE)
		{
			real progress;
			long progress_percent;
			rectangle2d bounds;
			char progress_string[4];

			if (cache_files_precache_map_status(&progress) == 0)
			{
				real progress_percent_real;

				bounds = render.camera.window_bounds;
				progress_percent_real = progress * 100.0f;
				progress_percent = fast_ftol(progress_percent_real);
				_snprintf(
					progress_string,
					NUMBEROF(progress_string) - 1,
					"%d",
					(short)progress_percent);
				progress_string[NUMBEROF(progress_string) - 1] = 0;
				bounds.x0 = (short)(bounds.x1 - 50);
				bounds.y0 = (short)(bounds.y1 - 100);
				draw_string_set_format(NONE, _text_justification_left, 0);
				draw_string_set_color(global_real_argb_purple);
				draw_string_set_font(font_tag_index);
				rasterizer_draw_string(&bounds, NULL, NULL, 0, progress_string);
			}
		}
	}

	return;
}

void halt_and_catch_fire(
	void)
{
	short gamepad_index;
	long font_tag_index;
	struct scenario *scenario;
	struct rasterizer_frame_begin_parameters frame_parameters;
	struct rasterizer_window_begin_parameters window_parameters;

#ifdef HALO_LINUX
	if (halo_epoch_threaded)
	{
		/* with the tick on its own thread this may run there, and drawing
		the error screen from it wedged the Vita (a second producer on the
		render's command ring): the error is in the log, and a deliberate
		crash gets every thread into the core dump */
		platform_log("halt_and_catch_fire: a fatal error (see the lines above); crashing for the dump");
		*(volatile int *)8 = 0;
	}
	/* (the error screen from here on: what it shows, its last lines, in the
	log too - a headless run's asserts were seen nowhere else) */
	{
		char const *text = error_get();
		size_t length = text ? strlen(text) : 0;

		/* (the first line too when the text is longer than the log keeps:
		the error itself, the lines after it what followed - 03a's surfaces,
		the reason only in debug.txt) */
		if (length > 1200)
		{
			size_t first = strcspn(text, "\r\n");

			platform_log("halt_and_catch_fire: the first error: %.*s%s", (int)(first > 1000 ? 1000 : first), text,
				first > 1000 ? "..." : "");
		}
		platform_log("halt_and_catch_fire: the game halts on an error: %s%s", length > 1200 ? "..." : "",
			length > 1200 ? text + length - 1200 : text ? text : "");
	}
#endif
	if (!global_screenshot_count.halt_recursion_lock)
	{
		scenario = global_scenario_try_and_get();
		global_screenshot_count.halt_recursion_lock = TRUE;
		for (gamepad_index = 0; gamepad_index < MAXIMUM_GAMEPADS; gamepad_index++)
		{
			if (input_has_gamepad(gamepad_index))
			{
				input_set_gamepad_rumbler_state(
					gamepad_index,
					0,
					0);
			}
		}

		if (scenario)
		{
			font_tag_index = interface_get_tag_index(_interface_font_terminal);
		}
		if (!scenario || font_tag_index == NONE)
		{
			font_tag_index = tag_loaded(
				FONT_GROUP_TAG,
				"old tags\\internal system plain");
		}

		while (TRUE)
		{
			rasterizer_reset_state();
			csmemset(&frame_parameters, 0, sizeof(frame_parameters));
			rasterizer_frame_begin(&frame_parameters);
			rasterizer_windows_begin();

			csmemset(&window_parameters, 0, sizeof(window_parameters));
			window_parameters.camera.position = *global_origin3d;
			window_parameters.camera.forward = *global_forward3d;
			window_parameters.camera.up = *global_up3d;
			window_parameters.camera.mirrored = FALSE;
			window_parameters.camera.vertical_field_of_view =
				2.0f * arctangent(
					0.75f * render_camera_get_adjusted_field_of_view_tangent(
						DEGREES_TO_RADIANS(80.0f)),
					1.0f);
			window_parameters.camera.z_near = rasterizer_globals.near_clip_distance;
			window_parameters.camera.viewport_bounds.x0 = 0;
#ifdef HALO_LINUX
			window_parameters.camera.viewport_bounds.x1 = (short)halo_screen_width();
#else
			window_parameters.camera.viewport_bounds.x1 = 640;
#endif
			window_parameters.camera.viewport_bounds.y0 = 0;
			window_parameters.camera.viewport_bounds.y1 = 480;
			window_parameters.camera.z_far = rasterizer_globals.far_clip_distance;
			render_camera_build_frustum(
				&window_parameters.camera,
				NULL,
				&window_parameters.frustum,
				TRUE);
			window_parameters.rasterizer_target = 0;
			window_parameters.fog.atmospheric_color = *global_real_rgb_blue;
			window_parameters.fog.atmospheric_maximum_distance = 0.0f;
			window_parameters.fog.atmospheric_minimum_distance = 0.0f;
			window_parameters.fog.planar_mode = 0;
			render.camera = window_parameters.camera;
			rasterizer_window_begin(&window_parameters);

			if (font_tag_index != NONE)
			{
				point2d cursor = { 0, 0 };
				rectangle2d bounds = rasterizer_globals.reserved04.frame_bounds;

				draw_string_set_draw_mode(
					font_tag_index,
					NONE,
					0,
					0,
					global_real_argb_white);
				draw_string_set_tab_stops(NULL, 0);
				draw_string_set_color(global_real_argb_white);
				rasterizer_draw_string(
					&bounds,
					NULL,
					&cursor,
					-4,
					"halobeta xbox 01.01.14.2342 built at: Jan 14 2002 12:49:20");
				bounds.y0 = cursor.y - 1;
				rasterizer_draw_string(
					&bounds,
					NULL,
					&cursor,
					-4,
					error_get());
			}

			rasterizer_transparent_geometry_draw(TRUE);
			rasterizer_transparent_geometry_draw(FALSE);
			rasterizer_debug_draw();
			rasterizer_window_end();
			rasterizer_windows_end();
			rasterizer_frame_end();
			rasterizer_present(NULL, NULL);
			input_update();
		}
	}

	exit(0);
	return;
}

void main_loop_of_death(
	void)
{
	while (TRUE)
	{
		input_frame_begin();
		input_update();
		shell_idle();
		event_manager_update();
		telnet_console_process();
		process_ui_widgets();
		main_pregame_render();
		main_rasterizer_throttle();
		main_present_frame();
		input_frame_end();
	}

	return;
}

#ifdef HALO_LINUX
#include <stdlib.h>
unsigned long long vita_host_time_us(void);
/* (variadic: without a prototype the doubles went to VFP registers, and the
log read zeros) */
void platform_log(const char *format, ...);
extern volatile unsigned long long halo_cache_lock_wait_us[2];
extern volatile unsigned long long halo_marker_wait_us[2];
extern volatile unsigned long halo_cache_lock_acquires;
extern volatile unsigned long long halo_tick_sound_us;
extern volatile unsigned long halo_tick_sound_ticks;
static unsigned long long halo_main_render_now(void) { return vita_host_time_us ? vita_host_time_us() : 0; }
static unsigned long long halo_main_render_windows_started, *halo_main_render_sound_us, *halo_main_render_windows_us, *halo_main_render_frames;
#endif

void main_game_render(
	double time_delta_since_tick_sec)
{
	boolean force_single_screen;
	long window_index;
	struct render_window *window;
	struct observer_result const *observer;
	long player_window_count;
	long window_count;
	short last_local_player_index;

	lock_global_random_seed();
	collision_log_continue_period(TRUE);
#ifdef HALO_LINUX
	{
		/* HALO_RENDER_PROFILE=1: sound_render and the windows' rendering,
		the two halves of this function (render.c times the scene phases) */
		static unsigned long long sound_us, windows_us, frames;
		unsigned long long before = halo_main_render_now();

		/* with the tick on its own thread, sound_render runs there after
		the tick (tick_thread.c): the sound manager's state (looping
		sounds, channels) is the tick's, and reading it from here met
		sounds still being created */
		if (!halo_epoch_threaded)
			sound_render();
		sound_us += halo_main_render_now() - before;
		halo_main_render_windows_started = halo_main_render_now();
		halo_main_render_sound_us = &sound_us;
		halo_main_render_windows_us = &windows_us;
		halo_main_render_frames = &frames;
	}
#else
	sound_render();
#endif
	force_single_screen = game_engine_force_single_screen();
	last_local_player_index = NONE;

	window_count = PIN(local_player_count(), 1, MAXIMUM_LOCAL_PLAYERS);
	player_window_count = window_count;
	if (force_single_screen || cinematic_in_progress())
	{
		window_count = 1;
		player_window_count = 1;
	}

	for (window_index = 0; window_index < player_window_count; window_index++)
	{
		window = &global_screenshot_count.windows[window_index];
		observer = NULL;

		compute_window_bounds(
			window_index,
			player_window_count,
			&window->rasterizer_camera.viewport_bounds,
			&window->rasterizer_camera.window_bounds);
		if (force_single_screen)
		{
			window->local_player_index = NONE;
		}
		else if (window_index < window_count)
		{
			if (!rasterizer_debug_options.force_all_player_views_to_default_player ||
				last_local_player_index == NONE)
			{
				if (game_connection() == _game_connection_film_playback)
				{
					last_local_player_index = 0;
				}
				else
				{
					last_local_player_index = local_player_get_next(last_local_player_index);
				}
			}

			window->local_player_index = last_local_player_index;
			observer = observer_get_camera(window->local_player_index);
#ifdef HALO_LINUX
			observer = render_interpolation_camera(window->local_player_index, observer);
#endif
		}
		else
		{
			window->local_player_index = NONE;
		}

		set_window_camera_values(window, observer);
		window->console_window = FALSE;
	}

	window = &global_screenshot_count.windows[player_window_count];
	compute_window_bounds(
		0,
		1,
		&window->rasterizer_camera.viewport_bounds,
		&window->rasterizer_camera.window_bounds);
	window->local_player_index = NONE;
	window->console_window = TRUE;
	set_window_camera_values(window, NULL);

	if (global_screenshot_count.count <= 0)
	{
		render_frame(
			global_screenshot_count.windows,
			player_window_count + 1,
			NULL,
			NULL,
			main_globals.movie,
			(real)time_delta_since_tick_sec);
	}
	else
	{
		screenshot_render(global_screenshot_count.windows);
	}

	collision_log_end_period();
	unlock_global_random_seed();
#ifdef HALO_LINUX
	if (halo_main_render_frames)
	{
		*halo_main_render_windows_us += halo_main_render_now() - halo_main_render_windows_started;
		if (++*halo_main_render_frames % 300 == 0)
		{
			static int enabled = -1;
			if (enabled < 0) { const char *e = getenv("HALO_RENDER_PROFILE"); enabled = e && atoi(e) != 0; }
			if (enabled)
				platform_log("render-split (ms/frame): sound_render %.2f windows %.2f | cache lock waits: render %.2f tick %.2f, acquires %lu/frame | marker waits: render %.2f tick %.2f | sound_render on the tick %.2f ms/tick",
					(double)*halo_main_render_sound_us / 300000.0, (double)*halo_main_render_windows_us / 300000.0,
					(double)halo_cache_lock_wait_us[0] / 300000.0, (double)halo_cache_lock_wait_us[1] / 300000.0,
					halo_cache_lock_acquires / 300,
					(double)halo_marker_wait_us[0] / 300000.0, (double)halo_marker_wait_us[1] / 300000.0,
					halo_tick_sound_ticks ? (double)halo_tick_sound_us / 1000.0 / (double)halo_tick_sound_ticks : 0.0);
				halo_tick_sound_us = 0;
				halo_tick_sound_ticks = 0;
				halo_cache_lock_wait_us[0] = halo_cache_lock_wait_us[1] = 0;
				halo_marker_wait_us[0] = halo_marker_wait_us[1] = 0;
				halo_cache_lock_acquires = 0;
			*halo_main_render_sound_us = 0; *halo_main_render_windows_us = 0;
		}
	}
#endif
	return;

}

#ifdef HALO_LINUX
/* (port, debug) HALO_TEST_COMMANDS="tick:command;tick:command...": console
commands run at the top of the main loop once the game time reaches each
tick, for testing the save paths without a controller, e.g.
"300:game_save_totally_unsafe;600:game_revert" ("L300:..." waits for a
level: not the main menu's scenario). Besides the console's
own, @skip asks for a cinematic skip (as the controller does), @quit
does the pause menu's Save and Quit, @menu goes back to the main menu
without saving, "@error N [nonmodal]" shows error N's dialog (display_error),
"@abort N" the error that offers to end the game, "@say title|text" and
"@ask title|text" the platform's message and question (@answer logs its
answer), @exit ends the game, "@h2pause [name ms]" opens a Halo 2 level's own pause
menu (h2_menu_pause_open, as Start does; the frame ms later saved as name),
"@shotlater name ms" the frame ms later saved as name (by the clock; "C<ms>:command" runs a command
by the clock, ms after the one before it ran, game time stopped or not), and "@camera x y z yaw pitch" puts
the debug camera there (degrees; yaw 0 looks along +x, pitch up is
positive), through d:\\camera.txt and debug_camera_load ("@pan x y z yaw
pitch yaw_rate pitch_rate": from then on turned by the rates, in degrees a
tick, every frame), "M<tick>:..." runs in turn, each once a map has
loaded since the one before it ran (map cycles), "@tv name" puts every player's unit at the centre of
that scenario trigger volume (the benchmarks walk the player through a
level's encounters this way: triage/perf2-status.md), "@where" logs where
every vehicle and scenery object is, "@seat" which vehicle and seat each
player's unit rides in, "@look pitch [zoom]" turns the first local
player's view to that pitch (degrees, down negative) and, given, sets its
zoom level (-1 none), and "@legs" logs the frames its own legs were drawn in
(display.first_person_legs, first_person_legs.c), "@ragdoll boom|kill
[count] [range]" sets off a grenade's explosion beside (or kills) the
nearest living characters and "@ragdoll stats|check" logs the dead bodies'
ragdolls (display.ragdolls, ragdolls.c), and "@shot name"
has the next frame presented saved as name.bmp in HALO_SCREENSHOT_DIR
(the desktop GL device; on the Vita its display, as name<frame>.bmp);
"@set VARIABLE value" changes a setting as the Vita's settings panel does
(vita_settings_set, through halo_test_setting_hook; elsewhere the variable, and the settings generation the
readers watch); "@host command" asks for a host command (kick, ban,
bringto) as the Vita's Play page does (main_request_host_command),
"@update" presses the settings panel's Check for updates
(update_check_request, port/linux/src/update_notify.c), and
"@sound tag [n]" plays that sound tag (the nth so named) as
sound_impulse_start does with no object, and "@weapon P name" takes
player P's weapons and gives it one of the first weapon tag with name in
its name ("@ground P name" puts one on the ground under player P's unit,
where its pickup prompt shows), ("@front P Q distance [side [height]]" stands player Q's unit in
front of player P's, facing it, "@orbit P distance yaw pitch" puts the debug
camera on player P's unit, "@anim P name [frame]" plays an animation of its
graph on player P's unit, "@marker P name" logs where one of its markers
is and "@enter P name seat" seats it in the nearest vehicle so named ("last":
the one @vspawn made last): the
player models' tests). In a desktop test
build "@mouse dx dy" and "@key name" push a
motion of the mouse or a key's press into SDL's queue, as the real ones
arrive (sdl_platform.c; "@aim angles" logs the facing). Each runs once,
at the first frame whose game time has reached its tick. */
void game_state_save_to_persistent_storage(void);
/* (the Vita's settings panel sets it: vita_settings_load) */
int (*halo_test_setting_hook)(const char *variable, const char *value);
extern volatile unsigned long halo_settings_generation;
void platform_log(const char *format, ...);
/* (@shot: the name of the next frame's screenshot, read by the present) */
char halo_screenshot_name[64];
/* (@shots prefix count: the next count frames presented, one file each) */
char halo_screenshot_burst_prefix[48];
volatile long halo_screenshot_burst_left, halo_screenshot_burst_index;

static void main_test_camera(char const *arguments);
/* (@biped's last biped made, @bipedcam's) */
static long main_test_biped = NONE;
/* (@vspawn's last vehicle made, "@enter P last seat"'s) */
long main_test_vehicle = NONE;
static void main_test_field_of_view(void);
static boolean main_test_trigger_volume(char const *name, boolean stand);
static void main_test_goto(char const *command);
static void main_test_bsp_switch_trigger(char const *arguments);
static void main_test_autoplay(void);
/* ("@autoplayevery N": the ticks between @autoplay's steps, 0 none) */
static long main_test_autoplay_every;
static void main_test_autoplay_toward_bsp(struct scenario *scenario, short wanted, char const *why);
/* (@autoplay's own commands, run by the list: a command and the ticks it waits) */
static struct { long delay; char command[120]; } main_test_injected[48];
static short main_test_injected_count;
#ifndef HALO_RELEASE
/* (the Halo 2 campaign auto-run harness, tools/h2run.sh: "@h2run fast|real
[seconds]" plays the level unattended - main_test_h2run_update - and its
events are logged by h2_run.c, HALO_H2_RUN) */
static int main_h2run_mode;          /* 0 off, 1 fast, 2 real time */
static long main_h2run_limit;        /* the level's ticks before the run gives up (0: none) */
static int main_h2run_won;           /* the level won: frames to the end of the run */
extern unsigned long h2_run_beats;
extern char h2_run_shot_kind[16];
extern char h2_run_wait_text[96];
extern boolean h2_run_wait_seen;
void h2_run_log(char const *kind, char const *format, ...);
boolean h2_run_enabled(void);
short h2_ai_harness_named(char const *name, boolean kill);
int hs_runtime_script_ended_by_name(char const *name);
static void main_test_h2run_update(void);
/* ("@waitscript name [s]", "@waitsquad name [s]", "@waitlog text [s]": the
command list held - its later commands' ticks moved on by the wait - until
the script ended, the squads' living are none, an h2run event line holds
the text, or the seconds (default 300) ran out) */
static struct { int kind; char what[96]; long started, until; } main_test_wait;
#endif
/* damage.c's */
void damage_kill_object_for_player(long object_index, long player_index);

/* (main_request_host_command) the host commands asked for, run in order at
the top of the main loop (main_host_commands_update) */
#include <pthread.h>
enum
{
	MAXIMUM_REQUESTED_HOST_COMMANDS = 8,
};
static pthread_mutex_t main_host_commands_lock = PTHREAD_MUTEX_INITIALIZER;
static char main_host_commands[MAXIMUM_REQUESTED_HOST_COMMANDS][96];
/* (who asked, for the log: the settings panel's Play page, a test's @host,
the Halo 3 menus' scenes) */
static char const *main_host_command_sources[MAXIMUM_REQUESTED_HOST_COMMANDS];
static short main_host_command_count;

boolean main_request_host_command_from(
	char const *command,
	char const *source)
{
	boolean queued = FALSE;

	if (!command || strlen(command) >= sizeof(main_host_commands[0]))
		return FALSE;
	pthread_mutex_lock(&main_host_commands_lock);
	if (main_host_command_count < MAXIMUM_REQUESTED_HOST_COMMANDS)
	{
		main_host_command_sources[main_host_command_count] = source ? source : "host";
		strcpy(main_host_commands[main_host_command_count++], command);
		queued = TRUE;
	}
	pthread_mutex_unlock(&main_host_commands_lock);
	return queued;
}

boolean main_request_host_command(
	char const *command)
{
	return main_request_host_command_from(command, "settings panel");
}

static void main_host_commands_update(
	void)
{
	char commands[MAXIMUM_REQUESTED_HOST_COMMANDS][96];
	char const *sources[MAXIMUM_REQUESTED_HOST_COMMANDS];
	short count;
	short index;

	pthread_mutex_lock(&main_host_commands_lock);
	count = main_host_command_count;
	memcpy(commands, main_host_commands, sizeof(commands[0]) * count);
	memcpy(sources, main_host_command_sources, sizeof(sources[0]) * count);
	main_host_command_count = 0;
	pthread_mutex_unlock(&main_host_commands_lock);
	for (index = 0; index < count; index++)
	{
		platform_log("host command (%s): %s", sources[index], commands[index]);
		hs_compile_and_evaluate(commands[index]);
	}
}

#if !defined(HALO_VITA) && !defined(HALO_RELEASE)
static void main_test_drive(void);
#endif

/* (@h2pause's shot: its name and when, system_milliseconds) */
static char main_test_pause_shot_name[48];
static unsigned long main_test_pause_shot_at;

static void main_test_commands_update(
	void)
{
#if !defined(HALO_VITA) && !defined(HALO_RELEASE)
	if (getenv("HALO_TEST_DRIVE"))
		main_test_drive();
#endif

	static boolean pan_active;
	static boolean flamecam_active;
	static float flamecam[2];
	static boolean ridecam_active;
	static float ridecam[4];
	static long ridecam_player;
	static float pan[7];
	static long pan_start;
	static int parsed = 0;
	static struct { long tick; char command[120]; boolean done; boolean in_level; boolean after_map; boolean by_clock; } commands[4000];
	/* ("C<ms>:" commands: when the last command ran, system_milliseconds) */
	static unsigned long last_ran_ms;
	boolean earlier_pending = FALSE;
	static short command_count;
	/* ("M" commands: the maps loaded when the last one ran) */
	static unsigned long after_map_generation;
	boolean after_map_waiting = FALSE;
	short index;

	/* (@h2pause's shot, by the clock: the game time stopped) */
	if (main_test_pause_shot_name[0])
	{
		unsigned long system_milliseconds(void);

		if ((long)(system_milliseconds() - main_test_pause_shot_at) >= 0)
		{
			csstrncpy(halo_screenshot_name, main_test_pause_shot_name, sizeof(halo_screenshot_name) - 1);
			main_test_pause_shot_name[0] = 0;
		}
	}
	if (!parsed)
	{
		const char *setting = getenv("HALO_TEST_COMMANDS");

		parsed = 1;
		while (setting && *setting && command_count < NUMBEROF(commands))
		{
			const char *end = strchr(setting, ';');
			const char *colon = strchr(setting, ':');
			size_t length;

			if (!end)
				end = setting + strlen(setting);
			if (colon && colon < end)
			{
				/* ("L<tick>:": in a level only, not in the main menu's
				scenario, whose time runs too: a level reached through the
				menus, HALO_TEST_PAD) */
				commands[command_count].in_level = *setting == 'L';
				commands[command_count].after_map = *setting == 'M';
				/* ("C<ms>:": by the clock, ms milliseconds after the command
				before it ran, once every command before it has - a level
				whose game time is stopped (game_speed 0): the native
				texture formats' same-frame screenshots, a setting changed
				between them) */
				commands[command_count].by_clock = *setting == 'C';
				commands[command_count].in_level |= *setting == 'C';
				commands[command_count].tick = atol(setting + (*setting == 'L' || *setting == 'M' || *setting == 'C'));
				length = (size_t)(end - colon - 1);
				if (length >= sizeof(commands[0].command))
					length = sizeof(commands[0].command) - 1;
				memcpy(commands[command_count].command, colon + 1, length);
				commands[command_count].command[length] = 0;
				commands[command_count].done = FALSE;
				command_count++;
			}
			setting = *end ? end + 1 : end;
		}
	}
#ifndef HALO_RELEASE
	main_test_h2run_update();
#endif
#if !defined(HALO_RELEASE) && !defined(HALO_VITA)
	{
		extern void h2_range_update(void);

		h2_range_update();
	}
#endif
	if (!command_count || !game_in_progress())
		return;
	/* ("@autoplayevery N": @autoplay every N ticks of each level from then on,
	level changes too - the level sweeps' sessions, a map change in a row
	each played; first N ticks into each level) */
	if (main_test_autoplay_every > 0 && !main_globals.main_menu_scenario_loaded)
	{
		static unsigned long autoplay_generation = (unsigned long)-1;
		static long autoplay_last;

		if (autoplay_generation != main_test_maps_loaded)
		{
			autoplay_generation = main_test_maps_loaded;
			autoplay_last = 0;
		}
		if (game_time_get() - autoplay_last >= main_test_autoplay_every)
		{
			autoplay_last = game_time_get();
			main_test_autoplay();
		}
	}
	/* (commands the harness itself queued - @autoplay's boss helpers - run as
	if listed: each in a spent slot, else a new one) */
	while (main_test_injected_count > 0)
	{
		short slot = NONE, n;

		main_test_injected_count--;
		for (n = 0; n < command_count && slot == NONE; n++)
		{
			if (commands[n].done && !commands[n].after_map)
				slot = n;
		}
		if (slot == NONE && command_count < NUMBEROF(commands))
			slot = command_count++;
		if (slot == NONE)
			break;
		commands[slot].tick = game_time_get() + main_test_injected[main_test_injected_count].delay;
		strncpy(commands[slot].command, main_test_injected[main_test_injected_count].command, sizeof(commands[slot].command) - 1);
		commands[slot].command[sizeof(commands[slot].command) - 1] = 0;
		commands[slot].done = commands[slot].in_level = commands[slot].after_map = commands[slot].by_clock = FALSE;
	}
#ifndef HALO_RELEASE
	/* (a wait: the list held until it is over, then its later commands moved
	on by how long it took) */
	if (main_test_wait.kind)
	{
		long now = game_time_get();
		boolean over = now >= main_test_wait.until;
		char const *why = over ? "timed out" : NULL;

		if (!over && main_test_wait.kind == 1 && hs_runtime_script_ended_by_name(main_test_wait.what) != 0)
			over = TRUE, why = "script ended";
		else if (!over && main_test_wait.kind == 2 && h2_ai_harness_named(main_test_wait.what, FALSE) <= 0)
			over = TRUE, why = "squads clear";
		else if (!over && main_test_wait.kind == 3 && h2_run_wait_seen)
			over = TRUE, why = "seen";
		if (now < main_test_wait.started)
			over = TRUE, why = "reverted";
		if (!over)
			return;
		platform_log("test command: wait for %s: %s after %ld ticks", main_test_wait.what, why, now - main_test_wait.started);
		h2_run_log("harness", "wait %s: %s after %ld ticks", main_test_wait.what, why, now - main_test_wait.started);
		for (index = 0; index < command_count; index++)
		{
			if (!commands[index].done && !commands[index].after_map && !commands[index].by_clock &&
				commands[index].tick > main_test_wait.started)
				commands[index].tick += now - main_test_wait.started;
		}
		main_test_wait.kind = 0;
		h2_run_wait_text[0] = 0;
	}
#endif
	for (index = 0; index < command_count; index++)
	{
#ifndef HALO_RELEASE
		if (main_test_wait.kind)
			break;
#endif
		/* ("M<tick>:": in turn, each in the next map loaded after the one
		before it ran - a menu or level reached by the one before - once its
		time reaches the tick: map changes in a row, harness map cycles) */
		if (commands[index].after_map && !commands[index].done)
		{
			if (after_map_waiting || main_test_maps_loaded == after_map_generation ||
				game_time_get() < commands[index].tick)
			{
				after_map_waiting = TRUE;
				earlier_pending = TRUE;
				continue;
			}
			after_map_waiting = TRUE;
			after_map_generation = main_test_maps_loaded;
		}
		if (commands[index].by_clock && !commands[index].done)
		{
			unsigned long system_milliseconds(void);

			if (earlier_pending || main_globals.main_menu_scenario_loaded ||
				system_milliseconds() - last_ran_ms < (unsigned long)commands[index].tick)
			{
				earlier_pending = TRUE;
				continue;
			}
		}
		else if (commands[index].done || game_time_get() < commands[index].tick ||
			(commands[index].in_level && main_globals.main_menu_scenario_loaded))
		{
			earlier_pending |= !commands[index].done;
			continue;
		}
		commands[index].done = TRUE;
		{
			unsigned long system_milliseconds(void);

			last_ran_ms = system_milliseconds();
		}
		platform_log("test command at tick %ld: %s", (long)game_time_get(), commands[index].command);
		if (!strcmp(commands[index].command, "@skip"))
			main_skip_cinematic();
		/* (@exit: the game ends there, as debug.exit_after ends it - the
		map fuzzing's runs, triage/mssafe) */
		else if (!strcmp(commands[index].command, "@exit"))
		{
			platform_log("test command: exiting");
			exit(EXIT_SUCCESS);
		}
		else if (!strcmp(commands[index].command, "@quit"))
		{
			game_state_save_to_persistent_storage();
			main_goto_main_menu();
		}
		/* (@menu: back to the main menu, as a network game's end or
		leaving it does, without saving) */
		else if (!strcmp(commands[index].command, "@menu"))
			main_goto_main_menu();
		/* (@error N [nonmodal]: error N's dialog, as the game shows it -
		display_error -, for the message boxes' tests: run_menus_test.sh
		msgboxes) */
		else if (!strncmp(commands[index].command, "@error ", 7))
		{
			int code = atoi(commands[index].command + 7);

			if (code >= 0 && code < NUMBER_OF_ERROR_CODES)
				display_error((short)code, 0, strstr(commands[index].command, "nonmodal") == NULL, FALSE);
		}
		/* (@abort N: the error that offers to end the game, as the saved
		games' checks show it - display_error_abort_to_dashboard, optional) */
		else if (!strncmp(commands[index].command, "@abort ", 7))
		{
			int code = atoi(commands[index].command + 7);

			if (code >= 0 && code < NUMBER_OF_ERROR_CODES)
				display_error_abort_to_dashboard((short)code, TRUE);
		}
		/* (@say title|text, @ask title|text: the platform's message and yes or
		no question, as map sharing and the invites show them; @answer logs
		the question's answer) */
		else if (!strncmp(commands[index].command, "@say ", 5) || !strncmp(commands[index].command, "@ask ", 5))
		{
			void platform_show_message(char const *title, char const *message);
			void platform_ask_question(char const *title, char const *text);
			char title[64];
			char const *bar = strchr(commands[index].command + 5, '|');

			if (bar)
			{
				csstrncpy(title, commands[index].command + 5, MIN((size_t)(bar - commands[index].command - 5), sizeof(title) - 1));
				title[MIN((size_t)(bar - commands[index].command - 5), sizeof(title) - 1)] = 0;
				if (commands[index].command[1] == 's')
					platform_show_message(title, bar + 1);
				else
					platform_ask_question(title, bar + 1);
			}
		}
		else if (!strcmp(commands[index].command, "@answer"))
		{
			int platform_question_answer(void);

			platform_log("test command: the question's answer: %d", platform_question_answer());
		}
		else if (!strncmp(commands[index].command, "@shot ", 6))
			csstrncpy(halo_screenshot_name, commands[index].command + 6, sizeof(halo_screenshot_name) - 1);
		/* (@h2pause: a Halo 2 level's own pause menu opened as its Start
		press does - ui_widget.c; the Vita's tests, which have no scripted
		pad: h2_menu.c) */
		/* ("@shotlater name ms": the frame ms milliseconds later saved as
		name, by the clock - screens whose game time does not run, the
		Vita's tests) */
		else if (!strncmp(commands[index].command, "@shotlater ", 11))
		{
			unsigned long system_milliseconds(void);

			if (sscanf(commands[index].command + 11, "%47s %lu", main_test_pause_shot_name, &main_test_pause_shot_at) == 2)
				main_test_pause_shot_at += system_milliseconds();
			else
				main_test_pause_shot_name[0] = 0;
		}
		else if (!strncmp(commands[index].command, "@h2pause", 8))
		{
			boolean h2_menu_pause_open(void);
			unsigned long system_milliseconds(void);

			platform_log("test command: Halo 2's pause %s", h2_menu_pause_open() ? "opened" : "not opened");
			/* ("@h2pause name ms": the frame ms milliseconds after saved
			as name - a campaign's pause stops the game time the ticks
			count) */
			main_test_pause_shot_name[0] = 0;
			if (sscanf(commands[index].command + 8, "%47s %lu", main_test_pause_shot_name, &main_test_pause_shot_at) == 2)
				main_test_pause_shot_at += system_milliseconds();
			else
				main_test_pause_shot_name[0] = 0;
		}
		else if (!strncmp(commands[index].command, "@shots ", 7))
		{
			long burst_count = 0;

			if (sscanf(commands[index].command + 7, "%47s %ld", halo_screenshot_burst_prefix, &burst_count) == 2)
			{
				halo_screenshot_burst_index = 0;
				halo_screenshot_burst_left = burst_count;
			}
		}
		/* "@break N [x y z]": the structure's breakable surface N broken as a
		blow breaks it (its shards from x y z), the panes' test */
		else if (!strncmp(commands[index].command, "@break ", 7))
		{
			short surface = NONE;
			real_point3d epicenter = { 0.0f, 0.0f, 0.0f };

			sscanf(commands[index].command + 7, "%hd %f %f %f", &surface, &epicenter.x, &epicenter.y, &epicenter.z);
			breakable_surface_port_break(surface, &epicenter);
			platform_log("test command: @break %d", (int)surface);
		}
		else if (!strncmp(commands[index].command, "@pan ", 5))
		{
			pan_active = sscanf(commands[index].command + 5, "%f %f %f %f %f %f %f", &pan[0], &pan[1], &pan[2], &pan[3],
				&pan[4], &pan[5], &pan[6]) == 7;
			pan_start = game_time_get();
		}
		else if (!strncmp(commands[index].command, "@camera ", 8))
			main_test_camera(commands[index].command + 8);
		/* (@decals burst F N, @decals aim N S: decals.c's stress) */
		else if (!strncmp(commands[index].command, "@decals ", 8))
		{
			void decals_stress_burst(long frames, int count);
			void decals_stress_aim(int count, real spread, real_point3d const *point, real_vector3d const *forward);
			long frames = 0;
			int count = 0;
			float spread = 0.0f;

			if (sscanf(commands[index].command + 8, "burst %ld %d", &frames, &count) == 2)
				decals_stress_burst(frames, count);
			else if (sscanf(commands[index].command + 8, "aim %d %f", &count, &spread) == 2)
			{
				struct observer_result const *camera = observer_get_camera(0);

				decals_stress_aim(count, spread, &camera->position, &camera->forward);
			}
		}
		else if (!strncmp(commands[index].command, "@flamecam", 9))
		{
			/* (@flamecam [distance] [angle]: from then on the camera looks at
			the first local player's head from that far (world units) and that
			side (degrees from its facing), for the flaming helmet's
			screenshots: flaming_helmet.c) */
			flamecam[0] = 0.9f;
			flamecam[1] = 0.0f;
			sscanf(commands[index].command + 9, "%f %f", &flamecam[0], &flamecam[1]);
			flamecam_active = TRUE;
		}
		else if (!strcmp(commands[index].command, "@where"))
		{
			/* (@where: every unit's, device's and scenery object's tag and place,
			in the log, for aiming @camera at one) */
			struct object_iterator iterator;
			struct object_datum *object;

			object_iterator_new(&iterator, _object_mask_unit | _object_mask_scenery | _object_mask_device, 0);
			while ((object = object_iterator_next(&iterator)) != NULL)
			{
				platform_log("where %lx %s at %.2f %.2f %.2f", (unsigned long)iterator.index,
					tag_get_name(object->definition_index), object->object.position.x, object->object.position.y,
					object->object.position.z);
				platform_log("where %lx frame %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.4f", (unsigned long)iterator.index,
					object->object.position.x, object->object.position.y, object->object.position.z,
					object->object.forward.i, object->object.forward.j, object->object.forward.k,
					object->object.up.i, object->object.up.j, object->object.up.k, object->object.scale);
				/* (a device: its position and power, the Halo 2 machines' tests) */
				if (TEST_FLAG(_object_mask_device, object->object.type))
					platform_log("where %lx device position %.3f power %.3f, %s, cluster %d, type %d, groups %d/%d, bounds %.2f %.2f %.2f r %.2f", (unsigned long)iterator.index,
						device_get_position(iterator.index), device_get_power(iterator.index),
						TEST_FLAG(object_header_get(iterator.index)->flags, _object_header_active_bit) ? "active" : "inactive",
						(int)object_header_get(iterator.index)->cluster_index, (int)object->object.type,
						(int)((struct device_datum *)object)->device.position_group_index, (int)((struct device_datum *)object)->device.power_group_index,
						object->object.bounding_sphere_center.x, object->object.bounding_sphere_center.y, object->object.bounding_sphere_center.z,
						object->object.bounding_sphere_radius);
			}
		}
		/* (@spawns: the scenario's player starting points, in the log, for
		choosing fixed @camera spots map by map) */
		else if (!strcmp(commands[index].command, "@spawns"))
		{
			struct scenario *spawn_scenario = global_scenario_get();
			long spawn_index;

			for (spawn_index = 0; spawn_index < spawn_scenario->players.count; spawn_index++)
			{
				struct player_starting_location const *spawn = TAG_BLOCK_GET_ELEMENT(
					&spawn_scenario->players, spawn_index, struct player_starting_location);

				platform_log("spawn %ld at %.2f %.2f %.2f facing %.1f", spawn_index, spawn->position.x, spawn->position.y,
					spawn->position.z, RADIANS_TO_DEGREES(spawn->facing));
			}
		}
		/* (@census: how many objects of each type there are, and how many
		of them stand in the loaded BSP - a Halo 2 campaign level's
		placements per BSP, h2_campaign.h) */
		/* (@threads: the running script threads and what each waits on,
		hs_runtime.c: a level's playthrough blockers) */
		else if (!strcmp(commands[index].command, "@threads"))
		{
			void hs_runtime_log_threads(void);

			hs_runtime_log_threads();
		}
		/* "@particles": the live particles counted by tag (particles.c) */
		else if (!strcmp(commands[index].command, "@particles"))
		{
			void halo_particles_census(void);
			void halo_particle_systems_census(void);

			halo_particles_census();
			halo_particle_systems_census();
		}
		else if (!strcmp(commands[index].command, "@census"))
		{
			static char const *const type_names[NUMBER_OF_OBJECT_TYPES] = { "biped", "vehicle", "weapon", "equipment",
				"garbage", "projectile", "scenery", "machine", "control", "light fixture", "placeholder", "sound scenery" };
			long counts[NUMBER_OF_OBJECT_TYPES], in_bsp[NUMBER_OF_OBJECT_TYPES];
			struct object_iterator iterator;
			struct object_datum *object;
			short type;

			csmemset(counts, 0, sizeof(counts));
			csmemset(in_bsp, 0, sizeof(in_bsp));
			object_iterator_new(&iterator, -1, 0);
			while ((object = object_iterator_next(&iterator)) != NULL)
			{
				if (object->object.type < 0 || object->object.type >= NUMBER_OF_OBJECT_TYPES)
					continue;
				counts[object->object.type]++;
				if (!TEST_FLAG(object->object.flags, _object_outside_of_map_bit))
					in_bsp[object->object.type]++;
			}
			for (type = 0; type < NUMBER_OF_OBJECT_TYPES; type++)
			{
				if (counts[type])
					platform_log("census (bsp %d): %s %ld (%ld in the bsp)", (int)global_structure_bsp_index_get(),
						type_names[type], counts[type], in_bsp[type]);
			}
		}
		/* (@vstat: each vehicle's place, speed in world units a second,
		turn rate in degrees a second, uprightness in degrees and body;
		Halo 2's vehicles' handling and damage tests, h2_vehicles.c) */
		else if (!strcmp(commands[index].command, "@vstat") || !strcmp(commands[index].command, "@vstat!"))
		{
			boolean every = commands[index].command[6] == '!';
			struct object_iterator iterator;
			struct object_datum *object;

			object_iterator_new(&iterator, _object_mask_vehicle, 0);
			while ((object = object_iterator_next(&iterator)) != NULL)
			{
				real_vector3d const *v = &object->object.translational_velocity;
				real_vector3d const *w = &object->object.angular_velocity;

				/* (the ones driven, moving, hurt or not upright) */
				if (!every && ((struct unit_datum *)object)->unit.driver_object_index == NONE && magnitude3d(v) < 0.001f && object->object.up.k > 0.95f &&
					object->object.body_vitality >= 1.0f && !TEST_FLAG(object->object.damage_flags, _object_dead_bit))
				{
					continue;
				}
				platform_log("vstat %lx %s at %.2f %.2f %.2f speed %.2f wu/s turn %.1f deg/s up %.1f deg body %.3f of %.0f%s",
					(unsigned long)iterator.index, tag_get_name(object->definition_index), object->object.position.x,
					object->object.position.y, object->object.position.z,
					(double)(30.0f * (real)sqrt(v->i * v->i + v->j * v->j + v->k * v->k)), (double)(30.0f * RADIANS_TO_DEGREES(w->k)),
					(double)RADIANS_TO_DEGREES(acos(PIN(object->object.up.k, -1.0f, 1.0f))), (double)object->object.body_vitality,
					(double)object->object.maximum_body_vitality,
					TEST_FLAG(object->object.damage_flags, _object_dead_bit) ? " (dead)" : "");
				/* (its aim from its forward, degrees: the turrets' limits) */
				{
					struct unit_datum *unit = (struct unit_datum *)object;
					real_vector3d left;
					real_vector3d const *aim = &unit->unit.aiming_vector, *look = &unit->unit.looking_vector;
					real_vector3d const *forward = &object->object.forward, *up = &object->object.up;

					cross_product3d(up, forward, &left);
					platform_log("vstat %lx aim yaw %.1f pitch %.1f, look yaw %.1f pitch %.1f", (unsigned long)iterator.index,
						(double)RADIANS_TO_DEGREES(atan2(dot_product3d(aim, &left), dot_product3d(aim, forward))),
						(double)RADIANS_TO_DEGREES(asin(PIN(dot_product3d(aim, up), -1.0f, 1.0f))),
						(double)RADIANS_TO_DEGREES(atan2(dot_product3d(look, &left), dot_product3d(look, forward))),
						(double)RADIANS_TO_DEGREES(asin(PIN(dot_product3d(look, up), -1.0f, 1.0f))));
				}
				platform_log("vstat %lx functions out %.2f %.2f %.2f %.2f", (unsigned long)iterator.index,
					(double)object->object.outgoing_function_values[0], (double)object->object.outgoing_function_values[1],
					(double)object->object.outgoing_function_values[2], (double)object->object.outgoing_function_values[3]);
			}
		}
		/* (@weapdump: each Halo 2 weapon's fields as this engine holds them -
		triggers, magazines, heat, zoom, melee, projectile and its damage -
		for the weapons audit against Halo 2's) */
		else if (!strcmp(commands[index].command, "@weapdump"))
		{
			void weapons_debug_dump(void);

			weapons_debug_dump();
		}
		/* (@objgo name distance: the first local player's unit stood that far
		from the nearest object whose tag's name has name in it, on the side
		it stands, turned to face it - a switch or control pressed by a held
		action key: 05b's gondola switch) */
		/* (@objput name x y z: the first object whose tag's name has name in it
		moved there, as it stands - a prop put on a pane before it breaks) */
		else if (!strncmp(commands[index].command, "@objput ", 8))
		{
			char name[64];
			real_point3d at;
			struct object_iterator iterator;
			struct object_datum *object;

			if (sscanf(commands[index].command + 8, "%63s %f %f %f", name, &at.x, &at.y, &at.z) == 4)
			{
				object_iterator_new(&iterator, -1, 0);
				while ((object = object_iterator_next(&iterator)) != NULL)
				{
					if (strstr(tag_get_name(object->definition_index), name))
					{
						object_set_position(iterator.index, &at, NULL, NULL);
						platform_log("test command: @objput %08lx %s at %.2f %.2f %.2f", (unsigned long)iterator.index,
							tag_get_name(object->definition_index), at.x, at.y, at.z);
						break;
					}
				}
			}
		}
		/* (@deck name forward left [height]: the first local player's unit
		stood on the top surface of the first object whose tag's name has
		name in it, forward and left world units from its middle along its
		root node's axes (the first of its surfaces a vector down from above
		it meets) - 03b's Scarab's deck; @deckpos name: where the player is in
		that object's root node's space, logged - riding tests) */
		/* (@objlist name: every object whose tag's name has name in it, where
		it is in the world, its parent and its body - 03b's Scarab pilots) */
		else if (!strncmp(commands[index].command, "@objlist ", 9))
		{
			struct object_iterator iterator;
			struct object_datum *object;

			object_iterator_new(&iterator, -1, 0);
			while ((object = object_iterator_next(&iterator)) != NULL)
			{
				real_point3d origin;

				if (!strstr(tag_get_name(object->definition_index), commands[index].command + 9))
					continue;
				object_get_origin(iterator.index, &origin);
				platform_log("test command: @objlist %08lx %s at %.2f %.2f %.2f, parent %08lx, body %.2f%s",
					(unsigned long)iterator.index, tag_get_name(object->definition_index), origin.x, origin.y, origin.z,
					(unsigned long)object->object.parent_object_index, object->object.body_vitality,
					TEST_FLAG(object->object.damage_flags, _object_dead_bit) ? " (dead)" : "");
			}
		}
		/* (@nanscan: every object whose place, bounding sphere or node
		matrices are not numbers, logged - a NaN hunt) */
		else if (!strcmp(commands[index].command, "@nanscan"))
		{
			struct object_iterator iterator;
			struct object_datum *object;
			long bad = 0;

			object_iterator_new(&iterator, -1, 0);
			while ((object = object_iterator_next(&iterator)) != NULL)
			{
				short n, count = (short)(object->object.node_matrices.size / (short)sizeof(real_matrix4x3));
				short first_bad_node = NONE;
				boolean place_bad = !(object->object.position.x == object->object.position.x) ||
					!(object->object.position.z == object->object.position.z) ||
					!(object->object.bounding_sphere_center.x == object->object.bounding_sphere_center.x) ||
					!(object->object.bounding_sphere_radius == object->object.bounding_sphere_radius);

				for (n = 0; n < count && first_bad_node == NONE; n++)
				{
					real_matrix4x3 const *m = object_get_node_matrix(iterator.index, n);

					if (!(m->position.x == m->position.x) || !(m->forward.i == m->forward.i) || !(m->scale == m->scale))
						first_bad_node = n;
				}
				if (place_bad || first_bad_node != NONE)
				{
					bad++;
					platform_log("test command: @nanscan %08lx %s: place %s, node %d bad, parent %08lx", (unsigned long)iterator.index,
						tag_get_name(object->definition_index), place_bad ? "bad" : "ok", (int)first_bad_node,
						(unsigned long)object->object.parent_object_index);
				}
			}
			if (!bad)
				platform_log("test command: @nanscan clean");
		}
		else if (!strncmp(commands[index].command, "@deck", 5))
		{
			void main_test_deck(char const *arguments, boolean go);

			main_test_deck(commands[index].command + (commands[index].command[5] == 'p' ? 8 : 5),
				commands[index].command[5] != 'p');
		}
		else if (!strncmp(commands[index].command, "@objgo ", 7))
		{
			char name[64];
			float distance = 1.0f;
			long player_index = local_player_get_player_index(0);
			struct player_datum *player = player_index != NONE ? player_get(player_index) : NULL;
			long best = NONE;

			if (player && player->unit_index != NONE && sscanf(commands[index].command + 7, "%63s %f", name, &distance) >= 1)
			{
				struct object_iterator iterator;
				struct object_datum *object;
				real best_distance = 1e30f;
				real_point3d origin, at, target;
				real_vector3d to;

				object_get_origin(player->unit_index, &origin);
				object_iterator_new(&iterator, -1, 0);
				while ((object = object_iterator_next(&iterator)) != NULL)
				{
					real d = distance_squared3d(&object->object.position, &origin);

					if (iterator.index != player->unit_index && strstr(tag_get_name(object->definition_index), name) && d < best_distance)
					{
						best = iterator.index;
						best_distance = d;
					}
				}
				if (best != NONE)
				{
					target = object_get(best)->object.position;
					vector_from_points3d(&target, &origin, &to);
					to.k = 0.0f;
					if (normalize3d(&to) <= 0.0f)
						to.i = 1.0f, to.j = 0.0f;
					at.x = target.x + distance * to.i;
					at.y = target.y + distance * to.j;
					at.z = target.z;
					object_set_position(player->unit_index, &at, NULL, NULL);
					player_control_get(0)->desired_angles.yaw = (real)atan2(-to.j, -to.i) < 0.0f ? (real)atan2(-to.j, -to.i) + 2.0f * _pi :
						(real)atan2(-to.j, -to.i);
					player_control_get(0)->desired_angles.pitch = 0.0f;
				}
			}
			platform_log("test command: objgo %s", best != NONE ? tag_get_name(object_get(best)->definition_index) : "(nothing)");
		}
		/* (@vface: the first local player's view turned the way its
		vehicle faces, level - a vehicle steers to the view) */
		else if (!strcmp(commands[index].command, "@vface"))
		{
			long player_index = local_player_get_player_index(0);
			struct player_datum *player = player_index != NONE ? player_get(player_index) : NULL;
			struct object_datum *unit = player && player->unit_index != NONE ? object_try_and_get(player->unit_index) : NULL;
			struct object_datum *vehicle = unit && unit->object.parent_object_index != NONE ?
				object_try_and_get(unit->object.parent_object_index) : NULL;

			if (vehicle)
			{
				real yaw = (real)atan2(vehicle->object.forward.j, vehicle->object.forward.i);

				/* (the player's yaw is 0..2 pi) */
				player_control_get(0)->desired_angles.yaw = yaw < 0.0f ? yaw + 2.0f * _pi : yaw;
				player_control_get(0)->desired_angles.pitch = 0.0f;
			}
			platform_log("test command: vface %s", vehicle ? tag_get_name(vehicle->definition_index) : "(no vehicle)");
		}
		/* (@vroll name degrees [flip]: the vehicle whose tag's name has name in
		it nearest the first local player's unit turned over about its
		forward by that many degrees (and, "flip", flipped back as a player's
		action does) - Halo 2's flips' test) */
		else if (!strncmp(commands[index].command, "@vroll ", 7))
		{
			char name[64];
			float degrees = 0.0f;
			long player_index = local_player_get_player_index(0);
			struct player_datum *player = player_index != NONE ? player_get(player_index) : NULL;
			struct object_datum *unit = player && player->unit_index != NONE ? object_try_and_get(player->unit_index) : NULL;
			long best = NONE;

			if (unit && sscanf(commands[index].command + 7, "%63s %f", name, &degrees) == 2)
			{
				struct object_iterator iterator;
				struct object_datum *object;
				float best_distance = 1e30f;
				real_point3d origin;

				/* (a rider's place: the world's, not its seat's) */
				object_get_origin(player->unit_index, &origin);

				object_iterator_new(&iterator, _object_mask_vehicle, 0);
				while ((object = object_iterator_next(&iterator)) != NULL)
				{
					float distance = distance_squared3d(&object->object.position, &origin);

					if (strstr(tag_get_name(object->definition_index), name) && distance < best_distance)
					{
						best = iterator.index;
						best_distance = distance;
					}
				}
			}
			if (best != NONE)
			{
				struct object_datum *vehicle = object_get(best);
				real_vector3d forward = vehicle->object.forward, up, left;
				real_point3d position = vehicle->object.position;
				real c = (real)cos(DEGREES_TO_RADIANS(degrees)), sn = (real)sin(DEGREES_TO_RADIANS(degrees));

				cross_product3d(&vehicle->object.up, &forward, &left);
				up.i = vehicle->object.up.i * c + left.i * sn;
				up.j = vehicle->object.up.j * c + left.j * sn;
				up.k = vehicle->object.up.k * c + left.k * sn;
				position.z += 0.5f;
				object_set_position(best, &position, &forward, &up);
				vehicle->object.translational_velocity = *global_zero_vector3d;
				vehicle->object.angular_velocity = *global_zero_vector3d;
				vehicle->object.flags &= ~FLAG(_object_at_rest_bit);
			}
			if (best != NONE && strstr(commands[index].command, " flip"))
			{
				extern void vehicle_test_flip(long vehicle_index);

				vehicle_test_flip(best);
			}
			platform_log("test command: vroll %s", best != NONE ? "done" : "(no vehicle)");
		}
		/* (@vtarget name distance [height]: the vehicle whose tag's name has
		name in it nearest the first local player's unit, not its own, put
		distance ahead of where it looks, side on, at rest, and the view
		turned to its middle (height over it) - the vehicles' damage
		tests: a weapon or a vehicle's gun fired at it) */
		else if (!strncmp(commands[index].command, "@vtarget ", 9))
		{
			char name[64];
			float distance = 0.0f, height = 0.0f;
			long player_index = local_player_get_player_index(0);
			struct player_datum *player = player_index != NONE ? player_get(player_index) : NULL;
			struct object_datum *unit = player && player->unit_index != NONE ? object_try_and_get(player->unit_index) : NULL;
			long best = NONE;
			real_point3d origin;

			if (unit && sscanf(commands[index].command + 9, "%63s %f %f", name, &distance, &height) >= 2)
			{
				struct object_iterator iterator;
				struct object_datum *object;
				float best_distance = 1e30f;

				object_get_origin(player->unit_index, &origin);
				object_iterator_new(&iterator, _object_mask_vehicle, 0);
				while ((object = object_iterator_next(&iterator)) != NULL)
				{
					float d = distance_squared3d(&object->object.position, &origin);

					if (iterator.index != unit->object.parent_object_index && strstr(tag_get_name(object->definition_index), name) &&
						!TEST_FLAG(object->object.damage_flags, _object_dead_bit) && d < best_distance)
					{
						best = iterator.index;
						best_distance = d;
					}
				}
			}
			if (best != NONE)
			{
				struct object_datum *vehicle = object_get(best);
				real yaw = player_control_get(0)->desired_angles.yaw;
				real_point3d position;
				real_vector3d forward, up = { 0.0f, 0.0f, 1.0f }, to;

				position.x = origin.x + distance * (real)cos(yaw);
				position.y = origin.y + distance * (real)sin(yaw);
				position.z = origin.z + 0.3f;
				forward.i = -(real)sin(yaw);
				forward.j = (real)cos(yaw);
				forward.k = 0.0f;
				object_set_position(best, &position, &forward, &up);
				vehicle->object.translational_velocity = *global_zero_vector3d;
				vehicle->object.angular_velocity = *global_zero_vector3d;
				/* (the view: from the eye to its middle) */
				{
					real_point3d eye;

					object_get_origin(player->unit_index, &eye);
					eye.z += 0.6f;
					vector_from_points3d(&eye, &vehicle->object.bounding_sphere_center, &to);
					to.k += height;
					player_control_get(0)->desired_angles.pitch = (real)atan2(to.k, sqrt(to.i * to.i + to.j * to.j));
				}
			}
			platform_log("test command: vtarget %s", best != NONE ? tag_get_name(object_get(best)->definition_index) : "(no vehicle)");
		}
		/* (@vplace x y z yaw: the first local player's vehicle put there,
		at rest, facing yaw degrees, and the view turned with it) */
		else if (!strncmp(commands[index].command, "@vplace ", 8))
		{
			long player_index = local_player_get_player_index(0);
			struct player_datum *player = player_index != NONE ? player_get(player_index) : NULL;
			struct object_datum *unit = player && player->unit_index != NONE ? object_try_and_get(player->unit_index) : NULL;
			long vehicle_index = unit ? unit->object.parent_object_index : NONE;
			real_point3d position;
			real_vector3d forward, up = { 0.0f, 0.0f, 1.0f };
			float yaw = 0.0f;

			/* (thrown out of it - a rollover test -: @vspawn's, put right so
			that it can be got into again) */
			if (vehicle_index == NONE && main_test_vehicle != NONE && object_try_and_get(main_test_vehicle))
				vehicle_index = main_test_vehicle;

			if (vehicle_index != NONE && sscanf(commands[index].command + 8, "%f %f %f %f", &position.x, &position.y, &position.z, &yaw) == 4)
			{
				struct object_datum *vehicle = object_get(vehicle_index);

				forward.i = (real)cos(DEGREES_TO_RADIANS(yaw));
				forward.j = (real)sin(DEGREES_TO_RADIANS(yaw));
				forward.k = 0.0f;
				object_set_position(vehicle_index, &position, &forward, &up);
				vehicle->object.translational_velocity = *global_zero_vector3d;
				vehicle->object.angular_velocity = *global_zero_vector3d;
				player_control_get(0)->desired_angles.yaw = DEGREES_TO_RADIANS(yaw);
				player_control_get(0)->desired_angles.pitch = 0.0f;
			}
			platform_log("test command: vplace %s", vehicle_index != NONE ? "done" : "(no vehicle)");
		}
		/* (@seat: each player's unit's vehicle and seat, or on foot, in
		the log: run_seat_race_test.sh sees its unit get in and out) */
		/* (@look, @legs: run_first_person_legs_test.sh) */
		else if (!strncmp(commands[index].command, "@look ", 6))
		{
			float pitch;
			int zoom;
			float yaw;
			int given = sscanf(commands[index].command + 6, "%f %d %f", &pitch, &zoom, &yaw);

			if (given >= 1 && local_player_get_player_index(0) != NONE)
			{
				struct player_control *control = player_control_get(0);

				control->desired_angles.pitch = DEGREES_TO_RADIANS(pitch);
				if (given >= 2)
					control->zoom_level = (short)zoom;
				/* (a third number: the yaw too, degrees, 0 along +x:
				run_field_of_view_test.sh's same spot) */
				if (given >= 3)
					control->desired_angles.yaw = DEGREES_TO_RADIANS(yaw);
			}
		}
		/* (@fov: each player's window's field of view and where its aim
		lands on the screen, field_of_view.c, run_field_of_view_test.sh) */
		else if (!strcmp(commands[index].command, "@fov"))
			main_test_field_of_view();
		else if (!strcmp(commands[index].command, "@legs"))
		{
			unsigned long first_person_legs_drawn_frames(real *set_back_last, real *set_back_most);
			real set_back_last;
			real set_back_most;
			unsigned long frames = first_person_legs_drawn_frames(&set_back_last, &set_back_most);

			platform_log("test command: first-person legs drawn in %lu frames (set back %.3f, at most %.3f)", frames,
				(double)set_back_last, (double)set_back_most);
		}
		/* (@ragdoll boom|kill [count] [range], stats, check: the dead
		bodies' ragdolls, port/linux/game/ragdolls.c and
		run_ragdolls_test.sh) */
		/* (@toss NAME vx vy vz [dx dy dz]: an item or projectile thrown
		from the first player and traced, port/linux/game/h2_item_physics.c) */
		else if (!strncmp(commands[index].command, "@toss ", 6))
		{
			void h2_item_physics_test_command(char const *arguments);

			h2_item_physics_test_command(commands[index].command + 6);
		}
		else if (!strncmp(commands[index].command, "@ragdoll", 8))
		{
			void ragdolls_test_command(char const *arguments);

			ragdolls_test_command(commands[index].command + 8);
		}
		/* (@aim log|face|gyro|pad: the aim assist's counts, the player
		turned to an enemy, the harness's gyro and pad: player_control.c,
		run_gyro_assist_test.sh) */
		else if (!strncmp(commands[index].command, "@aim ", 5))
			player_control_aim_test_command(commands[index].command + 5);
#if !defined(HALO_RELEASE) && !defined(HALO_VITA)
		/* (@mouse dx dy: a motion of the mouse, as SDL reports one, through
		the desktop build's own event path: sdl_platform.c) */
		else if (!strncmp(commands[index].command, "@mouse ", 7))
		{
			void platform_test_mouse_motion(float dx, float dy);
			float dx = 0.f, dy = 0.f;

			sscanf(commands[index].command + 7, "%f %f", &dx, &dy);
			platform_test_mouse_motion(dx, dy);
		}
		/* (@ptr x y, @btn left|middle|right down|up, @wheel n, @winsize w h:
		the mouse's pointer, buttons and wheel at a point of the window and
		the window resized, through the same path: Ark Editor's pointer
		tests) */
		else if (!strncmp(commands[index].command, "@ptr ", 5) || !strncmp(commands[index].command, "@btn ", 5) ||
			!strncmp(commands[index].command, "@wheel ", 7) || !strncmp(commands[index].command, "@winsize ", 9))
		{
			void platform_test_mouse_event(char const *words);

			platform_test_mouse_event(commands[index].command + 1);
		}
		/* (@key name: a key pressed and let go through the same path,
		"Escape", "ctrl+V" ...) */
		else if (!strncmp(commands[index].command, "@key ", 5))
		{
			int platform_test_key(char const *name);

			platform_test_key(commands[index].command + 5);
		}
		/* (@hold NAME MS: a key, mouse button or wheel notch held for MS
		milliseconds - "Mouse Left 300", "G 200" -, the keyboard and mouse's
		bindings: run_pc_controls_test.sh; the desktop's) */
#ifndef HALO_ANDROID
		else if (!strncmp(commands[index].command, "@hold ", 6))
		{
			int platform_test_input_hold(char const *name, int milliseconds);
			char name[64];
			char const *last = strrchr(commands[index].command + 6, ' ');

			if (last)
			{
				snprintf(name, sizeof(name), "%.*s", (int)(last - (commands[index].command + 6)),
					commands[index].command + 6);
				platform_test_input_hold(name, atoi(last + 1));
			}
		}
#endif
#endif
		/* "@out P": player P's unit gets out of its seat as the action
		button has it (a vehicle's riders' tests) */
		else if (!strncmp(commands[index].command, "@out ", 5))
		{
			long player_absolute_index = atol(commands[index].command + 5);
			struct data_iterator iterator;
			struct player_datum *player;

			data_iterator_new(&iterator, player_data);
			while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
			{
				if (DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == player_absolute_index && player->unit_index != NONE)
				{
					platform_log("out: player %ld: %s", player_absolute_index,
						unit_try_and_exit_seat(player->unit_index) ? "getting out" : "cannot get out");
				}
			}
		}
		/* (port, test) "@hideplayer [0]": every player's unit not drawn (0: drawn
		again) - the Halo 2 tag test's (object_hide (player0) 1) before a
		harness's shot (h2_scripts.c's hidden list) */
		else if (!strncmp(commands[index].command, "@hideplayer", 11))
		{
			extern void h2_scripts_object_hide(long object_index, boolean hide);
			struct data_iterator iterator;
			struct player_datum *player;
			boolean hide = strcmp(commands[index].command, "@hideplayer 0") != 0;

			data_iterator_new(&iterator, player_data);
			while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
				h2_scripts_object_hide(player->unit_index, hide);
			platform_log("hideplayer: the players' units %s", hide ? "hidden" : "drawn");
		}
		else if (!strcmp(commands[index].command, "@seat"))
		{
			struct data_iterator iterator;
			struct player_datum *player;

			data_iterator_new(&iterator, player_data);
			while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
			{
				struct object_datum *unit = player->unit_index != NONE ? object_try_and_get(player->unit_index) : NULL;

				if (!unit)
					platform_log("seat: player %ld has no unit", (long)DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index));
				else if (unit->object.parent_object_index == NONE)
					platform_log("seat: player %ld on foot at %.2f %.2f %.2f, action %d object %lx seat %d", (long)DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index),
						unit->object.position.x, unit->object.position.y, unit->object.position.z, (int)player->action_result,
						(unsigned long)player->action_object_index, (int)player->action_seat_index);
				else
				{
					long vehicle_index = unit->object.parent_object_index;
					struct object_datum *vehicle = object_get(vehicle_index);
					struct unit_definition const *definition = (struct unit_definition const *)tag_get('unit', vehicle->definition_index);
					short seat_index = ((struct unit_datum *)unit)->unit.parent_seat_index;
					real_matrix4x3 *frame = object_get_node_matrix(vehicle_index, 0);
					real_matrix4x3 inverse;
					real_point3d local;
					short node, node_count = 3;

					platform_log("seat: player %ld in %lx seat %d", (long)DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index),
						(unsigned long)vehicle_index, (int)seat_index);
					/* (in the vehicle's root node's frame: its seat's marker, the
					unit's origin and its nodes) */
					matrix4x3_inverse(frame, &inverse);
					if (definition && seat_index >= 0 && seat_index < definition->unit.seats.count)
					{
						struct unit_seat *seat = TAG_BLOCK_GET_ELEMENT(&definition->unit.seats, seat_index, struct unit_seat);
						struct object_marker marker;
						short found = object_get_marker_by_name(vehicle_index, seat->marker_name, &marker, 1);

						matrix4x3_transform_point(&inverse, &marker.matrix.position, &local);
						platform_log("seat: seat '%s' marker '%s'%s node %d at %.3f %.3f %.3f (in the vehicle's node 0)", seat->label, seat->marker_name,
							found ? "" : " (not found)", (int)marker.node_index, local.x, local.y, local.z);
					}
					matrix4x3_transform_point(&inverse, &unit->object.position, &local);
					platform_log("seat: unit origin at %.3f %.3f %.3f; seat acceleration %.3f %.3f %.3f (desired %.3f %.3f %.3f), animation flags %lx", local.x, local.y, local.z,
						((struct unit_datum *)unit)->unit.seat_acceleration.i, ((struct unit_datum *)unit)->unit.seat_acceleration.j,
						((struct unit_datum *)unit)->unit.seat_acceleration.k, ((struct unit_datum *)unit)->unit.seat_desired_acceleration.i,
						((struct unit_datum *)unit)->unit.seat_desired_acceleration.j, ((struct unit_datum *)unit)->unit.seat_desired_acceleration.k,
						(unsigned long)((struct unit_datum *)unit)->unit.animation.flags);
					{
						struct unit_animation const *a = &((struct unit_datum *)unit)->unit.animation;

						platform_log("seat: animations: base %d frame %d, action %d frame %d, overlay action %d frame %d, soft ping %d, aiming screen %d, looking screen %d, emotion %d, state %d action %d",
							(int)unit->object.animation.state.index, (int)unit->object.animation.state.frame_index, (int)a->action_animation.index,
							(int)a->action_animation.frame_index, (int)a->overlay_action_animation.index, (int)a->overlay_action_animation.frame_index,
							(int)a->soft_ping_animation.index, (int)a->aiming_screen_index, (int)a->looking_screen_index, (int)a->emotion_index,
							(int)a->state, (int)a->action);
					}
					for (node = 0; node < node_count && node < 4; node++)
					{
						matrix4x3_transform_point(&inverse, &object_get_node_matrix(player->unit_index, node)->position, &local);
						platform_log("seat: unit node %d at %.3f %.3f %.3f", (int)node, local.x, local.y, local.z);
					}
				}
			}
		}
		else if (!strncmp(commands[index].command, "@set ", 5))
		{
			char variable[64], value[64];

			if (sscanf(commands[index].command + 5, "%63s %63s", variable, value) == 2 &&
				!(halo_test_setting_hook && halo_test_setting_hook(variable, value)))
			{
				setenv(variable, value, 1);
				__atomic_add_fetch(&halo_settings_generation, 1, __ATOMIC_RELEASE);
			}
		}
		/* "@h2picture name": the Halo 2 map's lobby picture asked for every
		frame until shown, the game's thread's share timed (h2_map_picture.c) */
		else if (!strncmp(commands[index].command, "@h2picture ", 11))
		{
			void h2_map_picture_test(char const *name);

			h2_map_picture_test(commands[index].command + 11);
		}
		/* (@update: the settings panel's Check for updates pressed,
		port/linux/src/update_notify.c) */
		else if (!strcmp(commands[index].command, "@update"))
		{
			int update_check_request(void);

			update_check_request();
		}
		else if (!strncmp(commands[index].command, "@tv ", 4))
			main_test_trigger_volume(commands[index].command + 4, FALSE);
		else if (!strcmp(commands[index].command, "@autoplay") || !strcmp(commands[index].command, "@next"))
			main_test_autoplay();
#ifndef HALO_RELEASE
		/* (the campaign auto-run harness: "@h2run fast|real [seconds]";
		"@waitscript name [s]", "@waitsquad name [s]", "@waitlog text [s]";
		"@clear name": every squad whose name begins with name killed) */
		else if (!strncmp(commands[index].command, "@h2run ", 7))
		{
			char mode[16] = "";
			long seconds = 0;

			sscanf(commands[index].command + 7, "%15s %ld", mode, &seconds);
			main_h2run_mode = !strcmp(mode, "real") ? 2 : 1;
			main_h2run_limit = seconds * 30;
		}
		else if (!strncmp(commands[index].command, "@waitscript ", 12) || !strncmp(commands[index].command, "@waitsquad ", 11) ||
			!strncmp(commands[index].command, "@waitlog ", 9))
		{
			char const *arguments = strchr(commands[index].command, ' ') + 1;
			char const *last = strrchr(arguments, ' ');
			long seconds = 300;
			size_t length = strlen(arguments);

			/* (a last word that is a number: the seconds) */
			if (last && last[1] && strspn(last + 1, "0123456789") == strlen(last + 1))
			{
				seconds = atol(last + 1);
				length = (size_t)(last - arguments);
			}
			if (length >= sizeof(main_test_wait.what))
				length = sizeof(main_test_wait.what) - 1;
			memcpy(main_test_wait.what, arguments, length);
			main_test_wait.what[length] = 0;
			main_test_wait.kind = commands[index].command[5] == 's' && commands[index].command[6] == 'c' ? 1 :
				commands[index].command[5] == 's' ? 2 : 3;
			main_test_wait.started = game_time_get();
			main_test_wait.until = main_test_wait.started + seconds * 30;
			if (main_test_wait.kind == 3)
			{
				csstrncpy(h2_run_wait_text, main_test_wait.what, sizeof(h2_run_wait_text) - 1);
				h2_run_wait_seen = FALSE;
			}
		}
		else if (!strncmp(commands[index].command, "@clear ", 7))
		{
			short living = h2_ai_harness_named(commands[index].command + 7, FALSE);

			h2_ai_harness_named(commands[index].command + 7, TRUE);
			platform_log("test command: @clear %s: %d living killed", commands[index].command + 7, (int)living);
			h2_run_log("harness", "clear %s: %d living killed", commands[index].command + 7, (int)living);
		}
#endif
		else if (!strncmp(commands[index].command, "@autoplayevery ", 15))
			main_test_autoplay_every = atol(commands[index].command + 15);
		/* "@difficulty N" (0 easy .. 3 legendary): the next level's */
		else if (!strncmp(commands[index].command, "@difficulty ", 12))
			global_difficulty_level = (short)atoi(commands[index].command + 12);
#if !defined(HALO_RELEASE) && !defined(HALO_VITA)
		/* "@range_xxx": the Halo 2 test range (port/linux/game/h2_range.c) */
		else if (!strncmp(commands[index].command, "@range_", 7))
		{
			extern void h2_range_command(char const *text);

			h2_range_command(commands[index].command + 7);
		}
#endif
		else if (!strncmp(commands[index].command, "@aitest ", 8))
		{
			extern void h2_ai_test_command(char const *text);

			h2_ai_test_command(commands[index].command + 8);
		}
		else if (!strcmp(commands[index].command, "@actors"))
		{
			extern void h2_ai_test_actors(void);

			h2_ai_test_actors();
		}
		else if (!strncmp(commands[index].command, "@tvs ", 5))
			main_test_trigger_volume(commands[index].command + 5, TRUE);
		/* "@goto x y z" puts every player's unit there, "@pos" logs where
		they are (the Halo 2 levels' walking tests: h2_level.c) */
		else if (!strncmp(commands[index].command, "@goto ", 6) || !strcmp(commands[index].command, "@pos"))
			main_test_goto(commands[index].command);
		/* "@probe x y z dx dy dz": what a vector from (x y z) along (dx dy
		dz) meets first, the structure or an object (its node) - logged */
		else if (!strncmp(commands[index].command, "@probe ", 7))
		{
			real_point3d point;
			real_vector3d vector;
			struct collision_result collision;

			if (sscanf(commands[index].command + 7, "%f %f %f %f %f %f", &point.x, &point.y, &point.z, &vector.i, &vector.j,
				&vector.k) == 6)
			{
				if (collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit) |
						FLAG(_collision_test_objects_bit) | FLAG(_collision_test_objects_machines_bit) |
						FLAG(_collision_test_objects_scenery_bit) | FLAG(_collision_test_objects_controls_bit), &point, &vector, NONE, &collision))
				{
					platform_log("test command: @probe hit %s %08lx node %d at %.2f %.2f %.2f", collision.type == _collision_result_object ?
						tag_get_name(object_get(collision.object_index)->definition_index) : "the structure",
						(unsigned long)collision.object_index, (int)collision.node_index, collision.point.x, collision.point.y,
						collision.point.z);
				}
				else
					platform_log("test command: @probe hit nothing");
			}
		}
		/* "@machine name position": every machine whose tag's name holds
		name powered and sent to position (0..1) - a Halo 2 level's gate
		opened without its switch (h2_machine_riders.c's tests) */
		else if (!strncmp(commands[index].command, "@machine ", 9))
		{
			char name[64];
			float position = 1.0f;
			struct object_iterator iterator;
			struct object_datum *machine;
			extern boolean device_set_desired_position(long device_index, real position);
			extern void device_set_power(long device_index, real power);

			if (sscanf(commands[index].command + 9, "%63s %f", name, &position) >= 1)
			{
				object_iterator_new(&iterator, _object_mask_machine, 0);
				while ((machine = object_iterator_next(&iterator)) != NULL)
				{
					if (!strstr(tag_get_name(machine->definition_index), name))
						continue;
					if (position < 0.0f)
					{
						/* ("@machine name -1": its nodes logged, not moved) */
						short node;

						for (node = 0; node < (short)(machine->object.node_matrices.size / (short)sizeof(real_matrix4x3)); node++)
						{
							real_matrix4x3 *m = object_get_node_matrix(iterator.index, node);

							platform_log("test command: @machine %08lx node %d at %.2f %.2f %.2f forward %.2f %.2f %.2f up %.2f %.2f %.2f",
								(unsigned long)iterator.index, (int)node, m->position.x, m->position.y, m->position.z,
								m->forward.i, m->forward.j, m->forward.k, m->up.i, m->up.j, m->up.k);
						}
						continue;
					}
					device_set_power(iterator.index, 1.0f);
					platform_log("test command: @machine %s (%08lx) to %.2f: %s", tag_get_name(machine->definition_index),
						(unsigned long)iterator.index, position,
						device_set_desired_position(iterator.index, position) ? "moving" : "refused");
				}
			}
		}
		/* "@device [name]": every device (machine, control) whose tag's name
		holds name logged - its power, position and their groups' values;
		"@face name [player]": player's (none: the first local) unit turned to
		look at the middle of the nearest such control (pressed by
		"@hold E 300" next: the Halo 2 levels' device tests) */
		else if (!strncmp(commands[index].command, "@device", 7) || !strncmp(commands[index].command, "@face ", 6))
		{
			boolean face = commands[index].command[1] == 'f';
			char name[64] = "";
			int player_absolute_index = 0;
			struct object_iterator iterator;
			struct device_datum *device;
			struct player_datum *player = NULL;
			struct data_iterator players;
			long nearest = NONE;
			real nearest_distance = 0.0f;
			real_point3d eye = { 0 };
			extern real device_group_get_value(short group_index);

			player_absolute_index = NONE;
			sscanf(commands[index].command + (face ? 6 : 7), "%63s %d", name, &player_absolute_index);
			data_iterator_new(&players, player_data);
			while ((player = (struct player_datum *)data_iterator_next(&players)) != NULL)
			{
				/* (none named: this machine's first local player) */
				if (player_absolute_index == NONE ? player->local_player_index == 0 :
					DATUM_INDEX_TO_ABSOLUTE_INDEX(players.datum_index) == player_absolute_index)
				{
					break;
				}
			}
			if (player && player->unit_index != NONE)
				unit_get_camera_position(player->unit_index, &eye);
			/* (@face: the controls alone - a switch's machine, Containment's
			and Relic's, shares its control's place and name) */
			object_iterator_new(&iterator, face ? _object_mask_control : _object_mask_device, 0);
			while ((device = object_iterator_next(&iterator)) != NULL)
			{
				real_vector3d d;

				/* (its scenario name and, a machine, its machine flags; the
				name looked for in either) */
				struct scenario *device_scenario = global_scenario_get();
				char const *device_name = device->object.name_index != NONE && device->object.name_index < device_scenario->object_names.count ?
					TAG_BLOCK_GET_ELEMENT(&device_scenario->object_names, device->object.name_index, struct scenario_object_name)->name : "-";

				if (name[0] && !strstr(tag_get_name(device->definition_index), name) && !strstr(device_name, name))
					continue;
				vector_from_points3d(&eye, &device->object.bounding_sphere_center, &d);
				if (!face)
				{

					platform_log("test command: @device %s %08lx %s machine flags %lx type %d at %.2f %.2f %.2f (middle %.2f %.2f %.2f r %.2f): power %.3f (group %d %.3f), position %.3f v %.4f (group %d %.3f), flags %lx, forward %.2f %.2f %.2f",
						tag_get_name(device->definition_index), (unsigned long)iterator.index, device_name,
						device->object.type == _object_type_machine ? (unsigned long)((struct machine_datum *)device)->machine.flags : 0UL,
						(int)device->object.type,
						device->object.position.x, device->object.position.y, device->object.position.z,
						device->object.bounding_sphere_center.x, device->object.bounding_sphere_center.y,
						device->object.bounding_sphere_center.z, device->object.bounding_sphere_radius,
						device->device.power, (int)device->device.power_group_index,
						device->device.power_group_index != NONE ? device_group_get_value(device->device.power_group_index) : -1.0f,
						device->device.position, device->device.position_velocity, (int)device->device.position_group_index,
						device->device.position_group_index != NONE ? device_group_get_value(device->device.position_group_index) : -1.0f,
						(unsigned long)device->device.flags, device->object.forward.i, device->object.forward.j, device->object.forward.k);
				}
				else if (nearest == NONE || magnitude3d(&d) < nearest_distance)
				{
					nearest = iterator.index;
					nearest_distance = magnitude3d(&d);
				}
			}
			if (face && nearest != NONE && player && player->unit_index != NONE)
			{
				real_vector3d d;
				/* (a network client's own player can have no local index here:
				its first local player's control turned) */
				short local = player->local_player_index != NONE ? player->local_player_index : 0;

				vector_from_points3d(&eye, &object_get(nearest)->object.bounding_sphere_center, &d);
				if (local != NONE)
				{
					real yaw = (real)atan2(d.j, d.i);

					/* (0 to 2 pi: valid_euler_angles2d) */
					player_control_get(local)->desired_angles.yaw = yaw < 0.0f ? yaw + 2.0f * (real)M_PI : yaw;
					player_control_get(local)->desired_angles.pitch = (real)atan2(d.k, sqrtf(d.i * d.i + d.j * d.j));
				}
				platform_log("test command: @face %08lx (local player %d) at %.2f m, yaw %.1f pitch %.1f", (unsigned long)nearest, (int)local, nearest_distance,
					RADIANS_TO_DEGREES(atan2(d.j, d.i)), RADIANS_TO_DEGREES(atan2(d.k, sqrtf(d.i * d.i + d.j * d.j))));
			}
		}
		/* network co-op (port/linux/game/network_coop.c): "@vote" is this
		machine's press of skip in a cinematic; "@bsp P K" stands player P
		(its absolute index, -1 every player) in the Kth of the loaded BSP's
		switch trigger volumes; "@kill P" kills player P */
		else if (!strcmp(commands[index].command, "@vote"))
		{
			platform_log("test command: skip pressed (offered %d, skippable %d)", network_coop_skip_offered(),
				cinematic_can_be_skipped());
			if ((cinematic_can_be_skipped() || network_coop_skip_offered()) && !network_coop_vote_skip())
				main_skip_cinematic();
		}
		else if (!strncmp(commands[index].command, "@bsp ", 5))
			main_test_bsp_switch_trigger(commands[index].command + 5);
		else if (!strcmp(commands[index].command, "@bsplist"))
			main_test_bsp_switch_trigger("-2 -1");
		/* "@bspname NAME": a Halo 2 campaign level's switch_bsp_by_name
		(port/linux/game/h2_campaign.c) */
		else if (!strncmp(commands[index].command, "@bspname ", 9))
		{
			boolean h2_campaign_switch_bsp_by_name(char const *name);

			platform_log("test command: switch_bsp_by_name %s: %s", commands[index].command + 9,
				h2_campaign_switch_bsp_by_name(commands[index].command + 9) ? "switched" : "no such bsp");
		}
		/* "@pos P X Y Z [yaw]": player P stands there (facing yaw degrees, a
		local player's view too) */
		else if (!strncmp(commands[index].command, "@pos ", 5))
		{
			long player_absolute_index = NONE;
			real_point3d position;
			float yaw = 0.0f;
			int fields;
			struct data_iterator iterator;
			struct player_datum *player;

			if ((fields = sscanf(commands[index].command + 5, "%ld %f %f %f %f", &player_absolute_index, &position.x, &position.y,
				&position.z, &yaw)) >= 4)
			{
				data_iterator_new(&iterator, player_data);
				while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
				{
					if (DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == player_absolute_index &&
						player->unit_index != NONE)
					{
						if (fields == 5)
						{
							real_vector3d facing;

							facing.i = cosine(DEGREES_TO_RADIANS(yaw));
							facing.j = sine(DEGREES_TO_RADIANS(yaw));
							facing.k = 0.0f;
							object_set_position(player->unit_index, &position, &facing, NULL);
							/* (a parked bot looks the way it is put: from behind or in
							front is then what its facing shows, unit_unsuspecting) */
							unit_get(player->unit_index)->unit.looking_vector = facing;
							if (player->local_player_index != NONE)
								player_control_set_facing(player->local_player_index, &facing);
						}
						else
							object_set_position(player->unit_index, &position, NULL, NULL);
					}
				}
			}
		}
		/* "@orbit P distance yaw pitch [height]": the debug camera on player P's
		unit (a bot's: the local player's own is not drawn while its view
		is first person), distance away at yaw degrees from the way it faces
		(0 in front of it) and pitch degrees up, aimed at its middle - the
		player models' tests (port/linux/game/h2_biped.c) */
		else if (!strncmp(commands[index].command, "@orbit ", 7))
		{
			long player_absolute_index = NONE;
			float distance, yaw, pitch;
			struct data_iterator iterator;
			struct player_datum *player;

			float height = 0.0f;

			/* (a fifth number: the point aimed at that far above its middle -
			the hands, the head) */
			if (sscanf(commands[index].command + 7, "%ld %f %f %f %f", &player_absolute_index, &distance, &yaw, &pitch, &height) >= 4)
			{
				data_iterator_new(&iterator, player_data);
				while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
				{
					if (DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == player_absolute_index &&
						player->unit_index != NONE)
					{
						struct object_datum *object = object_get(player->unit_index);
						real_point3d center = object->object.bounding_sphere_center;
						real facing = (real)atan2(object->object.forward.j, object->object.forward.i) + DEGREES_TO_RADIANS(yaw);
						real up = DEGREES_TO_RADIANS(pitch);
						char text[160];
						real_vector3d offset;
						struct collision_result collision;

						center.z += height;
						/* (pulled in short of the ground or a wall between the unit and the
						camera, so the shot never looks from inside the structure) */
						offset.i = distance * cosine(facing) * cosine(up);
						offset.j = distance * sine(facing) * cosine(up);
						offset.k = distance * sine(up);
						if (collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit),
								&center, &offset, NONE, &collision))
						{
							distance = collision.t * distance - 0.3f;
							if (distance < 0.4f)
								distance = 0.4f;
						}
						snprintf(text, sizeof(text), "%f %f %f %f %f",
							center.x + distance * cosine(facing) * cosine(up), center.y + distance * sine(facing) * cosine(up),
							center.z + distance * sine(up), RADIANS_TO_DEGREES(facing) + 180.0f, -pitch);
						platform_log("orbit: player %ld (%s) at %.2f %.2f %.2f (centre %.2f %.2f %.2f) facing %.0f: camera %s",
							player_absolute_index, player->local_player_index != NONE ? "local" : "not local",
							object->object.position.x, object->object.position.y, object->object.position.z, center.x, center.y,
							center.z, RADIANS_TO_DEGREES(facing) - yaw, text);
						main_test_camera(text);
					}
				}
			}
		}
		/* "@vorbit distance yaw pitch": the debug camera on the vehicle @vspawn
		made last, as @orbit on a unit (yaw from the way it faces, 0 in front):
		an empty vehicle's look (Halo 2's vehicles' lights' tests) */
		/* (not "@vorbit name ...", below: its first word is no number) */
		else if (!strncmp(commands[index].command, "@vorbit ", 8) &&
			((commands[index].command[8] >= '0' && commands[index].command[8] <= '9') || commands[index].command[8] == '-' ||
				commands[index].command[8] == '.'))
		{
			float distance, yaw, pitch;
			struct object_datum *object = main_test_vehicle != NONE ? object_try_and_get(main_test_vehicle) : NULL;

			if (object && sscanf(commands[index].command + 8, "%f %f %f", &distance, &yaw, &pitch) == 3)
			{
				real_point3d center = object->object.bounding_sphere_center;
				real facing = (real)atan2(object->object.forward.j, object->object.forward.i) + DEGREES_TO_RADIANS(yaw);
				real up = DEGREES_TO_RADIANS(pitch);
				char text[160];

				snprintf(text, sizeof(text), "%f %f %f %f %f",
					center.x + distance * cosine(facing) * cosine(up), center.y + distance * sine(facing) * cosine(up),
					center.z + distance * sine(up), RADIANS_TO_DEGREES(facing) + 180.0f, -pitch);
				platform_log("vorbit: vehicle at %.2f %.2f %.2f: camera %s", center.x, center.y, center.z, text);
				main_test_camera(text);
			}
		}
		/* "@ridecam P distance yaw pitch [height]": from then on the debug
		camera follows player P's unit's vehicle (its unit when on foot) each
		frame, distance away at yaw degrees from the way the vehicle faces (0
		in front, 90 its left) and pitch degrees up, aimed that far above the
		unit's middle; "@ridecam off" stops it. "@vlook yaw pitch": the
		first local player looks yaw degrees from the way its vehicle faces
		(0 ahead, 90 left) and pitch degrees up - the riders' aim and look
		overlays' tests (HALO_LOG_SEAT_AIM, units.c) */
		else if (!strncmp(commands[index].command, "@ridecam ", 9))
		{
			ridecam_active = sscanf(commands[index].command + 9, "%ld %f %f %f %f", &ridecam_player, &ridecam[0], &ridecam[1],
				&ridecam[2], &ridecam[3]) >= 4;
			if (ridecam_active && sscanf(commands[index].command + 9, "%*ld %*f %*f %*f %f", &ridecam[3]) != 1)
				ridecam[3] = 0.0f;
			/* ("@ridecam off": the players' own camera back) */
			if (!ridecam_active)
			{
				void director_reinitialize_camera(void);

				director_reinitialize_camera();
			}
		}
		else if (!strncmp(commands[index].command, "@vlook ", 7))
		{
			float yaw = 0.0f, pitch = 0.0f;
			long player_index = local_player_get_player_index(0);
			struct player_datum *player = player_index != NONE ? player_get(player_index) : NULL;

			if (player && player->unit_index != NONE && sscanf(commands[index].command + 7, "%f %f", &yaw, &pitch) >= 1)
			{
				struct object_datum *object = object_get(player->unit_index);
				struct player_control *control = player_control_get(0);
				real facing;

				while (object->object.parent_object_index != NONE)
					object = object_get(object->object.parent_object_index);
				facing = (real)atan2(object->object.forward.j, object->object.forward.i);
				control->desired_angles.yaw = (real)fmod(facing + DEGREES_TO_RADIANS(yaw) + 4.0f * M_PI, 2.0f * M_PI);
				control->desired_angles.pitch = DEGREES_TO_RADIANS(pitch);
				platform_log("test command: vlook %.0f %.0f: the vehicle faces %.1f, the player looks %.1f", yaw, pitch,
					RADIANS_TO_DEGREES(facing), RADIANS_TO_DEGREES(control->desired_angles.yaw));
			}
		}
		/* "@seatgo name seat": the first local player's unit stood at the
		entrance of seat `seat` of the nearest vehicle so named, facing it
		(a seat's action - entering, evicting a friendly rider - tested
		as a player does it: the action button held next) */
		else if (!strncmp(commands[index].command, "@seatgo ", 8) || !strncmp(commands[index].command, "@seatin ", 8))
		{
			/* ("@seatin name seat": the unit put in that seat, as a script's
			unit_enter_vehicle) */
			boolean seat_in = commands[index].command[5] == 'i';
			extern boolean unit_get_seat_entrance_point(long unit_index, long target_unit_index, short seat_index,
				real_point3d *entry_position, real_point3d *exit_position, real_point3d *seat_transform);
			char name[64];
			int seat = 0;
			long player_index = local_player_get_player_index(0);
			struct player_datum *player = player_index != NONE ? player_get(player_index) : NULL;
			long best = NONE;

			if (player && player->unit_index != NONE && sscanf(commands[index].command + 8, "%63s %d", name, &seat) == 2)
			{
				struct object_iterator iterator;
				struct object_datum *object;
				real best_distance = 1e30f;
				real_point3d origin;

				object_get_origin(player->unit_index, &origin);
				object_iterator_new(&iterator, _object_mask_vehicle, 0);
				while ((object = object_iterator_next(&iterator)) != NULL)
				{
					real d = distance_squared3d(&object->object.position, &origin);

					if (strstr(tag_get_name(object->definition_index), name) && d < best_distance)
					{
						best = iterator.index;
						best_distance = d;
					}
				}
			}
			if (best != NONE && seat_in)
			{
				boolean entered = unit_enter_seat(player->unit_index, best, (short)seat);

				platform_log("test command: seatin %08lx seat %d: %s", (unsigned long)best, seat, entered ? "entered" : "not entered");
			}
			else if (best != NONE)
			{
				real_point3d entry, exit_point;

				if (unit_get_seat_entrance_point(player->unit_index, best, (short)seat, &entry, &exit_point, NULL))
				{
					real_vector3d to;

					object_set_position(player->unit_index, &entry, NULL, NULL);
					vector_from_points3d(&entry, &exit_point, &to);
					player_control_get(0)->desired_angles.yaw = (real)atan2(to.j, to.i) < 0.0f ? (real)atan2(to.j, to.i) + 2.0f * _pi :
						(real)atan2(to.j, to.i);
					player_control_get(0)->desired_angles.pitch = 0.0f;
					platform_log("test command: seatgo %08lx seat %d at %.2f %.2f %.2f, occupant %08lx", (unsigned long)best, seat,
						entry.x, entry.y, entry.z, (unsigned long)unit_seat_occupant(best, (short)seat));
				}
			}
		}
		/* "@vspawn name distance": a new vehicle of tag h2\vehicles\<name>
		that far in front of the first local player's unit (a vehicle the
		level places only through its squads: its seats' tests) */
		else if (!strncmp(commands[index].command, "@vspawn ", 8))
		{
			char name[64], path[96];
			float distance = 4.0f;
			long player_index = local_player_get_player_index(0);
			struct player_datum *player = player_index != NONE ? player_get(player_index) : NULL;
			long definition, made = NONE;

			if (player && player->unit_index != NONE && sscanf(commands[index].command + 8, "%63s %f", name, &distance) >= 1)
			{
				struct object_placement_data placement;
				real yaw = player_control_get(0)->desired_angles.yaw;

				snprintf(path, sizeof(path), "h2\\vehicles\\%s", name);
				definition = tag_loaded('vehi', path);
				if (definition != NONE)
				{
					object_placement_data_new(&placement, definition, NONE);
					object_get_origin(player->unit_index, &placement.position);
					placement.position.x += distance * (real)cos(yaw);
					placement.position.y += distance * (real)sin(yaw);
					placement.position.z += 0.5f;
					placement.forward.i = -(real)sin(yaw);
					placement.forward.j = (real)cos(yaw);
					placement.forward.k = 0.0f;
					placement.up.i = placement.up.j = 0.0f;
					placement.up.k = 1.0f;
					made = object_new(&placement);
				}
			}
			main_test_vehicle = made;
			platform_log("test command: vspawn %s: %08lx", name, (unsigned long)made);
		}
		/* "@vspawnat name x y z yaw": the same at a place of the level, facing yaw degrees */
		else if (!strncmp(commands[index].command, "@vspawnat ", 10))
		{
			char name[64], path[96];
			float x, y, z, yaw;
			long definition, made = NONE;

			if (sscanf(commands[index].command + 10, "%63s %f %f %f %f", name, &x, &y, &z, &yaw) == 5)
			{
				snprintf(path, sizeof(path), "h2\\vehicles\\%s", name);
				definition = tag_loaded('vehi', path);
				if (definition != NONE)
				{
					struct object_placement_data placement;

					object_placement_data_new(&placement, definition, NONE);
					placement.position.x = x;
					placement.position.y = y;
					placement.position.z = z;
					placement.forward.i = (real)cos(DEGREES_TO_RADIANS(yaw));
					placement.forward.j = (real)sin(DEGREES_TO_RADIANS(yaw));
					placement.forward.k = 0.0f;
					placement.up.i = placement.up.j = 0.0f;
					placement.up.k = 1.0f;
					made = object_new(&placement);
				}
			}
			main_test_vehicle = made;
			platform_log("test command: vspawnat %s: %08lx", name, (unsigned long)made);
		}
		/* "@vvel forward left up": the vehicle @vspawn(at) made last given that
		velocity in its own axes, world units a second, as Halo 2's
		object_set_velocity does (the H2EK reference's crash tests) */
		else if (!strncmp(commands[index].command, "@vvel ", 6))
		{
			float f = 0.0f, l = 0.0f, u = 0.0f;
			struct object_datum *object = main_test_vehicle != NONE ? object_try_and_get(main_test_vehicle) : NULL;

			if (object && sscanf(commands[index].command + 6, "%f %f %f", &f, &l, &u) >= 1)
			{
				real_vector3d left;

				cross_product3d(&object->object.up, &object->object.forward, &left);
				f /= (float)TICKS_PER_SECOND, l /= (float)TICKS_PER_SECOND, u /= (float)TICKS_PER_SECOND;
				object->object.translational_velocity.i = f * object->object.forward.i + l * left.i + u * object->object.up.i;
				object->object.translational_velocity.j = f * object->object.forward.j + l * left.j + u * object->object.up.j;
				object->object.translational_velocity.k = f * object->object.forward.k + l * left.k + u * object->object.up.k;
				object->object.flags &= ~FLAG(_object_at_rest_bit);
				platform_log("test command: vvel %08lx: %.2f %.2f %.2f wu/s at %.2f %.2f %.2f, body %.3f", (unsigned long)main_test_vehicle,
					(double)(object->object.translational_velocity.i * TICKS_PER_SECOND), (double)(object->object.translational_velocity.j * TICKS_PER_SECOND),
					(double)(object->object.translational_velocity.k * TICKS_PER_SECOND), (double)object->object.position.x,
					(double)object->object.position.y, (double)object->object.position.z, (double)object->object.body_vitality);
			}
		}
		/* "@vgone": the vehicle @vspawn(at) made last deleted (the next
		test's place left clear) */
		else if (!strcmp(commands[index].command, "@vgone"))
		{
			if (main_test_vehicle != NONE && object_try_and_get(main_test_vehicle))
				object_delete(main_test_vehicle);
			platform_log("test command: vgone %08lx", (unsigned long)main_test_vehicle);
			main_test_vehicle = NONE;
		}
		/* "@allyfront distance": the nearest friendly AI biped on foot stood
		that far in front of the first local player's unit, facing it, and
		what each holds logged (Halo 2's "take ally's weapon" tests) */
		else if (!strncmp(commands[index].command, "@allyfront ", 11))
		{
			float distance = (float)atof(commands[index].command + 11);
			long player_index = local_player_get_player_index(0);
			struct player_datum *player = player_index != NONE ? player_get(player_index) : NULL;
			struct object_datum *unit = player && player->unit_index != NONE ? object_try_and_get(player->unit_index) : NULL;
			long best = NONE;

			if (unit)
			{
				struct object_iterator iterator;
				struct object_datum *object;
				real best_distance = 1e30f;

				object_iterator_new(&iterator, _object_mask_biped, 0);
				while ((object = object_iterator_next(&iterator)) != NULL)
				{
					struct unit_datum *ally = (struct unit_datum *)object;
					real d = distance_squared3d(&object->object.position, &unit->object.position);

					if (iterator.index != player->unit_index && ally->unit.actor_index != NONE && ally->unit.player_index == NONE &&
						object->object.parent_object_index == NONE && !TEST_FLAG(object->object.damage_flags, _object_dead_bit) &&
						!game_team_is_enemy(unit->object.owner_team_index, object->object.owner_team_index) && d < best_distance)
					{
						best = iterator.index;
						best_distance = d;
					}
				}
			}
			if (best != NONE)
			{
				struct unit_datum *ally = unit_get(best);
				struct unit_datum *me = unit_get(player->unit_index);
				real yaw = player_control_get(0)->desired_angles.yaw;
				real_point3d position = unit->object.position;
				real_vector3d forward, up = { 0.0f, 0.0f, 1.0f };

				position.x += distance * (real)cos(yaw);
				position.y += distance * (real)sin(yaw);
				forward.i = -(real)cos(yaw);
				forward.j = -(real)sin(yaw);
				forward.k = 0.0f;
				object_set_position(best, &position, &forward, &up);
				player_control_get(0)->desired_angles.pitch = 0.0f;
				platform_log("test command: allyfront %08lx %s holding %s; the player holding %s", (unsigned long)best,
					tag_get_name(ally->definition_index),
					ally->unit.current_weapon_index >= 0 && ally->unit.weapon_object_indices[ally->unit.current_weapon_index] != NONE ?
					tag_get_name(object_get(ally->unit.weapon_object_indices[ally->unit.current_weapon_index])->definition_index) : "nothing",
					me->unit.current_weapon_index >= 0 && me->unit.weapon_object_indices[me->unit.current_weapon_index] != NONE ?
					tag_get_name(object_get(me->unit.weapon_object_indices[me->unit.current_weapon_index])->definition_index) : "nothing");
			}
			else
				platform_log("test command: allyfront: no ally");
		}
		/* "@vray name": the first vehicle so named's collision footprint
		(rays down onto it, h2_vehicle_damage.c) */
		else if (!strncmp(commands[index].command, "@vray ", 6))
		{
			extern void h2_vehicle_damage_test_rays(char const *name);

			h2_vehicle_damage_test_rays(commands[index].command + 6);
		}
		/* "@vdrop name projectile forward left height [k]": a projectile made
		at that place in the k-th vehicle's frame, falling straight down onto
		it (h2_vehicle_damage.c: the vehicles' parts' hits) */
		else if (!strncmp(commands[index].command, "@vdrop ", 7))
		{
			extern void h2_vehicle_damage_test_drop(char const *name, char const *projectile_name, real forward, real left, real height, long nth);
			char name[64], projectile_name[64];
			float forward, left, height;
			long nth = 0;

			if (sscanf(commands[index].command + 7, "%63s %63s %f %f %f %ld", name, projectile_name, &forward, &left, &height, &nth) >= 5)
				h2_vehicle_damage_test_drop(name, projectile_name, forward, left, height, nth);
		}
		/* "@vorbit name distance yaw pitch [k]": the debug camera on the k-th
		(0 the first) vehicle whose tag's name has name in it, as @orbit puts
		it on a player's unit (the vehicles' damage states' pictures) */
		else if (!strncmp(commands[index].command, "@vorbit ", 8))
		{
			char name[64];
			float distance, yaw, pitch;
			long which = 0, seen = 0;
			struct object_iterator iterator;
			struct object_datum *object;

			if (sscanf(commands[index].command + 8, "%63s %f %f %f %ld", name, &distance, &yaw, &pitch, &which) >= 4)
			{
				/* (a device too: 03b's Scarab) */
				object_iterator_new(&iterator, _object_mask_vehicle | _object_mask_device, 0);
				while ((object = object_iterator_next(&iterator)) != NULL)
				{
					if (!strstr(tag_get_name(object->definition_index), name) || seen++ != which)
						continue;
					{
						real_point3d center = object->object.bounding_sphere_center;
						real facing = (real)atan2(object->object.forward.j, object->object.forward.i) + DEGREES_TO_RADIANS(yaw);
						real up = DEGREES_TO_RADIANS(pitch);
						char text[160];

						snprintf(text, sizeof(text), "%f %f %f %f %f",
							center.x + distance * cosine(facing) * cosine(up), center.y + distance * sine(facing) * cosine(up),
							center.z + distance * sine(up), RADIANS_TO_DEGREES(facing) + 180.0f, -pitch);
						platform_log("vorbit: %s %08lx at %.2f %.2f %.2f body %.3f%s: camera %s", tag_get_name(object->definition_index),
							(unsigned long)iterator.index, center.x, center.y, center.z, object->object.body_vitality,
							TEST_FLAG(object->object.damage_flags, _object_dead_bit) ? " (dead)" : "", text);
						main_test_camera(text);
					}
					break;
				}
			}
		}
		/* "@biped name [distance [side [height]]]": one of Halo 2's bipeds
		made of the level's (h2_biped.c: tag h2\\characters\\<name>_mp\\<name>_mp)
		made there in front of the first player's unit, facing it, AI-less (a
		character to look at, hurt and kill: Halo 2's characters' tests);
		"@bipedhurt N damage": each biped not a player's hit N times by the
		first damage effect so named, its vitality and death logged */
		else if (!strncmp(commands[index].command, "@biped ", 7))
		{
			char name[48], tag_name[128];
			float distance = 3.0f, side = 0.0f, height = 0.0f, bearing = 1000.0f;
			long definition, viewer_unit = NONE;
			struct data_iterator iterator;
			struct player_datum *player;

			name[0] = '\0';
			sscanf(commands[index].command + 7, "%47s %f %f %f %f", name, &distance, &side, &height, &bearing);
			snprintf(tag_name, sizeof(tag_name), "h2\\characters\\%s_mp\\%s_mp", name, name);
			definition = tag_loaded('bipd', tag_name);
			/* (a name with a backslash a biped tag's own name: a campaign
			level's, objects\characters\elite\elite) */
			if (strchr(name, '\\'))
			{
				snprintf(tag_name, sizeof(tag_name), "%s", name);
				definition = tag_loaded('bipd', tag_name);
			}
			data_iterator_new(&iterator, player_data);
			while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL && viewer_unit == NONE)
				viewer_unit = player->unit_index;
			if (definition != NONE && viewer_unit != NONE)
			{
				struct object_placement_data data;
				struct object_datum *viewer = object_get(viewer_unit);
				long made;

				real_vector3d forward = viewer->object.forward;
				int turn;

				object_placement_data_new(&data, definition, NONE);
				/* (the first of eight ways around the unit, from its facing,
				whose place is in the map: not in a wall) */
				for (turn = 0; turn < 8; turn++)
				{
					real angle = bearing != 1000.0f ? DEGREES_TO_RADIANS(bearing) :
						(real)atan2(viewer->object.forward.j, viewer->object.forward.i) + (real)turn * 0.785398f;

					forward.i = cosine(angle);
					forward.j = sine(angle);
					data.position = viewer->object.position;
					data.position.x += distance * forward.i - side * forward.j;
					data.position.y += distance * forward.j + side * forward.i;
					data.position.z += height;
					if (scenario_leaf_index_from_point(&data.position) != NONE)
						break;
				}
				data.forward.i = -forward.i;
				data.forward.j = -forward.j;
				data.forward.k = 0.0f;
				normalize3d(&data.forward);
				made = object_new(&data);
				main_test_biped = made;
				/* (HALO_TEST_BIPED_TEAM=N: its team that one - an enemy of
				the player in a campaign level, 3 the Covenant: the lunge's
				and the aim assist's tests) */
				if (made != NONE && getenv("HALO_TEST_BIPED_TEAM"))
					object_get(made)->object.owner_team_index = (short)atoi(getenv("HALO_TEST_BIPED_TEAM"));
				platform_log("test command: biped %s made %08lx at %.2f %.2f %.2f (body %.1f shield %.1f)", tag_name, (unsigned long)made,
					data.position.x, data.position.y, data.position.z, made != NONE ? object_get(made)->object.maximum_body_vitality : 0.0f,
					made != NONE ? object_get(made)->object.maximum_shield_vitality : 0.0f);
			}
			else
				platform_log("test command: biped %s: %s", tag_name, definition == NONE ? "not in the level" : "no player");
		}
		/* "@bipedcam distance yaw pitch [height]": the debug camera on the
		last biped @biped made, as @orbit (yaw 0 in front of it) */
		else if (!strncmp(commands[index].command, "@bipedcam ", 10))
		{
			float distance, yaw, pitch, height = 0.0f;

			if (sscanf(commands[index].command + 10, "%f %f %f %f", &distance, &yaw, &pitch, &height) >= 3 && main_test_biped != NONE &&
				object_try_and_get_and_verify_type(main_test_biped, _object_mask_biped))
			{
				struct object_datum *object = object_get(main_test_biped);
				real_point3d center = object->object.bounding_sphere_center;
				real facing = (real)atan2(object->object.forward.j, object->object.forward.i) + DEGREES_TO_RADIANS(yaw);
				real up = DEGREES_TO_RADIANS(pitch);
				char text[160];

				center.z += height;
				snprintf(text, sizeof(text), "%f %f %f %f %f",
					center.x + distance * cosine(facing) * cosine(up), center.y + distance * sine(facing) * cosine(up),
					center.z + distance * sine(up), RADIANS_TO_DEGREES(facing) + 180.0f, -pitch);
				platform_log("test command: bipedcam: biped at %.2f %.2f %.2f (centre %.2f %.2f %.2f, %s), camera %s", object->object.position.x,
					object->object.position.y, object->object.position.z, center.x, center.y, center.z,
					TEST_FLAG(object->object.flags, _object_outside_of_map_bit) ? "outside the map" : "in the map", text);
				main_test_camera(text);
			}
			else
				platform_log("test command: bipedcam: no biped");
		}
		/* "@bipedfind text": @bipedcam's biped the first whose tag's name has
		text in it (one the level or its scripts made) */
		else if (!strncmp(commands[index].command, "@bipedfind ", 11))
		{
			struct object_iterator iterator;
			struct object_datum *object;

			main_test_biped = NONE;
			object_iterator_new(&iterator, FLAG(_object_type_biped), 0);
			while ((object = (struct object_datum *)object_iterator_next(&iterator)) != NULL && main_test_biped == NONE)
			{
				if (strstr(tag_get_name(object->definition_index), commands[index].command + 11))
					main_test_biped = iterator.index;
			}
			platform_log("test command: bipedfind %s: %08lx", commands[index].command + 11, (unsigned long)main_test_biped);
		}
		/* "@bipedsay sound[#permutation]": @bipedcam's biped's face says the
		Halo 2 line (its lip-sync, h2_cinematics.c; not its sound) */
		else if (!strncmp(commands[index].command, "@bipedsay ", 10))
		{
			extern boolean h2_cinematics_face_start(long object_index, char const *sound_name);

			platform_log("test command: bipedsay %s: %s", commands[index].command + 10,
				main_test_biped != NONE && h2_cinematics_face_start(main_test_biped, commands[index].command + 10) ? "its face moves" : "no face");
		}
		/* "@bipedvariant name": @bipedcam's biped shows its model's variant so
		named (h2_ai.c) */
		else if (!strncmp(commands[index].command, "@bipedvariant ", 14))
		{
			extern boolean h2_ai_object_variant_named(long object_index, char const *name);

			platform_log("test command: bipedvariant %s: %s", commands[index].command + 14,
				h2_ai_object_variant_named(main_test_biped, commands[index].command + 14) ? "shown" : "no such variant");
		}
		/* "@bipedregion name": @bipedcam's biped's damage region of that name
		destroyed, as its damage would (its "~damaged" permutation shown) */
		else if (!strncmp(commands[index].command, "@bipedregion ", 13))
		{
			extern void object_destroy_region_test(long object_index, short region_index);
			struct object_datum *object = main_test_biped != NONE ? object_try_and_get(main_test_biped) : NULL;
			long collision = object ? object_definition_get(object->definition_index)->object.collision_model.index : NONE;
			short r, found = NONE;

			if (collision != NONE)
			{
				struct collision_model *model = collision_model_definition_get(collision);

				for (r = 0; r < MIN(model->resistance.regions.count, MAXIMUM_REGIONS_PER_OBJECT) && found == NONE; r++)
				{
					if (!strcmp((char const *)model->resistance.regions.address + 0x54 * r, commands[index].command + 13))
						found = r;
				}
			}
			if (found != NONE)
				object_destroy_region_test(main_test_biped, found);
			platform_log("test command: bipedregion %s: %s", commands[index].command + 13, found != NONE ? "destroyed" : "no such region");
		}
		/* "@bipedgone": the last biped @biped made deleted */
		else if (!strcmp(commands[index].command, "@bipedgone"))
		{
			if (main_test_biped != NONE && object_try_and_get_and_verify_type(main_test_biped, _object_mask_biped))
				object_delete(main_test_biped);
			main_test_biped = NONE;
		}
		else if (!strncmp(commands[index].command, "@bipedhurt ", 11))
		{
			extern void hs_damage_object(long damage_effect_index, long object_index);
			long times = 0, definition_index = NONE, tag_index;
			char name[64];
			struct tag_iterator tags;
			struct object_iterator iterator;
			struct object_datum *object;

			name[0] = '\0';
			if (sscanf(commands[index].command + 11, "%ld %63[^;]", &times, name) == 2)
			{
				tag_iterator_new(&tags, 'jpt!');
				while ((tag_index = tag_iterator_next(&tags)) != NONE && definition_index == NONE)
				{
					if (strstr(tag_get_name(tag_index), name))
						definition_index = tag_index;
				}
			}
			if (definition_index == NONE)
			{
				long logged = 0;

				tag_iterator_new(&tags, 'jpt!');
				while ((tag_index = tag_iterator_next(&tags)) != NONE && logged++ < 400)
					platform_log("test command: bipedhurt: no %s; there is %s", name, tag_get_name(tag_index));
			}
			object_iterator_new(&iterator, FLAG(_object_type_biped), 0);
			while (definition_index != NONE && (object = (struct object_datum *)object_iterator_next(&iterator)) != NULL)
			{
				long k;
				real body, shield;

				if (((struct unit_datum *)object)->unit.player_index != NONE)
					continue;
				body = object->object.body_vitality;
				shield = object->object.shield_vitality;
				for (k = 0; k < times; k++)
					hs_damage_object(definition_index, iterator.index);
				platform_log("test command: biped %s hit %ld x %s: body %.3f -> %.3f (of %.1f) shield %.3f -> %.3f (of %.1f)%s",
					tag_get_name(object->definition_index), times, tag_get_name(definition_index), body, object->object.body_vitality,
					object->object.maximum_body_vitality, shield, object->object.shield_vitality, object->object.maximum_shield_vitality,
					TEST_FLAG(object->object.damage_flags, _object_dead_bit) ? " (dead)" : "");
			}
		}
		/* "@front P Q distance [side [height]]": player Q's unit stands
		distance in front of player P's (side to its left, height above),
		turned to face it - a model to look at in P's own view (the player
		models' tests) */
		else if (!strncmp(commands[index].command, "@front ", 7))
		{
			long viewer = NONE, subject = NONE;
			float distance, side = 0.0f, height = 0.0f;
			struct data_iterator iterator;
			struct player_datum *player;
			long viewer_unit = NONE, subject_unit = NONE;

			if (sscanf(commands[index].command + 7, "%ld %ld %f %f %f", &viewer, &subject, &distance, &side, &height) >= 3)
			{
				data_iterator_new(&iterator, player_data);
				while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
				{
					if (DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == viewer)
						viewer_unit = player->unit_index;
					if (DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == subject)
						subject_unit = player->unit_index;
				}
				/* (a viewer riding: its vehicle's place and facing) */
				while (viewer_unit != NONE && object_get(viewer_unit)->object.parent_object_index != NONE)
					viewer_unit = object_get(viewer_unit)->object.parent_object_index;
				if (viewer_unit != NONE && subject_unit != NONE)
				{
					struct object_datum *object = object_get(viewer_unit);
					real_point3d position = object->object.position;
					real_vector3d forward = object->object.forward, facing;

					position.x += distance * forward.i - side * forward.j;
					position.y += distance * forward.j + side * forward.i;
					position.z += height;
					facing.i = -forward.i;
					facing.j = -forward.j;
					facing.k = 0.0f;
					normalize3d(&facing);
					object_set_position(subject_unit, &position, &facing, NULL);
				}
			}
		}
		/* "@anim P name [frame]": player P's unit plays its own graph's
		animation of that name (as custom_animation does; at that frame,
		held, given one) - the player models' tests */
		else if (!strncmp(commands[index].command, "@anim ", 6))
		{
			long player_absolute_index = NONE;
			char name[64];
			int frame = -1;
			struct data_iterator iterator;
			struct player_datum *player;

			if (sscanf(commands[index].command + 6, "%ld %63s %d", &player_absolute_index, name, &frame) >= 2)
			{
				char *plus;

				/* (Halo CE's names have spaces: "stand+rifle+idle") */
				for (plus = strchr(name, '+'); plus; plus = strchr(plus, '+'))
					*plus = ' ';
				data_iterator_new(&iterator, player_data);
				while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
				{
					if (DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == player_absolute_index &&
						player->unit_index != NONE)
					{
						struct object_datum *object = object_get(player->unit_index);
						long graph = object_definition_get(object->definition_index)->object.animation_graph.index;
						boolean played = frame >= 0 ?
							unit_custom_animation_at_frame(player->unit_index, graph, name, FALSE, (short)frame) :
							unit_start_user_animation(player->unit_index, graph, name, FALSE);

						platform_log("anim: player %ld plays '%s'%s", player_absolute_index, name, played ? "" : ": not found");
					}
				}
			}
		}
		/* "@stand P name seat": player P's unit stood at the entrance of seat
		`seat` of the nearest vehicle so named with someone in that seat (a
		networked boarding test: each machine stands the joining player
		there, whose own machine then holds the action button: "@hold 1") */
		else if (!strncmp(commands[index].command, "@stand ", 7))
		{
			long player_absolute_index = NONE;
			char name[64];
			int seat = 0;
			struct data_iterator players;
			struct player_datum *player;

			name[0] = '\0';
			if (sscanf(commands[index].command + 7, "%ld %63s %d", &player_absolute_index, name, &seat) == 3)
			{
				data_iterator_new(&players, player_data);
				while ((player = (struct player_datum *)data_iterator_next(&players)) != NULL)
				{
					struct object_datum *unit;
					struct object_iterator iterator;
					struct object_datum *object;
					long best = NONE;
					float best_distance = 1e30f;
					real_point3d entrance, seat_point;

					if (DATUM_INDEX_TO_ABSOLUTE_INDEX(players.datum_index) != player_absolute_index ||
						player->unit_index == NONE || !(unit = object_try_and_get(player->unit_index)) ||
						unit->object.parent_object_index != NONE)
					{
						continue;
					}
					object_iterator_new(&iterator, _object_mask_vehicle, 0);
					while ((object = object_iterator_next(&iterator)) != NULL)
					{
						float distance = (float)DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.index);

						/* (a boarding seat: the seat it boards taken) */
						if (unit_seat_occupant(iterator.index, unit_seat_boarding_target(iterator.index, (short)seat) != NONE ?
							unit_seat_boarding_target(iterator.index, (short)seat) : (short)seat) == NONE)
						{
							distance += 1e6f;
						}
						if (strstr(tag_get_name(object->definition_index), name) && distance < best_distance)
						{
							best = iterator.index;
							best_distance = distance;
						}
					}
					if (best != NONE && unit_get_seat_entrance_point(player->unit_index, best, (short)seat, &entrance, &seat_point, NULL))
					{
						/* (a little further out than the entrance, level: not into
						the vehicle's side, which knocked it away) */
						struct object_datum *vehicle = object_get(best);
						real dx = entrance.x - vehicle->object.position.x, dy = entrance.y - vehicle->object.position.y;
						real length = (real)sqrt(dx * dx + dy * dy);

						if (length > 0.01f)
						{
							entrance.x += dx / length * 0.25f;
							entrance.y += dy / length * 0.25f;
						}
						entrance.z += 0.05f;
						object_set_position(player->unit_index, &entrance, NULL, NULL);
						platform_log("stand: player %ld at seat %d's entrance of %lx", player_absolute_index, seat, (unsigned long)best);
					}
					else
						platform_log("stand: player %ld: no %s seat %d", player_absolute_index, name, seat);
				}
			}
		}
		/* "@hold 1|0": the scripted player holds the action button (still), or
		lets go (port/linux/src/xinput_sdl.c) */
		else if (!strncmp(commands[index].command, "@hold ", 6))
		{
			extern void test_input_hold_action(int hold) __attribute__((weak));

			if (test_input_hold_action)
				test_input_hold_action(atoi(commands[index].command + 6));
			platform_log("hold: action %s", atoi(commands[index].command + 6) ? "held" : "let go");
		}
		/* "@board P name seat": player P's unit stood at the entrance of seat
		`seat` of the nearest vehicle whose tag's name has `name` in it, and
		its action's seat search made there (unit_find_nearby_seat): an
		enemy's seat is boarded (Halo 2's boarding: units.c) as players.c's
		evict action does */
		else if (!strncmp(commands[index].command, "@board ", 7))
		{
			long player_absolute_index = NONE;
			char name[64];
			int seat = 0;
			struct data_iterator players;
			struct player_datum *player;

			name[0] = '\0';
			if (sscanf(commands[index].command + 7, "%ld %63s %d", &player_absolute_index, name, &seat) == 3)
			{
				data_iterator_new(&players, player_data);
				while ((player = (struct player_datum *)data_iterator_next(&players)) != NULL)
				{
					struct object_datum *unit;
					struct object_iterator iterator;
					struct object_datum *object;
					long best = NONE;
					float best_distance = 1e30f;
					real_point3d entrance, seat_point;
					short found = NONE, state;

					if (DATUM_INDEX_TO_ABSOLUTE_INDEX(players.datum_index) != player_absolute_index ||
						player->unit_index == NONE || !(unit = object_try_and_get(player->unit_index)) ||
						unit->object.parent_object_index != NONE)
					{
						continue;
					}
					object_iterator_new(&iterator, _object_mask_vehicle, 0);
					while ((object = object_iterator_next(&iterator)) != NULL)
					{
						float dx = object->object.position.x - unit->object.position.x;
						float dy = object->object.position.y - unit->object.position.y;
						float dz = object->object.position.z - unit->object.position.z;
						float distance = dx * dx + dy * dy + dz * dz;

						/* (one with someone in that seat first: the rider boarded) */
						/* (a boarding seat: the seat it boards taken) */
						if (unit_seat_occupant(iterator.index, unit_seat_boarding_target(iterator.index, (short)seat) != NONE ?
							unit_seat_boarding_target(iterator.index, (short)seat) : (short)seat) == NONE)
						{
							distance += 1e6f;
						}
						if (strstr(tag_get_name(object->definition_index), name) && distance < best_distance)
						{
							best = iterator.index;
							best_distance = distance;
						}
					}
					if (best == NONE || !unit_get_seat_entrance_point(player->unit_index, best, (short)seat, &entrance, &seat_point, NULL))
					{
						platform_log("board: player %ld: no %s seat %d", player_absolute_index, name, seat);
						continue;
					}
					/* (a little outside the entrance: not into the vehicle) */
					{
						struct object_datum *vehicle = object_get(best);
						real dx = entrance.x - vehicle->object.position.x, dy = entrance.y - vehicle->object.position.y;
						real length = (real)sqrt(dx * dx + dy * dy);

						if (length > 0.01f)
						{
							entrance.x += dx / length * 0.25f;
							entrance.y += dy / length * 0.25f;
						}
						entrance.z += 0.05f;
					}
					object_set_position(player->unit_index, &entrance, NULL, NULL);
					state = unit_find_nearby_seat(player->unit_index, best, &found);
					platform_log("board: player %ld at seat %d's entrance of %lx: state %d seat %d (boards %d)%s", player_absolute_index, seat,
						(unsigned long)best, (int)state, (int)found, found != NONE ? (int)unit_seat_boarding_target(best, found) : -1,
						state == _unit_nearby_seat_occupied && found != NONE && unit_seat_boarding_target(best, found) != NONE &&
						unit_enter_seat(player->unit_index, best, found) ? ": boarding" : "");
				}
			}
		}
		/* "@enter P name seat": player P's unit put in seat `seat` of the
		nearest vehicle whose tag's name has `name` in it (the player models'
		seated poses) */
		else if (!strncmp(commands[index].command, "@enter ", 7))
		{
			long player_absolute_index = NONE;
			char name[64];
			int seat = 0;
			struct data_iterator players;
			struct player_datum *player;

			name[0] = '\0';
			if (sscanf(commands[index].command + 7, "%ld %63s %d", &player_absolute_index, name, &seat) == 3)
			{
				data_iterator_new(&players, player_data);
				while ((player = (struct player_datum *)data_iterator_next(&players)) != NULL)
				{
					struct object_datum *unit;
					struct object_iterator iterator;
					struct object_datum *object;
					long best = NONE;
					float best_distance = 1e30f;

					if (DATUM_INDEX_TO_ABSOLUTE_INDEX(players.datum_index) != player_absolute_index ||
						player->unit_index == NONE || !(unit = object_try_and_get(player->unit_index)))
					{
						continue;
					}
					object_iterator_new(&iterator, _object_mask_vehicle, 0);
					while ((object = object_iterator_next(&iterator)) != NULL)
					{
						float dx = object->object.position.x - unit->object.position.x;
						float dy = object->object.position.y - unit->object.position.y;
						float dz = object->object.position.z - unit->object.position.z;
						float distance = dx * dx + dy * dy + dz * dz;

						if (strstr(tag_get_name(object->definition_index), name) && distance < best_distance)
						{
							best = iterator.index;
							best_distance = distance;
						}
					}
					/* (the name "last": the vehicle @vspawn made last) */
					if (!strcmp(name, "last"))
						best = main_test_vehicle != NONE && object_try_and_get(main_test_vehicle) ? main_test_vehicle : NONE;
					/* (on foot, into a seat its vehicle has) */
					{
						struct object_datum *vehicle = best != NONE ? object_try_and_get(best) : NULL;
						struct unit_definition const *definition = vehicle ?
							(struct unit_definition const *)tag_get('vehi', vehicle->definition_index) : NULL;
						boolean entered = definition && unit->object.parent_object_index == NONE &&
							seat >= 0 && seat < definition->unit.seats.count &&
							unit_enter_seat(player->unit_index, best, (short)seat);

						platform_log("enter: player %ld into %lx seat %d of %ld: %s", player_absolute_index, (unsigned long)best, seat,
							definition ? (long)definition->unit.seats.count : 0L, entered ? "in" : "not in");
					}
				}
			}
		}
		/* "@marker P name": where player P's unit's marker of that name is
		(its position, forward and up), and its weapon's (the player models'
		tests) */
		else if (!strncmp(commands[index].command, "@marker ", 8))
		{
			long player_absolute_index = NONE;
			char name[64];
			struct data_iterator iterator;
			struct player_datum *player;

			if (sscanf(commands[index].command + 8, "%ld %63[^\n]", &player_absolute_index, name) == 2)
			{
				data_iterator_new(&iterator, player_data);
				while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
				{
					if (DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == player_absolute_index &&
						player->unit_index != NONE)
					{
						struct object_marker marker;
						struct object_datum *object = object_get(player->unit_index);

						if (object_get_marker_by_name(player->unit_index, name, &marker, 1) > 0)
						{
							platform_log("marker: player %ld '%s' node %d at %.3f %.3f %.3f forward %.2f %.2f %.2f up %.2f %.2f %.2f (unit at %.3f %.3f %.3f forward %.2f %.2f %.2f)",
								player_absolute_index, name, (int)marker.node_index, marker.matrix.position.x, marker.matrix.position.y,
								marker.matrix.position.z, marker.matrix.forward.i, marker.matrix.forward.j, marker.matrix.forward.k,
								marker.matrix.up.i, marker.matrix.up.j, marker.matrix.up.k, object->object.position.x, object->object.position.y,
								object->object.position.z, object->object.forward.i, object->object.forward.j, object->object.forward.k);
						}
						else
							platform_log("marker: player %ld has no '%s'", player_absolute_index, name);
						if (object->object.first_child_object_index != NONE)
						{
							struct object_datum *child = object_get(object->object.first_child_object_index);

							platform_log("marker: its child %s at %.3f %.3f %.3f forward %.2f %.2f %.2f up %.2f %.2f %.2f",
								tag_name_strip_path(tag_get_name(child->definition_index)), child->object.position.x,
								child->object.position.y, child->object.position.z, child->object.forward.i, child->object.forward.j,
								child->object.forward.k, child->object.up.i, child->object.up.j, child->object.up.k);
						}
					}
				}
			}
		}
		/* "@melee P trigger|button": player P's unit melees this tick, by
		its primary trigger (a sword's lunge) or its melee button (bipeds.c,
		the Halo 2 melee move's tests) */
		else if (!strncmp(commands[index].command, "@melee ", 7))
		{
			extern long biped_test_melee_unit_index;
			extern boolean biped_test_melee_trigger;
			long player_absolute_index = atol(commands[index].command + 7);
			struct data_iterator iterator;
			struct player_datum *player;

			data_iterator_new(&iterator, player_data);
			while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
			{
				if (DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == player_absolute_index && player->unit_index != NONE)
				{
					biped_test_melee_unit_index = player->unit_index;
					biped_test_melee_trigger = strstr(commands[index].command + 7, "trigger") != NULL;
					platform_log("test command: player %ld melees (%s)", player_absolute_index,
						biped_test_melee_trigger ? "trigger" : "button");
				}
			}
		}
		/* "@shield P v": player P's unit's shield at v (0 .. 1), its recharge to come */
		else if (!strncmp(commands[index].command, "@shield ", 8))
		{
			long player_absolute_index = atol(commands[index].command + 8);
			char const *value_text = strchr(commands[index].command + 8, ' ');
			struct data_iterator iterator;
			struct player_datum *player;

			data_iterator_new(&iterator, player_data);
			while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
			{
				if (DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == player_absolute_index &&
					player->unit_index != NONE)
				{
					object_get(player->unit_index)->object.shield_vitality = value_text ? (real)atof(value_text + 1) : 0.0f;
					object_get(player->unit_index)->object.shield_stun_ticks = 0;
					SET_FLAG(object_get(player->unit_index)->object.damage_flags, _object_shield_depleted_bit, TRUE);
				}
			}
		}
		else if (!strncmp(commands[index].command, "@kill ", 6))
		{
			long player_absolute_index = atol(commands[index].command + 6);
			/* ("@kill P Q": by player Q, as a kill in the game) */
			char const *killer_text = strchr(commands[index].command + 6, ' ');
			long killer_absolute_index = killer_text ? atol(killer_text + 1) : NONE;
			long killer_datum_index = NONE;
			struct data_iterator iterator;
			struct player_datum *player;

			data_iterator_new(&iterator, player_data);
			while (killer_absolute_index != NONE && (player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
			{
				if (DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == killer_absolute_index)
					killer_datum_index = iterator.datum_index;
			}
			data_iterator_new(&iterator, player_data);
			while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
			{
				if (DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == player_absolute_index &&
					player->unit_index != NONE)
				{
					platform_log("test command: player %ld killed", player_absolute_index);
					damage_kill_object_for_player(player->unit_index, killer_datum_index);
				}
			}
		}
		/* "@vkill name P": the first driven vehicle whose tag's name has
		`name` in it killed by player P, as a kill in the game */
		else if (!strncmp(commands[index].command, "@vkill ", 7))
		{
			char name[64];
			long killer_absolute_index = NONE, killer_datum_index = NONE;
			struct data_iterator iterator;
			struct player_datum *player;
			struct object_iterator objects;
			struct object_datum *object;

			if (sscanf(commands[index].command + 7, "%63s %ld", name, &killer_absolute_index) == 2)
			{
				data_iterator_new(&iterator, player_data);
				while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
				{
					if (DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == killer_absolute_index)
						killer_datum_index = iterator.datum_index;
				}
				object_iterator_new(&objects, FLAG(_object_type_vehicle), 0);
				while ((object = (struct object_datum *)object_iterator_next(&objects)) != NULL)
				{
					if (strstr(tag_get_name(object->definition_index), name) && unit_get(objects.index)->unit.driver_object_index != NONE)
					{
						platform_log("test command: vehicle %s killed", tag_get_name(object->definition_index));
						damage_kill_object_for_player(objects.index, killer_datum_index);
						break;
					}
				}
			}
		}
		/* "@weapon P name": player P's weapons all taken (deleted), and a
		new one of the first weapon tag whose name has `name` in it given
		instead, in its hands (the
		bots' precision weapons: run_bots_test.sh's precision cases) */
		/* "@grenade P type [count]": player P's unit given grenades of the type
		(0 frag, 1 plasma) and holding them (a test of the throw) */
		else if (!strncmp(commands[index].command, "@grenade ", 9))
		{
			long player_absolute_index = 0, type = 0, count = 2;
			struct data_iterator iterator;
			struct player_datum *player;

			sscanf(commands[index].command + 9, "%ld %ld %ld", &player_absolute_index, &type, &count);
			data_iterator_new(&iterator, player_data);
			while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
			{
				if (DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == player_absolute_index && player->unit_index != NONE)
				{
					/* (the only grenades it has) */
					unit_get(player->unit_index)->unit.grenade_counts[type ? 0 : 1] = 0;
					unit_get(player->unit_index)->unit.grenade_counts[type ? 1 : 0] = 0;
					unit_add_grenade_type_to_inventory(player->unit_index, (short)type, (short)count);
				}
			}
		}
		/* ("@timelimit M": this game's time limit, minutes: the HUD's time left) */
		else if (!strncmp(commands[index].command, "@timelimit ", 11))
			((struct game_variant_options *)game_variant_options_get())->time_limit = (short)atoi(commands[index].command + 11);
		/* ("@ctf [away T]": game_engine_ctf.c's) */
		else if (!strncmp(commands[index].command, "@ctf", 4))
		{
			void ctf_test_command(char const *arguments);

			ctf_test_command(commands[index].command[4] ? commands[index].command + 5 : "");
		}
		/* "@give P name": as "@weapon", but the weapons P holds stay: the new one
		in its hands, the one it held on its back or hip (the third-person tests) */
		else if (!strncmp(commands[index].command, "@weapon ", 8) || !strncmp(commands[index].command, "@give ", 6))
		{
			long player_absolute_index = NONE;
			char name[64];
			long definition_index = NONE;
			struct tag_iterator tags;
			long tag_index;
			struct data_iterator iterator;
			struct player_datum *player;

			boolean keep = commands[index].command[1] == 'g';

			name[0] = '\0';
			if (sscanf(commands[index].command + (keep ? 6 : 8), "%ld %63[^;]", &player_absolute_index, name) == 2)
			{
				char *slash;

				/* ('/' for a backslash: "h2/weapons/needler") */
				for (slash = name; *slash; slash++)
				{
					if (*slash == '/')
						*slash = '\\';
				}
			}
			if (name[0])
			{
				/* (a Halo 2 level's own weapon first - h2\\weapons\\needler -, else
				the first so named: the kit's stand-in weapons\\needler\\needler has
				no models there, an empty first person) */
				tag_iterator_new(&tags, 'weap');
				while ((tag_index = tag_iterator_next(&tags)) != NONE)
				{
					if (strstr(tag_get_name(tag_index), name))
					{
						if (!strncmp(tag_get_name(tag_index), "h2\\", 3))
						{
							definition_index = tag_index;
							break;
						}
						if (definition_index == NONE)
							definition_index = tag_index;
					}
				}
				if (definition_index != NONE)
					platform_log("test command: weapon %s", tag_get_name(definition_index));
			}
			data_iterator_new(&iterator, player_data);
			while (definition_index != NONE && (player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
			{
				if (DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == player_absolute_index &&
					player->unit_index != NONE)
				{
					struct object_placement_data placement;
					struct unit_datum *unit = unit_get(player->unit_index);
					long weapon_index;
					short slot;

					/* (every weapon, the one in its hands too, which
					unit_delete_all_weapons leaves) */
					for (slot = 0; !keep && slot < MAXIMUM_WEAPONS_PER_UNIT; slot++)
					{
						if (unit->unit.weapon_object_indices[slot] != NONE)
						{
							object_delete(unit->unit.weapon_object_indices[slot]);
							unit->unit.weapon_object_indices[slot] = NONE;
						}
					}
					if (!keep)
					{
						unit->unit.current_weapon_index = NONE;
						unit->unit.desired_weapon_index = NONE;
					}
					object_placement_data_new(&placement, definition_index, NONE);
					placement.position = object_get(player->unit_index)->object.position;
					weapon_index = object_new(&placement);
					platform_log("test command: player %ld (machine %ld) given %s: %s", player_absolute_index,
						(long)player->network_player_data.machine_index, tag_get_name(definition_index),
						weapon_index != NONE && unit_add_weapon_to_inventory(player->unit_index, weapon_index,
							keep ? _unit_add_weapon_normal : _unit_add_weapon_replace) ? "held" : "not taken");
					/* (why not: the unit, its seat's label and the weapon's) */
					if (weapon_index != NONE && object_get(weapon_index)->object.parent_object_index != player->unit_index)
						platform_log("test command: unit %s (parent %lx), weapon label '%s', connected %d, usable %d",
							tag_get_name(object_get(player->unit_index)->definition_index),
							(unsigned long)object_get(player->unit_index)->object.parent_object_index, weapon_get_label(weapon_index),
							TEST_FLAG(object_get(weapon_index)->object.flags, _object_connected_to_map_bit) ? 1 : 0,
							(int)unit_can_use_weapon(player->unit_index, weapon_index));
				}
			}
			if (definition_index == NONE)
				platform_log("test command: no weapon named %s", name);
		}
		/* "@effect name x y z [yaw pitch]": the first effect tag whose name
		has `name` ('+' a space) in it started there, its markers facing yaw/pitch
		(degrees; Halo 2's effects' tests, h2_effects.c) */
		else if (!strncmp(commands[index].command, "@effect ", 8))
		{
			char name[96];
			float x, y, z, yaw = 0.0f, pitch = 90.0f;
			long tag_index, definition_index = NONE;
			struct tag_iterator tags;

			/* ("@effect name ahead D [up]": where the first local player's
			view meets the world within D world units (else D along it), up
			above that) */
			float ahead = 0.0f, up = 0.0f;
			boolean on_ground = sscanf(commands[index].command + 8, "%95s ahead %f %f", name, &ahead, &up) >= 2;

			if (on_ground)
			{
				struct observer_result const *camera = observer_get_camera(0);
				real_vector3d ray;
				struct collision_result collision;
				real reach = ahead;

				ray.i = camera->forward.i * ahead;
				ray.j = camera->forward.j * ahead;
				ray.k = camera->forward.k * ahead;
				/* (fix/h2-decals: the sceneries and machines too - a Halo 2
				level's instanced geometry -, the effect facing along the
				view, so an impact's decal meets what the view met; the
				object met is logged) */
				if (collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit) |
						FLAG(_collision_test_objects_bit) | FLAG(_collision_test_objects_scenery_bit) | FLAG(_collision_test_objects_machines_bit),
					&camera->position, &ray, NONE, &collision))
				{
					reach = ahead * collision.t - 0.05f;
					platform_log("test command: effect's view met %s at %.2f %.2f %.2f",
						collision.type == _collision_result_object ? tag_get_name(object_get(collision.object_index)->definition_index) : "the structure",
						collision.point.x, collision.point.y, collision.point.z);
				}
				x = camera->position.x + camera->forward.i * reach;
				y = camera->position.y + camera->forward.j * reach;
				z = camera->position.z + camera->forward.k * reach + up;
				yaw = (float)(atan2(camera->forward.j, camera->forward.i) / 0.0174533);
				pitch = (float)(asin(camera->forward.k) / 0.0174533);
			}
			if (on_ground || sscanf(commands[index].command + 8, "%95s %f %f %f %f %f", name, &x, &y, &z, &yaw, &pitch) >= 4)
			{
				char *plus;

				/* ('+' for a space: "h2\weapons\smg+fire") */
				for (plus = name; *plus; plus++)
				{
					if (*plus == '+')
						*plus = ' ';
				}
				tag_iterator_new(&tags, 'effe');
				while ((tag_index = tag_iterator_next(&tags)) != NONE && definition_index == NONE)
				{
					if (strstr(tag_get_name(tag_index), name))
						definition_index = tag_index;
				}
			}
			if (definition_index != NONE)
			{
				char const *names[1] = { "" };
				real_point3d point;
				real_vector3d forward;

				point.x = x, point.y = y, point.z = z;
				forward.i = (real)(cos(yaw * 0.0174533) * cos(pitch * 0.0174533));
				forward.j = (real)(sin(yaw * 0.0174533) * cos(pitch * 0.0174533));
				forward.k = (real)sin(pitch * 0.0174533);
				effect_new_unattached_from_markers(definition_index, NONE, NULL, 1, names, &point, &forward, 1.0f, 1.0f, NULL, NULL, FALSE);
			}
			platform_log("test command: effect %s at %.1f %.1f %.1f", definition_index != NONE ? tag_get_name(definition_index) : "(none)", x, y, z);
		}
		/* "@hurt N name": every vehicle damaged N times by the first damage
		effect tag whose name has `name` in it (vehicles' damage and death,
		Halo 2's levels' tests) */
		/* @hit N name forward left up: each vehicle (HALO_TEST_HURT_ONLY's)
		damaged N times by the damage effect whose name has `name` in it, at
		that point of its model's (Halo 2's vehicles' damage sections) */
		/* @items: each weapon and equipment lying in the level logged (where
		it is, its drawn scale) */
		else if (!strcmp(commands[index].command, "@items"))
		{
			struct object_iterator iterator;
			struct object_datum *object;

			object_iterator_new(&iterator, FLAG(_object_type_weapon) | FLAG(_object_type_equipment), 0);
			while ((object = (struct object_datum *)object_iterator_next(&iterator)) != NULL)
			{
				/* (with its scenario name, its velocity and whether it is at rest) */
				struct scenario *item_scenario = global_scenario_get();
				char const *item_name = object->object.name_index != NONE && object->object.name_index < item_scenario->object_names.count ?
					TAG_BLOCK_GET_ELEMENT(&item_scenario->object_names, object->object.name_index, struct scenario_object_name)->name : "-";

				if (object->object.parent_object_index != NONE && item_port_on_rack(iterator.index))
					platform_log("test command: item %s %s on a rack at %.2f %.2f %.2f r %.2f", tag_get_name(object->definition_index),
						item_name, object->object.bounding_sphere_center.x, object->object.bounding_sphere_center.y,
						object->object.bounding_sphere_center.z, object->object.bounding_sphere_radius);
				if (object->object.parent_object_index == NONE)
					platform_log("test command: item %s %s at %.2f %.2f %.2f scale %.2f v %.3f %.3f %.3f flags %lx", tag_get_name(object->definition_index),
						item_name, object->object.position.x, object->object.position.y, object->object.position.z, object->object.scale,
						object->object.translational_velocity.i, object->object.translational_velocity.j, object->object.translational_velocity.k,
						(unsigned long)object->object.flags);
			}
		}
		else if (!strncmp(commands[index].command, "@hit ", 5))
		{
			extern void h2_vehicle_damage_test_hit(long vehicle_index, long damage_definition_index, real const *at);
			long times = 0, definition_index = NONE, tag_index;
			char name[64];
			real at[3] = { 0.0f, 0.0f, 0.0f };
			struct tag_iterator tags;
			struct object_iterator iterator;
			struct object_datum *object;

			if (sscanf(commands[index].command + 5, "%ld %63s %f %f %f", &times, name, &at[0], &at[1], &at[2]) == 5)
			{
				char *plus;

				for (plus = name; *plus; plus++)
				{
					if (*plus == '+')
						*plus = ' ';
				}
				tag_iterator_new(&tags, 'jpt!');
				while ((tag_index = tag_iterator_next(&tags)) != NONE && definition_index == NONE)
				{
					if (strstr(tag_get_name(tag_index), name))
						definition_index = tag_index;
				}
			}
			object_iterator_new(&iterator, FLAG(_object_type_vehicle), 0);
			while (definition_index != NONE && (object = (struct object_datum *)object_iterator_next(&iterator)) != NULL)
			{
				long k;

				if (getenv("HALO_TEST_HURT_ONLY") && !strstr(tag_get_name(object->definition_index), getenv("HALO_TEST_HURT_ONLY")))
					continue;
				for (k = 0; k < times; k++)
					h2_vehicle_damage_test_hit(iterator.index, definition_index, at);
				platform_log("test command: vehicle %s hit at %.2f %.2f %.2f: body %.3f", tag_get_name(object->definition_index),
					at[0], at[1], at[2], object->object.body_vitality);
			}
		}
		/* @vdmg name,name,...: each vehicle hit once at its middle by each
		damage effect whose name has a name in it (its first), its body put
		back after: the damage it took and the hits that kill it (the
		vehicles' damage table, h2_vehicle_damage.c) */
		else if (!strncmp(commands[index].command, "@vdmg ", 6))
		{
			extern void h2_vehicle_damage_test_hit(long vehicle_index, long damage_definition_index, real const *at);
			char names[512], *name, *save = NULL;

			snprintf(names, sizeof(names), "%s", commands[index].command + 6);
			for (name = strtok_r(names, ",", &save); name; name = strtok_r(NULL, ",", &save))
			{
				long definition_index = NONE, tag_index;
				struct tag_iterator tags;
				struct object_iterator iterator;
				struct object_datum *object;
				real at[3] = { 0.0f, 0.0f, 0.0f };

				tag_iterator_new(&tags, 'jpt!');
				while ((tag_index = tag_iterator_next(&tags)) != NONE && definition_index == NONE)
				{
					if (strstr(tag_get_name(tag_index), name))
						definition_index = tag_index;
				}
				if (!strcmp(name, "?"))
				{
					extern void h2_vehicle_damage_test_projectiles(void);

					h2_vehicle_damage_test_projectiles();
					tag_iterator_new(&tags, 'jpt!');
					while ((tag_index = tag_iterator_next(&tags)) != NONE)
						platform_log("test command: vdmg damage effect %s", tag_get_name(tag_index));
					continue;
				}
				if (definition_index == NONE)
				{
					platform_log("test command: vdmg %s: no such damage effect", name);
					continue;
				}
				object_iterator_new(&iterator, FLAG(_object_type_vehicle), 0);
				while ((object = (struct object_datum *)object_iterator_next(&iterator)) != NULL)
				{
					real body = object->object.body_vitality, total = 0.0f;
					long k;

					if (TEST_FLAG(object->object.damage_flags, _object_dead_bit) || body <= 0.0f)
						continue;
					/* (its body held far over full: a hit measured, none
					killing it) */
					for (k = 0; k < 4; k++)
					{
						object->object.body_vitality = 100.0f;
						h2_vehicle_damage_test_hit(iterator.index, definition_index, at);
						total += 100.0f - object->object.body_vitality;
					}
					total /= 4.0f;
					platform_log("test command: vdmg %s on %s: %.1f of %.0f (%.4f): %ld hits", tag_get_name(definition_index),
						tag_get_name(object->definition_index), total * object->object.maximum_body_vitality,
						object->object.maximum_body_vitality, total, total > 0.0f ? (long)ceilf(1.0f / total - 0.0001f) : -1L);
					object->object.body_vitality = body;
				}
			}
		}
		/* @vshoot name projectile distance [height [k]]: a projectile whose
		tag's name has `projectile` in it (proj only; "?" lists them) made
		that far from the k-th vehicle whose tag's name has `name` in it,
		`height` over its middle, flying at its middle at the projectile's
		own speed - a real hit: its impact and its detonation (the vehicles'
		hits to kill, h2_vehicle_damage.c) */
		else if (!strncmp(commands[index].command, "@vshoot ", 8))
		{
			char name[64], projectile_name[64] = "";
			float distance = 6.0f, height = 0.0f;
			long nth = 0, definition_index = NONE, tag_index, vehicle_index = NONE, found = 0;
			struct tag_iterator tags;
			struct object_iterator iterator;
			struct object_datum *object;

			if (sscanf(commands[index].command + 8, "%63s %63s %f %f %ld", name, projectile_name, &distance, &height, &nth) >= 2)
			{
				char *plus;

				for (plus = projectile_name; *plus; plus++)
				{
					if (*plus == '+')
						*plus = ' ';
				}
				tag_iterator_new(&tags, 'proj');
				while ((tag_index = tag_iterator_next(&tags)) != NONE && definition_index == NONE)
				{
					if (!strcmp(projectile_name, "?"))
						platform_log("test command: vshoot projectile %s", tag_get_name(tag_index));
					else if (strstr(tag_get_name(tag_index), projectile_name))
						definition_index = tag_index;
				}
				object_iterator_new(&iterator, FLAG(_object_type_vehicle), 0);
				while (vehicle_index == NONE && (object = (struct object_datum *)object_iterator_next(&iterator)) != NULL)
				{
					if (strstr(tag_get_name(object->definition_index), name) && found++ == nth)
						vehicle_index = iterator.index;
				}
			}
			if (definition_index != NONE && vehicle_index != NONE)
			{
				struct object_datum *vehicle = object_get(vehicle_index);
				struct object_placement_data placement;
				real_point3d middle;
				real_vector3d toward;
				long projectile_index;

				middle = vehicle->object.bounding_sphere_center;
				/* (from its side, along the world's x) */
				object_placement_data_new(&placement, definition_index, NONE);
				placement.position.x = middle.x - distance;
				placement.position.y = middle.y;
				placement.position.z = middle.z + height;
				vector_from_points3d(&placement.position, &middle, &toward);
				normalize3d(&toward);
				placement.forward = toward;
				/* (its up square to its forward) */
				{
					real_vector3d left;

					cross_product3d(global_up3d, &toward, &left);
					if (normalize3d(&left) == 0.0f)
						left = *global_left3d;
					cross_product3d(&toward, &left, &placement.up);
					normalize3d(&placement.up);
				}
				projectile_index = object_new(&placement);
				if (projectile_index != NONE)
				{
					struct object_datum *projectile = object_get(projectile_index);
					real speed = magnitude3d(&projectile->object.translational_velocity);
					real_vector3d velocity, change;

					/* (its initial speed, or 1 wu a tick if made at rest) */
					if (speed < 0.01f)
						speed = 1.0f;
					scale_vector3d(&toward, speed, &velocity);
					subtract_vectors3d(&velocity, &projectile->object.translational_velocity, &change);
					projectile_accelerate(projectile_index, &change);
				}
				platform_log("test command: vshoot %s at %s %08lx (body %.3f of %.0f): %s", tag_get_name(definition_index),
					tag_get_name(vehicle->definition_index), (unsigned long)vehicle_index, vehicle->object.body_vitality,
					vehicle->object.maximum_body_vitality, projectile_index != NONE ? "made" : "not made");
			}
			else if (strcmp(projectile_name, "?"))
				platform_log("test command: vshoot: no %s", definition_index == NONE ? "such projectile" : "such vehicle");
		}
		/* @pain N name [head]: the first living biped not the first local
		player's damaged up to N times (until it dies) by the damage effect
		whose name has `name` in it, on its body's first material (or its
		head's), and how many it took (Halo 2's damage model: h2_damage.c);
		@vitals: each biped's shield and body */
		else if (!strcmp(commands[index].command, "@weapons"))
		{
			/* (harness) the local player's unit's weapons, by tag */
			long player_index = local_player_get_player_index(0), k;

			if (player_index != NONE && player_get(player_index)->unit_index != NONE)
			{
				struct unit_datum *unit = unit_get(player_get(player_index)->unit_index);

				platform_log("weapons: unit %s, current %d", tag_get_name(object_get(player_get(player_index)->unit_index)->definition_index), unit->unit.current_weapon_index);
				for (k = 0; k < MAXIMUM_WEAPONS_PER_UNIT; k++)
				{
					if (unit->unit.weapon_object_indices[k] != NONE)
						platform_log("weapons: %ld %s", k, tag_get_name(object_get(unit->unit.weapon_object_indices[k])->definition_index));
				}
			}
			else
				platform_log("weapons: no player unit");
		}
		/* "@blast name d1 [d2 ...]": the first damage effect whose name has
		`name` ('+' a space) in it, an area damage set off that far (world
		units, level with the unit's bounding centre, in front of it) from the
		@biped test biped if there is one, else the first local player's unit;
		each blast's shield and body taken logged (hit points), the target
		whole again after each (the weapons and damage audit's measure) */
		/* "@damage name": every player's unit damaged once by the first damage
		effect whose name has `name` in it, at its own origin - Halo 2's
		damage_players, which the command line cannot call (the audit's shield
		recharge measure, matched by the tag test's damage_players) */
		else if (!strncmp(commands[index].command, "@damage ", 8))
		{
			struct tag_iterator tags;
			long tag_index, found = NONE;
			struct data_iterator iterator;
			struct player_datum *player;

			tag_iterator_new(&tags, 'jpt!');
			while (found == NONE && (tag_index = tag_iterator_next(&tags)) != NONE)
			{
				if (strstr(tag_get_name(tag_index), commands[index].command + 8))
					found = tag_index;
			}
			platform_log("test command: @damage %s", found != NONE ? tag_get_name(found) : "(none)");
			data_iterator_new(&iterator, player_data);
			while (found != NONE && (player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
			{
				if (player->unit_index != NONE && object_try_and_get(player->unit_index))
				{
					struct damage_data damage;

					damage_data_new(&damage, found);
					object_get_origin(player->unit_index, &damage.origin);
					damage.epicenter = damage.origin;
					object_cause_damage(&damage, player->unit_index, NONE, NONE, NONE, NULL);
				}
			}
		}
		else if (!strncmp(commands[index].command, "@blast ", 7))
		{
			char name[64], *plus;
			char const *at;
			long definition_index = NONE, tag_index, target = NONE, parts[8], part_count = 0, k;
			int used = 0;
			struct tag_iterator tags;

			if (sscanf(commands[index].command + 7, "%63s%n", name, &used) == 1)
			{
				for (plus = name; *plus; plus++)
				{
					if (*plus == '+')
						*plus = ' ';
				}
				/* ("proj:name": each damage part of that projectile's
				detonation effect, as its detonation sets them off) */
				if (!strncmp(name, "proj:", 5))
				{
					tag_iterator_new(&tags, 'proj');
					while ((tag_index = tag_iterator_next(&tags)) != NONE && definition_index == NONE)
					{
						if (strstr(tag_get_name(tag_index), name + 5))
						{
							struct projectile_definition const *projectile = (struct projectile_definition const *)tag_get('proj', tag_index);
							long effect_index = projectile->projectile.effect.index, e, p;

							definition_index = tag_index;
							if (effect_index != NONE)
							{
								struct effect_definition const *effect = (struct effect_definition const *)tag_get('effe', effect_index);

								for (e = 0; e < effect->events.count; e++)
								{
									struct effect_event_definition const *event = TAG_BLOCK_GET_ELEMENT(&effect->events, e, struct effect_event_definition);

									for (p = 0; p < event->parts.count && part_count < 8; p++)
									{
										struct effect_part_definition const *part = TAG_BLOCK_GET_ELEMENT(&event->parts, p, struct effect_part_definition);

										if (part->reference.group_tag == 'jpt!' && part->reference.index != NONE)
											parts[part_count++] = part->reference.index;
									}
								}
							}
							platform_log("test command: @blast %s: %ld damage parts", tag_get_name(tag_index), part_count);
						}
					}
				}
				else
				{
					tag_iterator_new(&tags, 'jpt!');
					while ((tag_index = tag_iterator_next(&tags)) != NONE && definition_index == NONE)
					{
						if (strstr(tag_get_name(tag_index), name))
							definition_index = tag_index;
					}
					if (definition_index != NONE)
						parts[part_count++] = definition_index;
				}
			}
			if (main_test_biped != NONE && object_try_and_get_and_verify_type(main_test_biped, _object_mask_biped))
				target = main_test_biped;
			else if (local_player_get_player_index(0) != NONE)
				target = player_get(local_player_get_player_index(0))->unit_index;
			/* (HALO_TEST_BLAST_TARGET=name: the living biped whose tag's name
			has it nearest the first local player's unit instead) */
			if (getenv("HALO_TEST_BLAST_TARGET") && target != NONE)
			{
				struct object_iterator iterator;
				struct object_datum *candidate;
				real_point3d from = object_get(target)->object.position;
				real best = 1e30f;
				long viewer = target;

				target = NONE;
				object_iterator_new(&iterator, FLAG(_object_type_biped), 0);
				while ((candidate = object_iterator_next(&iterator)) != NULL)
				{
					real d = distance_squared3d(&from, &candidate->object.position);

					if (iterator.index != viewer && candidate->object.body_vitality > 0.0f &&
						strstr(tag_get_name(candidate->definition_index), getenv("HALO_TEST_BLAST_TARGET")) && d < best)
					{
						best = d;
						target = iterator.index;
					}
				}
			}
			if (definition_index == NONE || target == NONE)
				platform_log("test command: @blast: no damage effect %s or no target", name);
			for (k = 0; k < part_count && target != NONE; k++)
			{
				struct damage_effect_definition const *effect = (struct damage_effect_definition const *)tag_get('jpt!', parts[k]);

				platform_log("test command: @blast %s: radius %.2f..%.2f, damage %.1f / %.1f..%.1f, flags %08lx/%08lx, acceleration %.2f",
					tag_get_name(parts[k]), effect->falloff_radius, effect->cutoff_radius, effect->damage.damage_minimum,
					effect->damage.damage_lower_bound, effect->damage.damage_upper_bound, (unsigned long)effect->flags,
					(unsigned long)effect->damage.flags, effect->damage.instantaneous_acceleration);
			}
			for (at = commands[index].command + 7 + used; definition_index != NONE && target != NONE && *at;)
			{
				struct damage_data damage;
				struct object_datum *object = object_get(target);
				real distance, shield_before, body_before, maximum_shield, maximum_body;
				int length = 0;

				if (sscanf(at, "%f%n", &distance, &length) != 1)
					break;
				at += length;
				object->object.body_vitality = 1.0f;
				object->object.shield_vitality = 1.0f;
				maximum_shield = object->object.maximum_shield_vitality;
				maximum_body = object->object.maximum_body_vitality;
				shield_before = object->object.shield_vitality * maximum_shield;
				body_before = object->object.body_vitality * maximum_body;
				for (k = 0; k < part_count; k++)
				{
					damage_data_new(&damage, parts[k]);
					/* (HALO_TEST_BLAST_OWNER=1: the first local player's unit set it off) */
					if (getenv("HALO_TEST_BLAST_OWNER") && local_player_get_player_index(0) != NONE &&
						player_get(local_player_get_player_index(0))->unit_index != NONE)
					{
						long owner = player_get(local_player_get_player_index(0))->unit_index;

						damage.owner_object_index = owner;
						damage.owner_player_index = local_player_get_player_index(0);
						damage.owner_team_index = object_get(owner)->object.owner_team_index;
					}
					damage.epicenter = object->object.bounding_sphere_center;
					damage.epicenter.x += distance * object->object.forward.i;
					damage.epicenter.y += distance * object->object.forward.j;
					damage.origin = damage.epicenter;
					scenario_location_from_point(&damage.location, &damage.epicenter);
					area_of_effect_cause_damage(&damage, NONE);
				}
				object = object_get(target);
				platform_log("test command: @blast velocity %.3f %.3f %.3f (%.3f wu/tick)", object->object.translational_velocity.i,
					object->object.translational_velocity.j, object->object.translational_velocity.k,
					magnitude3d(&object->object.translational_velocity));
				platform_log("test command: @blast %s at %.2f from %08lx (%s): shield %.1f -> %.1f (took %.1f of %.1f), body %.1f -> %.1f (took %.1f of %.1f)",
					tag_get_name(definition_index), distance, (unsigned long)target, tag_get_name(object->definition_index),
					shield_before, object->object.shield_vitality * maximum_shield,
					shield_before - object->object.shield_vitality * maximum_shield, maximum_shield,
					body_before, object->object.body_vitality * maximum_body,
					body_before - object->object.body_vitality * maximum_body, maximum_body);
				object->object.body_vitality = 1.0f;
				object->object.shield_vitality = 1.0f;
			}
		}
		else if (!strncmp(commands[index].command, "@pain ", 6) || !strcmp(commands[index].command, "@vitals"))
		{
			boolean vitals = commands[index].command[1] == 'v';
			long times = 0, definition_index = NONE, tag_index, k, local_unit = NONE;
			char name[64], where[16] = "", only[64] = "";
			struct tag_iterator tags;
			struct object_iterator iterator;
			struct object_datum *object;

			/* ("@pain N name where only": the first biped whose tag name has `only` in it) */
			if (!vitals && sscanf(commands[index].command + 6, "%ld %63s %15s %63s", &times, name, where, only) >= 2)
			{
				char *plus;

				/* ('+' for a space: "ghost+gun+damage") */
				for (plus = name; *plus; plus++)
				{
					if (*plus == '+')
						*plus = ' ';
				}
				tag_iterator_new(&tags, 'jpt!');
				while ((tag_index = tag_iterator_next(&tags)) != NONE && definition_index == NONE)
				{
					if (strstr(tag_get_name(tag_index), name))
						definition_index = tag_index;
				}
			}
			if (local_player_get_player_index(0) != NONE)
				local_unit = player_get(local_player_get_player_index(0))->unit_index;
			object_iterator_new(&iterator, FLAG(_object_type_biped), 0);
			while ((object = (struct object_datum *)object_iterator_next(&iterator)) != NULL)
			{
				struct object_definition *definition = object_definition_get(object->definition_index);
				struct collision_model *collision_model;
				short material = NONE;

				if (vitals)
				{
					platform_log("test command: vitals %08lx %s: shield %.2f of %.0f, body %.2f of %.0f%s", (unsigned long)iterator.index,
						tag_get_name(object->definition_index), object->object.shield_vitality * object->object.maximum_shield_vitality,
						object->object.maximum_shield_vitality, object->object.body_vitality * object->object.maximum_body_vitality,
						object->object.maximum_body_vitality, TEST_FLAG(object->object.damage_flags, _object_dead_bit) ? " (dead)" : "");
					continue;
				}
				if (definition_index == NONE || iterator.index == local_unit || TEST_FLAG(object->object.damage_flags, _object_dead_bit) ||
					definition->object.collision_model.index == NONE || (*only && !strstr(tag_get_name(object->definition_index), only)))
				{
					continue;
				}
				collision_model = collision_model_definition_get(definition->object.collision_model.index);
				for (k = 0; k < collision_model->resistance.materials.count && material == NONE; k++)
				{
					struct damage_resistance_material const *m =
						TAG_BLOCK_GET_ELEMENT(&collision_model->resistance.materials, k, struct damage_resistance_material);

					if (TEST_FLAG(m->flags, 0) == !strcmp(where, "head"))
						material = (short)k;
				}
				for (k = 0; k < times && !TEST_FLAG(object->object.damage_flags, _object_dead_bit); k++)
				{
					struct damage_data damage;

					damage_data_new(&damage, definition_index);
					damage.origin = damage.epicenter = object->object.position;
					scenario_location_from_point(&damage.location, &damage.origin);
					object_cause_damage(&damage, iterator.index, NONE, NONE, material, NULL);
				}
				platform_log("test command: pain %s x%ld on %08lx's %s (material %d): %s, shield %.2f, body %.2f", tag_get_name(definition_index), k,
					(unsigned long)iterator.index, *where ? where : "body", (int)material,
					TEST_FLAG(object->object.damage_flags, _object_dead_bit) ? "dead" : "alive",
					object->object.shield_vitality * object->object.maximum_shield_vitality,
					object->object.body_vitality * object->object.maximum_body_vitality);
				break;
			}
		}
		/* @modelshaders NAME: each vehicle (tag name has NAME) model's regions,
		their first permutation's parts and the shader each draws with */
		else if (!strncmp(commands[index].command, "@modelshaders ", 14))
		{
			struct object_iterator iterator;
			struct object_datum *object;

			object_iterator_new(&iterator, FLAG(_object_type_vehicle), 0);
			while ((object = (struct object_datum *)object_iterator_next(&iterator)) != NULL)
			{
				struct object_definition *definition = object_definition_get(object->definition_index);
				struct model *model;
				short r;

				if (!strstr(tag_get_name(object->definition_index), commands[index].command + 14) || definition->object.model.index == NONE)
					continue;
				model = model_definition_get(definition->object.model.index);
				for (r = 0; r < model->regions.count; r++)
				{
					struct model_region *region = TAG_BLOCK_GET_ELEMENT(&model->regions, r, struct model_region);
					struct model_region_permutation *permutation = TAG_BLOCK_GET_ELEMENT(&region->permutations, 0, struct model_region_permutation);
					short g = permutation->geometry_indices[4];
					char *geometry = (char *)model->geometries.address + 0x30 * g;
					struct tag_block *parts = (struct tag_block *)(geometry + 0x24);
					long k;

					for (k = 0; k < parts->count; k++)
					{
						short shader = *(short *)((char *)parts->address + 0x68 * k + 4);
						struct tag_reference *reference = (struct tag_reference *)((char *)model->shaders.address + 0x20 * shader);

						platform_log("test command: %s region %s part %ld shader %d %.4s %s", tag_get_name(object->definition_index), region->name, k,
							shader, (char const *)&reference->group_tag, reference->index != NONE ? tag_get_name(reference->index) : "-");
					}
				}
				break;
			}
		}
		else if (!strncmp(commands[index].command, "@hurt ", 6))
		{
			extern void hs_damage_object(long damage_effect_index, long object_index);
			long times = 0, definition_index = NONE, tag_index, hurt = 0;
			char name[64];
			struct tag_iterator tags;
			struct object_iterator iterator;
			struct object_datum *object;

			name[0] = '\0';
			if (sscanf(commands[index].command + 6, "%ld %63[^;]", &times, name) == 2)
			{
				tag_iterator_new(&tags, 'jpt!');
				while ((tag_index = tag_iterator_next(&tags)) != NONE && definition_index == NONE)
				{
					if (strstr(tag_get_name(tag_index), name))
						definition_index = tag_index;
				}
			}
			/* (HALO_TEST_HURT_SCENERY=1: the scenery too - Halo 2's explosive
			fusion coils) */
			object_iterator_new(&iterator, FLAG(_object_type_vehicle) |
				(getenv("HALO_TEST_HURT_SCENERY") ? FLAG(_object_type_scenery) : 0), 0);
			while (definition_index != NONE && (object = (struct object_datum *)object_iterator_next(&iterator)) != NULL)
			{
				long k;

				/* (HALO_TEST_HURT_ONLY: the vehicles whose tag names have it) */
				if (getenv("HALO_TEST_HURT_ONLY") && !strstr(tag_get_name(object->definition_index), getenv("HALO_TEST_HURT_ONLY")))
					continue;

				for (k = 0; k < times; k++)
					hs_damage_object(definition_index, iterator.index);
				platform_log("test command: vehicle %s at %.1f %.1f %.1f facing %.2f %.2f %.2f body %.3f (of %.1f) shield %.3f flags %04x", tag_get_name(object->definition_index),
					object->object.position.x, object->object.position.y, object->object.position.z,
					object->object.forward.i, object->object.forward.j, object->object.forward.k,
					object->object.body_vitality, object->object.maximum_body_vitality, object->object.shield_vitality,
					(unsigned)object->object.damage_flags);
				{
					extern real game_difficulty_get_team_value(short value_type, short team_index);

					/* (the difficulty's scale of its vitality, as damage.c reads it,
					and the team's value from the table) */
					platform_log("test command:   maximum body %.2f shield %.2f as hit (difficulty %d: the team's vitality scale %.2f, shield %.2f)",
						object_get_maximum_body_vitality(iterator.index, FALSE), object_get_maximum_shield_vitality(iterator.index, FALSE),
						(int)game_difficulty_level_get(), game_difficulty_get_team_value(1, object->object.owner_team_index),
						game_difficulty_get_team_value(2, object->object.owner_team_index));
				}
				{
					struct object_definition *definition = object_definition_get(object->definition_index);

					platform_log("test command:   change colour A %.2f %.2f %.2f, A in %.2f (its definition: %ld change colours, A in mode %d)",
						object->object.outgoing_change_colors[0].red, object->object.outgoing_change_colors[0].green,
						object->object.outgoing_change_colors[0].blue, object->object.incoming_function_values[0],
						definition->object.change_colors.count, definition->object.function_modes[0]);
				}
				hurt++;
			}
			platform_log("test command: %ld vehicles hurt %ld times by %s", hurt, times,
				definition_index != NONE ? tag_get_name(definition_index) : "(none)");
		}
		/* "@dual P name": a new weapon of the first weapon tag whose name has
		`name` in it in player P's left hand (Halo 2's dual wielding,
		units/dual_wield.h; the weapon in its right hand one that pairs) */
		/* "@ground P name": a weapon (the first weapon tag with `name` in its
		name, '/' for a backslash) put on the ground under player P's unit, where
		its pickup prompt shows (the Halo 2 dual wield prompt's tests) */
		else if (!strncmp(commands[index].command, "@ground ", 8))
		{
			long player_absolute_index = NONE;
			char name[64];
			long definition_index = NONE;
			struct tag_iterator tags;
			long tag_index;
			struct data_iterator iterator;
			struct player_datum *player;
			char *slash;

			name[0] = '\0';
			if (sscanf(commands[index].command + 8, "%ld %63[^;]", &player_absolute_index, name) == 2)
			{
				for (slash = name; *slash; slash++)
				{
					if (*slash == '/')
						*slash = '\\';
				}
				tag_iterator_new(&tags, 'weap');
				while ((tag_index = tag_iterator_next(&tags)) != NONE && definition_index == NONE)
				{
					if (strstr(tag_get_name(tag_index), name))
						definition_index = tag_index;
				}
			}
			data_iterator_new(&iterator, player_data);
			while (definition_index != NONE && (player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
			{
				if (DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == player_absolute_index &&
					player->unit_index != NONE)
				{
					struct object_placement_data placement;

					object_placement_data_new(&placement, definition_index, NONE);
					placement.position = object_get(player->unit_index)->object.position;
					platform_log("test command: %s put under player %ld: %s", tag_get_name(definition_index),
						player_absolute_index, object_new(&placement) != NONE ? "yes" : "no");
				}
			}
			if (definition_index == NONE)
				platform_log("test command: no weapon named %s", name);
		}
		else if (!strncmp(commands[index].command, "@dual ", 6))
		{
			extern boolean dual_wield_pick_up(long unit_index, long weapon_index);
			long player_absolute_index = NONE;
			char name[64];
			long definition_index = NONE;
			struct tag_iterator tags;
			long tag_index;
			struct data_iterator iterator;
			struct player_datum *player;

			name[0] = '\0';
			if (sscanf(commands[index].command + 6, "%ld %63[^;]", &player_absolute_index, name) == 2)
			{
				tag_iterator_new(&tags, 'weap');
				while ((tag_index = tag_iterator_next(&tags)) != NONE && definition_index == NONE)
				{
					if (strstr(tag_get_name(tag_index), name))
						definition_index = tag_index;
				}
			}
			data_iterator_new(&iterator, player_data);
			while (definition_index != NONE && (player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
			{
				if (DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == player_absolute_index &&
					player->unit_index != NONE)
				{
					struct object_placement_data placement;
					long weapon_index;

					object_placement_data_new(&placement, definition_index, NONE);
					placement.position = object_get(player->unit_index)->object.position;
					weapon_index = object_new(&placement);
					platform_log("test command: player %ld's left hand given %s: %s", player_absolute_index,
						tag_get_name(definition_index),
						weapon_index != NONE && dual_wield_pick_up(player->unit_index, weapon_index) ? "held" : "not taken");
				}
			}
		}
		/* (@host <command>: asked for as the settings panel asks,
		main_request_host_command: run at the next frame's top) */
		else if (!strncmp(commands[index].command, "@host ", 6))
			main_request_host_command_from(commands[index].command + 6, "test command");
		/* (@sound <tag> [n]: the sound of that name (the nth of them:
		protected maps name every tag alike) played as a script's
		sound_impulse_start with no object plays it, any sound the map
		has, where a script names only the scenario's references:
		run_ce_ogg_sound_test.sh) */
		else if (!strncmp(commands[index].command, "@sound ", 7))
		{
			void scripted_sound_new(long definition_index, long source_object_index, real scale);
			char name[128];
			long wanted = 0;
			long definition_index = NONE;
			struct tag_iterator iterator;
			long tag_index;

			/* (the name is all of it but a trailing number, so a name with
			spaces ("sound\sfx\weapons\assault rifle\fire") can be named) */
			strncpy(name, commands[index].command + 7, sizeof(name) - 1);
			name[sizeof(name) - 1] = '\0';
			{
				char *last_space = strrchr(name, ' ');
				char *end;

				if (last_space && last_space[1] && (wanted = strtol(last_space + 1, &end, 10), !*end))
					*last_space = '\0';
				else
					wanted = 0;
			}
			tag_iterator_new(&iterator, 'snd!');
			while ((tag_index = tag_iterator_next(&iterator)) != NONE)
			{
				if (!_stricmp(tag_get_name(tag_index), name) && wanted-- == 0)
				{
					definition_index = tag_index;
					break;
				}
			}
			platform_log("test command: sound %s %s", commands[index].command + 7,
				definition_index != NONE ? "played" : "not in the map");
			if (definition_index != NONE)
				scripted_sound_new(definition_index, NONE, 1.f);
		}
		else
			hs_compile_and_evaluate(commands[index].command);
	}
	if (flamecam_active)
	{
		char line[120];
		boolean flaming_helmet_test_camera(char *line, int size, float distance, float angle);

		if (flaming_helmet_test_camera(line, (int)sizeof(line), flamecam[0], flamecam[1]))
			main_test_camera(line);
	}
	if (ridecam_active)
	{
		/* (@ridecam: the camera beside player P's vehicle, each frame) */
		struct data_iterator iterator;
		struct player_datum *player;

		data_iterator_new(&iterator, player_data);
		while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		{
			if (DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == ridecam_player && player->unit_index != NONE)
			{
				struct object_datum *object = object_get(player->unit_index);
				/* (aimed at the rider, from the way its vehicle faces) */
				real_point3d center = object->object.bounding_sphere_center;
				real facing, up;
				char line[160];

				while (object->object.parent_object_index != NONE)
					object = object_get(object->object.parent_object_index);
				center.z += ridecam[3];
				facing = (real)atan2(object->object.forward.j, object->object.forward.i) + DEGREES_TO_RADIANS(ridecam[1]);
				up = DEGREES_TO_RADIANS(ridecam[2]);
				snprintf(line, sizeof(line), "%f %f %f %f %f", center.x + ridecam[0] * cosine(facing) * cosine(up),
					center.y + ridecam[0] * sine(facing) * cosine(up), center.z + ridecam[0] * sine(up),
					RADIANS_TO_DEGREES(facing) + 180.0f, -ridecam[2]);
				main_test_camera(line);
			}
		}
	}
	if (pan_active)
	{
		/* (@pan: the camera turned by the yaw and pitch rates each tick) */
		char line[120];
		long ticks = game_time_get() - pan_start;

		snprintf(line, sizeof(line), "%f %f %f %f %f", pan[0], pan[1], pan[2], pan[3] + pan[5] * ticks, pan[4] + pan[6] * ticks);
		main_test_camera(line);
	}
}

struct main_test_bsp_switch_trigger_volume
{
	short trigger_volume_index;
	short source_structure_bsp_index;
	short destination_structure_bsp_index;
	short cutscene_flag_index;
};

/* (the trigger volume tests) a player's unit put at a point - one in a
vehicle, the vehicle it is in: a Banshee flown there (04a's ledge, 04b) */
static void main_test_move_player_unit(
	long unit_index,
	real_point3d const *point)
{
	long root = unit_index;
	int depth = 0;

	while (depth++ < 4 && object_get(root)->object.parent_object_index != NONE)
		root = object_get(root)->object.parent_object_index;
	if (root != unit_index)
		platform_log("test command: the player's vehicle %s moved there", tag_get_name(object_get(root)->definition_index));
	object_set_position(root, point, NULL, NULL);
	/* (and stopped: 04b's Banshee kept its flight's speed, left
	vol_arm_01_return before the mission's wait saw it, ten steps running) */
	if (root != unit_index)
	{
		struct object_datum *vehicle = object_get(root);

		vehicle->object.translational_velocity.i = vehicle->object.translational_velocity.j =
			vehicle->object.translational_velocity.k = 0.0f;
		vehicle->object.angular_velocity.i = vehicle->object.angular_velocity.j = vehicle->object.angular_velocity.k = 0.0f;
	}
}

static boolean main_test_trigger_volume(
	char const *name,
	boolean stand)
{
	struct scenario *scenario = global_scenario_get();
	short index;

	for (index = 0; index < scenario->trigger_volumes.count; index++)
	{
		struct scenario_trigger_volume *volume =
			TAG_BLOCK_GET_ELEMENT(&scenario->trigger_volumes, index, struct scenario_trigger_volume);
		real_point3d centre;
		struct data_iterator iterator;
		struct player_datum *player;

		if (strcmp(volume->name, name))
			continue;
		/* (a Halo 2 volume attached to an object's node: its middle where the
		node is now - 03b's Scarab -, as scenario.c tests it) */
		if (*(unsigned short const *)volume->unused == 0xB7B7)
		{
			real_matrix4x3 const *h2_trigger_volume_node_matrix(short trigger_volume_index);
			real_matrix4x3 const *node = h2_trigger_volume_node_matrix(index);
			real_matrix4x3 matrix;
			real_point3d middle = { volume->extents.i / 2.0f, volume->extents.j / 2.0f, volume->extents.k / 2.0f };

			if (!node)
			{
				platform_log("test command: %s's object is not there", name);
				return FALSE;
			}
			matrix4x3_from_point_and_vectors(&matrix, &volume->position, &volume->forward, &volume->up);
			matrix4x3_transform_point(&matrix, &middle, &centre);
			matrix4x3_transform_point(node, &centre, &centre);
			platform_log("test command: %s (on its object) at %.2f %.2f %.2f", name, centre.x, centre.y, centre.z);
			data_iterator_new(&iterator, player_data);
			while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
				if (player->unit_index != NONE)
					main_test_move_player_unit(player->unit_index, &centre);
			return TRUE;
		}
		if (volume->type == _scenario_trigger_volume_type_axis_aligned)
		{
			centre.x = (volume->bounds.x0 + volume->bounds.x1) / 2.0f;
			centre.y = (volume->bounds.y0 + volume->bounds.y1) / 2.0f;
			centre.z = (volume->bounds.z0 + volume->bounds.z1) / 2.0f;
		}
		else
		{
			real_matrix4x3 matrix;
			real_point3d middle = { volume->extents.i / 2.0f, volume->extents.j / 2.0f, volume->extents.k / 2.0f };

			matrix4x3_from_point_and_vectors(&matrix, &volume->position, &volume->forward, &volume->up);
			matrix4x3_transform_point(&matrix, &middle, &centre);
			/* (its middle outside the loaded BSP - a Halo 2 level's volumes
			reach over the seam into the next one -: the point nearest it
			in the volume, on a grid of 9 a side, that is in the BSP) */
			if (scenario_leaf_index_from_point(&centre) == NONE)
			{
				int i, j, k;
				real best = 1e30f;
				real_point3d found = centre;

				for (i = 1; i < 10; i++)
				{
					for (j = 1; j < 10; j++)
					{
						for (k = 1; k < 10; k++)
						{
							real_point3d local = { volume->extents.i * i / 10.0f, volume->extents.j * j / 10.0f,
								volume->extents.k * k / 10.0f };
							real_point3d world;
							real d;

							matrix4x3_transform_point(&matrix, &local, &world);
							d = (world.x - centre.x) * (world.x - centre.x) + (world.y - centre.y) * (world.y - centre.y) +
								(world.z - centre.z) * (world.z - centre.z);
							if (d < best && scenario_leaf_index_from_point(&world) != NONE)
							{
								best = d;
								found = world;
							}
						}
					}
				}
				centre = found;
			}
		}
		/* ("@tvs name": a place to stand in it - over a floor, with room
		for a unit above it - nearest its middle, rather than the middle,
		which can be in a wall or the air: the campaign playthroughs) */
		/* (a player in a vehicle - a Banshee - is put at its middle) */
		if (stand && local_player_get_player_index(0) != NONE &&
			player_get(local_player_get_player_index(0))->unit_index != NONE &&
			object_get(player_get(local_player_get_player_index(0))->unit_index)->object.parent_object_index != NONE)
		{
			stand = FALSE;
		}
		if (stand)
		{
			int i, j, k;
			real best = 1e30f;
			real_point3d found = centre;
			boolean any = FALSE;

			for (i = 1; i < 10; i++)
			{
				for (j = 1; j < 10; j++)
				{
					for (k = 1; k < 10; k++)
					{
						real_point3d world;
						real_vector3d down = { 0.0f, 0.0f, -4.0f }, up = { 0.0f, 0.0f, 1.8f };
						struct collision_result collision;
						real d;

						if (volume->type == _scenario_trigger_volume_type_axis_aligned)
						{
							world.x = volume->bounds.x0 + (volume->bounds.x1 - volume->bounds.x0) * i / 10.0f;
							world.y = volume->bounds.y0 + (volume->bounds.y1 - volume->bounds.y0) * j / 10.0f;
							world.z = volume->bounds.z0 + (volume->bounds.z1 - volume->bounds.z0) * k / 10.0f;
						}
						else
						{
							real_matrix4x3 matrix;
							real_point3d local = { volume->extents.i * i / 10.0f, volume->extents.j * j / 10.0f,
								volume->extents.k * k / 10.0f };

							matrix4x3_from_point_and_vectors(&matrix, &volume->position, &volume->forward, &volume->up);
							matrix4x3_transform_point(&matrix, &local, &world);
						}
						d = (world.x - centre.x) * (world.x - centre.x) + (world.y - centre.y) * (world.y - centre.y) +
							(world.z - centre.z) * (world.z - centre.z);
						if (d >= best || scenario_leaf_index_from_point(&world) == NONE ||
							!collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit),
								&world, &down, NONE, &collision) || collision.plane.n.k < 0.7f)
						{
							continue;
						}
						world = collision.point;
						world.z += 0.15f;
						if (collision_test_vector(FLAG(_collision_test_structure_bit), &world, &up, NONE, &collision))
							continue;
						world.z -= 0.1f;
						/* (the unit's middle must be in the volume for
						volume_test_objects; else a little higher. A Halo 2
						biped's middle is its pelvis, about 0.35 over its feet
						- the H2EK tag test reads a player on 03a's floor at
						-8.7 outside tv_e12_cov_inf0_5_begin, whose bottom is
						0.42 over it -, Halo CE's about 0.6) */
						{
							real_point3d middle = world;
							boolean h2_rules_level(void);

							middle.z += h2_rules_level() ? 0.3f : 0.6f;
							if (!scenario_trigger_volume_test_point(index, &middle))
							{
								middle.z += 0.5f;
								if (!scenario_trigger_volume_test_point(index, &middle))
									continue;
								world.z += 0.5f;
							}
						}
						best = d;
						found = world;
						any = TRUE;
					}
				}
			}
			if (any)
				centre = found;
		}
		platform_log("test command: %s at %.2f %.2f %.2f", name, centre.x, centre.y, centre.z);
		data_iterator_new(&iterator, player_data);
		while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
			if (player->unit_index != NONE)
				main_test_move_player_unit(player->unit_index, &centre);
		return scenario_leaf_index_from_point(&centre) != NONE;
	}
	platform_log("test command: no trigger volume %s", name);
	return FALSE;
}

/* how many switches lead from BSP `from` to BSP `to` (0 the same, 99 none) */
static short main_test_bsp_distance(
	struct scenario *scenario,
	short from,
	short to)
{
	unsigned long reached = 1UL << from;
	short steps, n;

	for (steps = 0; steps < 16; steps++)
	{
		unsigned long next = reached;

		if (reached & (1UL << to))
			return steps;
		for (n = 0; n < scenario->bsp_switch_trigger_volumes.count; n++)
		{
			struct main_test_bsp_switch_trigger_volume *v = TAG_BLOCK_GET_ELEMENT(&scenario->bsp_switch_trigger_volumes, n,
				struct main_test_bsp_switch_trigger_volume);

			if (v->source_structure_bsp_index >= 0 && v->source_structure_bsp_index < 32 && (reached & (1UL << v->source_structure_bsp_index)) &&
				v->destination_structure_bsp_index >= 0 && v->destination_structure_bsp_index < 32)
			{
				next |= 1UL << v->destination_structure_bsp_index;
			}
		}
		if (next == reached)
			break;
		reached = next;
	}
	return 99;
}

/* whether switch volumes lead from BSP `from` to BSP `to` (in any number
of switches) */
static boolean main_test_bsp_reaches(
	struct scenario *scenario,
	short from,
	short to)
{
	unsigned long reached = 1UL << from, before = 0;
	short n;

	while (reached != before && !(reached & (1UL << to)))
	{
		before = reached;
		for (n = 0; n < scenario->bsp_switch_trigger_volumes.count; n++)
		{
			struct main_test_bsp_switch_trigger_volume *v = TAG_BLOCK_GET_ELEMENT(&scenario->bsp_switch_trigger_volumes, n,
				struct main_test_bsp_switch_trigger_volume);

			if (v->source_structure_bsp_index >= 0 && v->source_structure_bsp_index < 32 && (reached & (1UL << v->source_structure_bsp_index)) &&
				v->destination_structure_bsp_index >= 0 && v->destination_structure_bsp_index < 32)
			{
				reached |= 1UL << v->destination_structure_bsp_index;
			}
		}
	}
	return (reached & (1UL << to)) != 0;
}

/* whether a trigger volume has a point in the loaded structure BSP (one
attached to an object: wherever the object is) */
static boolean main_test_volume_in_loaded_bsp(
	struct scenario_trigger_volume const *volume)
{
	int i, j, k;
	real_matrix4x3 matrix;

	if (*(unsigned short const *)volume->unused == 0xB7B7 || volume->type == _scenario_trigger_volume_type_axis_aligned)
		return TRUE;
	matrix4x3_from_point_and_vectors(&matrix, &volume->position, &volume->forward, &volume->up);
	for (i = 1; i < 10; i += 2)
	{
		for (j = 1; j < 10; j += 2)
		{
			for (k = 1; k < 10; k += 2)
			{
				real_point3d local = { volume->extents.i * i / 10.0f, volume->extents.j * j / 10.0f, volume->extents.k * k / 10.0f };
				real_point3d world;

				matrix4x3_transform_point(&matrix, &local, &world);
				if (scenario_leaf_index_from_point(&world) != NONE)
					return TRUE;
			}
		}
	}
	return FALSE;
}

static boolean main_test_ends_with(char const *text, char const *end)
{
	size_t a = strlen(text), b = strlen(end);

	return a >= b && !strcmp(text + a - b, end);
}

/* (@autoplay) a step toward structure BSP `wanted`: the switch trigger from
the loaded BSP one step nearer pulled, or - none reaching it - switched to it,
as the levels' own cheat scripts do */
static void main_test_autoplay_toward_bsp(
	struct scenario *scenario,
	short wanted,
	char const *why)
{
	short n, nth = 0;
	boolean h2_scripts_level(void);

	/* (a Halo CE level: straight there - its switches are its scripts' own,
	and a switch trigger's BSP on the way (c10's 4 for 5) left the next step
	to pull elsewhere) */
	if (!h2_scripts_level_fast() && wanted >= 0 && wanted < scenario->structure_bsp_references.count)
	{
		/* (a switch trigger from here straight to it: that one - c40's
		volumes are only right with the BSP its own trigger loads) */
		for (n = 0; n < scenario->bsp_switch_trigger_volumes.count; n++)
		{
			struct main_test_bsp_switch_trigger_volume *direct = TAG_BLOCK_GET_ELEMENT(
				&scenario->bsp_switch_trigger_volumes, n, struct main_test_bsp_switch_trigger_volume);

			if (direct->source_structure_bsp_index == global_structure_bsp_index_get() &&
				direct->destination_structure_bsp_index == wanted)
				break;
		}
		if (n == scenario->bsp_switch_trigger_volumes.count)
		{
			platform_log("autoplay: %s waits for BSP %d: no switch trigger from here straight to it: switched to it (Halo CE level)",
				why, (int)wanted);
			scenario_switch_structure_bsp(wanted);
			return;
		}
		n = 0;
	}
	for (n = 0; n < scenario->bsp_switch_trigger_volumes.count; n++)
	{
		struct main_test_bsp_switch_trigger_volume *switch_volume = TAG_BLOCK_GET_ELEMENT(
			&scenario->bsp_switch_trigger_volumes, n, struct main_test_bsp_switch_trigger_volume);

		if (switch_volume->source_structure_bsp_index != global_structure_bsp_index_get())
			continue;
		/* (the switch one step nearer to it: no going back and forth) */
		if (main_test_bsp_distance(scenario, switch_volume->destination_structure_bsp_index, wanted) <
			main_test_bsp_distance(scenario, global_structure_bsp_index_get(), wanted))
		{
			char arguments[32];

			snprintf(arguments, sizeof(arguments), "0 %d", nth);
			platform_log("autoplay: %s waits for BSP %d: switch trigger %s (to %d)", why, wanted,
				arguments, switch_volume->destination_structure_bsp_index);
			main_test_bsp_switch_trigger(arguments);
			return;
		}
		nth++;
	}
	if (wanted >= 0 && wanted < scenario->structure_bsp_references.count)
	{
		platform_log("autoplay: %s waits for BSP %d, which no switch volume reaches: switched to it", why, wanted);
		scenario_switch_structure_bsp(wanted);
	}
	return;
}

/* (@autoplay) the structure BSP a trigger volume outside the loaded one is
likely in: of the BSP switch volume nearest it, the side that is not loaded
(NONE: none) */
static short main_test_autoplay_volume_bsp(
	struct scenario *scenario,
	real_point3d const *centre,
	unsigned long not_here)
{
	short n, best = NONE;
	real best_distance = 1.0e18f;

	for (n = 0; n < scenario->bsp_switch_trigger_volumes.count; n++)
	{
		struct main_test_bsp_switch_trigger_volume *switch_volume = TAG_BLOCK_GET_ELEMENT(
			&scenario->bsp_switch_trigger_volumes, n, struct main_test_bsp_switch_trigger_volume);
		struct scenario_trigger_volume *trigger;
		real d;

		if (switch_volume->trigger_volume_index < 0 || switch_volume->trigger_volume_index >= scenario->trigger_volumes.count)
			continue;
		trigger = TAG_BLOCK_GET_ELEMENT(&scenario->trigger_volumes, switch_volume->trigger_volume_index,
			struct scenario_trigger_volume);
		d = distance_squared3d(&trigger->position, centre);
		if (d < best_distance)
		{
			short side = switch_volume->destination_structure_bsp_index != global_structure_bsp_index_get() ?
				switch_volume->destination_structure_bsp_index : switch_volume->source_structure_bsp_index;

			/* (a side already found not to hold it: not this switch's - a
			volume in neither of its BSPs, 01b's tv_elv_enter in BSP 3 nearest
			the 0-2 switch, sent the player 0, 2, 0, 2... for good) */
			if (side >= 0 && side < 32 && (not_here & (1UL << side)))
				continue;
			best_distance = d;
			best = side;
		}
	}
	if (best == global_structure_bsp_index_get())
		best = NONE;
	/* (none, once it was found outside some: the first BSP not yet found
	without it) */
	for (n = 0; not_here && best == NONE && n < scenario->structure_bsp_references.count && n < 32; n++)
	{
		if (n != global_structure_bsp_index_get() && !(not_here & (1UL << n)))
			best = n;
	}
	return best;
}

/* (@autoplay) a command for the test list, run `delay` ticks from now */
static void main_test_inject(
	char const *command,
	long delay)
{
	if (main_test_injected_count < NUMBEROF(main_test_injected))
	{
		main_test_injected[main_test_injected_count].delay = delay;
		strncpy(main_test_injected[main_test_injected_count].command, command,
			sizeof(main_test_injected[0].command) - 1);
		main_test_injected[main_test_injected_count].command[sizeof(main_test_injected[0].command) - 1] = 0;
		main_test_injected_count++;
	}
}

#if !defined(HALO_RELEASE) && !defined(HALO_VITA)
/* (the test range's: a test command run a tick on) */
void h2_range_inject(
	char const *command,
	long delay)
{
	main_test_inject(command, delay);
}
#endif

/* (@autoplay: the three boss levels' fights, which the levels' scripts wait
on and the general rules do not reach; harness only) returns TRUE when it took
the step. 04b: the Heretic Leader's shield (his thread waits on it): the player
a ranged weapon when he holds only a sword or a hammer. 08b: tv_boss_platform
(e13_main waits there for the player) stood in first and then kept, instead of
the e1 threads' volumes. 05b: Regret (temple_center_start waits on his deaths):
his gravity throne's seat boarded as the player's action does, again every
step, and the action pressed to board */
static boolean main_test_boss_fight_seen;

#if !defined(HALO_VITA) && !defined(HALO_RELEASE)
/* port: (HALO_TEST_DRIVE=1) a driven player: the pad and the look alone - no
deathless, no teleport, no kills. It aims at the nearest enemy in sight and fires,
walks Halo 2's walking mesh to the volume the mission's own threads wait on, jumps
when it stops getting anywhere, and logs what it is doing: what would stop a human */
static void main_test_drive(
	void)
{
	long hs_runtime_waited_volumes(short *volumes, char const **scripts, long maximum);
	boolean h2_ai_test_route(real_point3d const *from, real_point3d const *to, real_point3d *next);
	void test_input_hold_pad(float lx, float ly, float rx, float ry, int trigger, int reads);
	static long last_time = -1000, progress_time;
	static real_point3d progress_at;
	static long last_report;
	static long deaths, unit_seen = NONE;
	long player_index = local_player_get_player_index(0);
	struct player_datum *player = player_index != NONE ? player_get(player_index) : NULL;
	struct object_datum *unit = player && player->unit_index != NONE ? object_try_and_get(player->unit_index) : NULL;
	long now = game_time_get();
	real_point3d eye, goal = { 0.f, 0.f, 0.f }, next = { 0.f, 0.f, 0.f };
	short volumes[64];
	char const *scripts[64];
	long count, k, enemy = NONE;
	real best = 25.f * 25.f;
	real yaw, stick_x = 0.f, stick_y = 0.f;
	int buttons = 0;
	char const *goal_name = "(enemy)";
	boolean have_goal = FALSE;
	struct object_iterator iterator;
	struct object_datum *object;

	if (!game_in_progress() || !player)
		return;
	if (now < last_time)
		last_time = now - 1000;
	if (now - last_time < 4)
		return;
	last_time = now;
	if (!unit || TEST_FLAG(unit->object.damage_flags, _object_dead_bit))
	{
		if (unit_seen != NONE)
		{
			deaths++;
			platform_log("drive: the player died at tick %ld (%ld deaths)", now, deaths);
			unit_seen = NONE;
		}
		return;
	}
	unit_seen = player->unit_index;
	if (cinematic_in_progress())
		return;
	object_get_origin(player->unit_index, &eye);
	eye.z += 0.6f;
	/* (the nearest enemy in sight) */
	object_iterator_new(&iterator, _object_mask_biped, 0);
	while ((object = object_iterator_next(&iterator)) != NULL)
	{
		real_vector3d d;
		real squared;

		if (iterator.index == player->unit_index || TEST_FLAG(object->object.damage_flags, _object_dead_bit) ||
			!game_team_is_enemy((short)player->team_index, object->object.owner_team_index))
		{
			continue;
		}
		vector_from_points3d(&eye, &object->object.bounding_sphere_center, &d);
		squared = magnitude_squared3d(&d);
		if (squared < best)
		{
			struct collision_result collision;

			if (!collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit), &eye, &d, NONE, &collision))
			{
				best = squared;
				enemy = iterator.index;
			}
		}
	}
	/* (what the mission waits on: its own threads' volumes, the housekeeping last) */
	count = hs_runtime_waited_volumes(volumes, scripts, 64);
	{
		real nearest = 1.0e12f;

		for (k = 0; k < count; k++)
		{
			struct scenario_trigger_volume *volume;
			real_matrix4x3 matrix;
			real_point3d middle, centre;
			real squared;

			/* (a BSP or vehicle wait: no volume) */
			if (volumes[k] < 0 || !scripts[k])
				continue;
			if (strstr(scripts[k], "music") || strstr(scripts[k], "breadcrumb") || strstr(scripts[k], "kill") || strstr(scripts[k], "flavor") ||
				strstr(scripts[k], "_amb") || strstr(scripts[k], "dialog") || strstr(scripts[k], "reminder"))
			{
				continue;
			}
			volume = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->trigger_volumes, volumes[k], struct scenario_trigger_volume);
			middle.x = volume->extents.i / 2.0f, middle.y = volume->extents.j / 2.0f, middle.z = volume->extents.k / 2.0f;
			matrix4x3_from_point_and_vectors(&matrix, &volume->position, &volume->forward, &volume->up);
			matrix4x3_transform_point(&matrix, &middle, &centre);
			squared = distance_squared3d(&centre, &unit->object.position);
			if (strstr(volume->name, "mission_end"))
				squared += 1.0e9f;
			if (squared > 9.0f && squared < nearest)
			{
				nearest = squared;
				goal = centre;
				goal_name = volume->name;
				have_goal = TRUE;
			}
		}
	}
	if (!have_goal && enemy != NONE)
	{
		goal = object_get(enemy)->object.bounding_sphere_center;
		have_goal = TRUE;
	}
	yaw = player_control_get(0)->desired_angles.yaw;
	if (have_goal)
	{
		real dx, dy, angle, length;

		if (!h2_ai_test_route(&unit->object.position, &goal, &next))
		{
			next = goal;
			goal_name = "(no route)";
		}
		dx = next.x - unit->object.position.x;
		dy = next.y - unit->object.position.y;
		length = (real)sqrt(dx * dx + dy * dy);
		/* (a route that ends here - a ledge the mesh does not leave -: straight on) */
		if (length < 1.0f)
		{
			next = goal;
			dx = next.x - unit->object.position.x;
			dy = next.y - unit->object.position.y;
			length = (real)sqrt(dx * dx + dy * dy);
		}
		if (length > 0.05f)
		{
			angle = (real)atan2(dy, dx);
			if (enemy == NONE)
			{
				player_control_get(0)->desired_angles.yaw = angle < 0.f ? angle + 2.f * _pi : angle;
				player_control_get(0)->desired_angles.pitch = 0.f;
				yaw = angle;
			}
			stick_y = (real)cos(angle - yaw);
			stick_x = (real)sin(yaw - angle);
		}
	}
	if (enemy != NONE)
	{
		real_vector3d d;

		vector_from_points3d(&eye, &object_get(enemy)->object.bounding_sphere_center, &d);
		if (normalize3d(&d) > 0.f && valid_real_normal3d(&d))
		{
			real angle = (real)atan2(d.j, d.i);

			player_control_get(0)->desired_angles.yaw = angle < 0.f ? angle + 2.f * _pi : angle;
			player_control_get(0)->desired_angles.pitch = (real)asin(PIN(d.k, -0.98f, 0.98f));
			buttons |= 1;
		}
	}
	/* (getting nowhere for 2 s, and no one to fight: a jump, a step aside) */
	if (distance_squared3d(&progress_at, &unit->object.position) > 1.f)
	{
		progress_at = unit->object.position;
		progress_time = now;
	}
	else if (now - progress_time > 60 && enemy == NONE)
	{
		buttons |= 8;
		if ((now / 60) & 1)
			stick_x = stick_x > 0.f ? -1.f : 1.f;
	}
	test_input_hold_pad(stick_x, stick_y, 0.f, 0.f, buttons, 5);
	if (now - last_report >= 300 || now < last_report)
	{
		last_report = now;
		platform_log("drive: tick %ld at %.1f %.1f %.1f bsp %d next %.1f %.1f goal %s (%.1f %.1f %.1f) shield %.2f body %.2f enemy %s, stopped %ld ticks, deaths %ld",
			now, unit->object.position.x, unit->object.position.y, unit->object.position.z, (int)global_structure_bsp_index, next.x, next.y, goal_name,
			have_goal ? goal.x : 0.f, have_goal ? goal.y : 0.f, have_goal ? goal.z : 0.f, unit->object.shield_vitality, unit->object.body_vitality,
			enemy != NONE ? tag_get_name(object_get(enemy)->definition_index) : "none", now - progress_time, deaths);
	}
}
#endif

static boolean main_test_autoplay_boss(
	void)
{
	long hs_runtime_waits_for_text(char const *needle);
	boolean h2_scripts_level(void);
	static unsigned long generation = (unsigned long)-1;
	static boolean platform_reached;
	static short cinematic_steps;
	char const *level;
	long player_index = local_player_get_player_index(0);

	if (generation != main_test_maps_loaded)
	{
		generation = main_test_maps_loaded;
		platform_reached = FALSE;
	}
	/* (04b: the boss fight's two cinematics, outro1 and outro2, hide the players and end by
	a revert; a step into another BSP in them - breadcrumb volumes - kills the unit) */
	if (h2_scripts_level_fast() && strstr(tag_get_name(global_scenario_index), "04b_floodlab") && cinematic_in_progress())
	{
		/* (only for as long as those take: a cinematic that does not end is stepped through) */
		if (cinematic_steps++ < 6)
			return TRUE;
	}
	else
		cinematic_steps = 0;
	if (h2_scripts_level_fast() && player_index != NONE && (player_get(player_index)->unit_index == NONE ||
		object_try_and_get(player_get(player_index)->unit_index) == NULL))
	{
		platform_log("autoplay: the player has no unit (respawn timer %ld, dead unit %lx, unit %lx)",
			(long)player_get(player_index)->respawn_timer, (unsigned long)player_get(player_index)->dead_unit_index,
			(unsigned long)player_get(player_index)->unit_index);
	}
	if (!h2_scripts_level_fast() || player_index == NONE || player_get(player_index)->unit_index == NONE ||
		object_try_and_get(player_get(player_index)->unit_index) == NULL)
	{
		return FALSE;
	}
	level = tag_get_name(global_scenario_index);
	/* (06a's last waves: at the Covenant camp, in BSP 2, whatever a housekeeping
	volume last asked for - the Flood of an unloaded BSP cannot be fought) */
	if (strstr(level, "06a_sentinelwalls") && hs_runtime_waits_for_text("g_qz_cov_def_spawn"))
	{
		if (global_structure_bsp_index != 2)
			hs_compile_and_evaluate("(begin (switch_bsp 2) (object_teleport (player0) cov_defense_a))");
		else
			hs_compile_and_evaluate("(ai_kill qz_cov_def_flood)");
		return TRUE;
	}
	/* (04b's end: the Heretic Leader dead; @fight does not chase him) */
	if (strstr(level, "04b_floodlab") && main_test_boss_fight_seen && hs_runtime_waits_for_text("(= (ai_living_count"))
	{
		struct object_iterator iterator;
		struct object_datum *object;

		object_iterator_new(&iterator, _object_mask_biped, 0);
		while ((object = object_iterator_next(&iterator)) != NULL)
		{
			if (strstr(tag_get_name(object->definition_index), "heretic_") && !TEST_FLAG(object->object.damage_flags, _object_dead_bit))
			{
				platform_log("autoplay: %s killed", tag_get_name(object->definition_index));
				unit_kill(iterator.index);
			}
		}
		return TRUE;
	}
	/* (same: past the cable room the volume is not one a player walks to) */
	if (strstr(level, "04b_floodlab") && hs_runtime_waits_for_text("vol_hangar_cutscene_start"))
		hs_compile_and_evaluate("(set in_cable_room false)");
	if (strstr(level, "04b_floodlab") && hs_runtime_waits_for_text("(object_get_shield (list_get"))
	{
		/* (a player who left the cable room by a teleport never set this: its suck
		killer goes on destroying what is in a volume over the hangar - the player) */
		hs_compile_and_evaluate("(set in_cable_room false)");
		/* (the fight's harness: @fight shoots what is nearest, not the one hl_respawner
		reads - after a while, as for a health waited on, put at no shield) */
		{
			static short boss_steps;

			if (++boss_steps > 16)
			{
				main_test_boss_fight_seen = TRUE;
				platform_log("autoplay: the Heretic Leader's shield put down");
				{
					struct object_iterator iterator;
					struct object_datum *object;

					object_iterator_new(&iterator, _object_mask_biped, 0);
					while ((object = object_iterator_next(&iterator)) != NULL)
					{
						if (strstr(tag_get_name(object->definition_index), "heretic_") && !strstr(tag_get_name(object->definition_index), "grunt"))
						{
							object->object.shield_vitality = 0.f;
							object->object.shield_stun_ticks = 300;
						}
					}
				}
			}
		}
		struct unit_datum *unit = unit_get(player_get(player_index)->unit_index);
		short slot;
		boolean ranged = FALSE;

		for (slot = 0; slot < MAXIMUM_WEAPONS_PER_UNIT; slot++)
		{
			if (unit->unit.weapon_object_indices[slot] != NONE &&
				object_try_and_get(unit->unit.weapon_object_indices[slot]))
			{
				char const *weapon = tag_get_name(object_get(unit->unit.weapon_object_indices[slot])->definition_index);

				if (!strstr(weapon, "sword") && !strstr(weapon, "blade") && !strstr(weapon, "hammer") && !strstr(weapon, "melee"))
					ranged = TRUE;
			}
		}
		/* (the weapon in hand decides: an empty rifle in the other slot is no help) */
		if (unit->unit.current_weapon_index >= 0 && unit->unit.weapon_object_indices[unit->unit.current_weapon_index] != NONE &&
			object_try_and_get(unit->unit.weapon_object_indices[unit->unit.current_weapon_index]))
		{
			char const *held = tag_get_name(object_get(unit->unit.weapon_object_indices[unit->unit.current_weapon_index])->definition_index);

			ranged = !strstr(held, "sword") && !strstr(held, "blade") && !strstr(held, "hammer");
		}
		if (!ranged && unit->object.parent_object_index == NONE)
		{
			platform_log("autoplay: the Heretic Leader's shield is waited for and the player holds only melee: a plasma rifle");
			main_test_inject("@weapon 0 plasma_rifle", 1);
		}
		/* (the player stays in the fight: a step to a volume elsewhere switched the
		BSP from under it - s8's run lost the player's unit there, and the fight
		never ended) */
		return TRUE;
	}
	/* (04a: the mission waits for the player in a seat of a squad's starting-location
	vehicle - the ledge Banshees; the nearest empty Banshee, its pilot's seat) */
	if (strstr(level, "04a_gasgiant") && hs_runtime_waits_for_text("ai_vehicle_get_from_starting_location"))
	{
		struct object_iterator iterator;
		struct object_datum *object, *player_unit = object_get(player_get(player_index)->unit_index);
		long nearest = NONE;
		real nearest_distance = 1.0e9f;

		if (player_unit->object.parent_object_index == NONE)
		{
			long child;

			/* (the two Banshees the script names first: the third on the ledge, ledge_banshees_01/center, is the
			Heretic Leader's - it stays there because the harness's fight kills him before he flies off in it -
			and the mission's (vehicle_test_seat (ai_vehicle_get_from_starting_location ledge_banshees_01/left|right)
			..) is never true in that one. "Nearest" picked it whenever the player stood 0.2 m closer to it.
			HALO_H2_RUN_NEAREST_BANSHEE=1: the nearest, as before) */
			if (!HALO_ENV_ONCE("HALO_H2_RUN_NEAREST_BANSHEE"))
			{
				static char const *const sides[2] = { "left", "right" };
				short side;

				for (side = 0; side < 2; side++)
				{
					long h2_ai_harness_location_vehicle(char const *squad_name, char const *location_name);
					long vehicle = h2_ai_harness_location_vehicle("ledge_banshees_01", sides[side]);
					struct unit_definition const *definition;
					short seat;
					boolean entered = FALSE;

					if (vehicle == NONE || TEST_FLAG(object_get(vehicle)->object.damage_flags, _object_dead_bit))
						continue;
					definition = (struct unit_definition const *)tag_get('vehi', object_get(vehicle)->definition_index);
					for (seat = 0; definition && seat < definition->unit.seats.count && !entered; seat++)
						entered = unit_enter_seat(player_get(player_index)->unit_index, vehicle, seat);
					platform_log("autoplay: the mission waits for the player in a starting-location vehicle's seat: ledge_banshees_01/%s %s",
						sides[side], entered ? "entered" : "not entered");
					if (entered)
						return TRUE;
				}
			}
			object_iterator_new(&iterator, _object_mask_vehicle, 0);
			while ((object = object_iterator_next(&iterator)) != NULL)
			{
				real d = distance_squared3d(&object->object.position, &player_unit->object.position);
				boolean manned = FALSE;

				for (child = object->object.first_child_object_index; child != NONE;
					child = object_get(child)->object.next_object_index)
				{
					if (object_get(child)->object.type == _object_type_biped &&
						!TEST_FLAG(object_get(child)->object.damage_flags, _object_dead_bit))
						manned = TRUE;
				}
				platform_log("autoplay: vehicle %s at %.0f m%s%s", tag_get_name(object->definition_index),
					(double)sqrtf(d), manned ? ", manned" : "", TEST_FLAG(object->object.damage_flags, _object_dead_bit) ? ", dead" : "");
				if (strstr(tag_get_name(object->definition_index), "banshee") && !manned &&
					!TEST_FLAG(object->object.damage_flags, _object_dead_bit) && d < nearest_distance)
				{
					nearest_distance = d;
					nearest = iterator.index;
				}
			}
			if (nearest != NONE)
			{
				struct unit_definition const *definition = (struct unit_definition const *)tag_get('vehi',
					object_get(nearest)->definition_index);
				short seat;
				boolean entered = FALSE;

				for (seat = 0; definition && seat < definition->unit.seats.count && !entered; seat++)
					entered = unit_enter_seat(player_get(player_index)->unit_index, nearest, seat);
				platform_log("autoplay: the mission waits for the player in a starting-location vehicle's seat: %s %s (%.1f m)",
					tag_get_name(object_get(nearest)->definition_index), entered ? "entered" : "not entered",
					(double)sqrtf(nearest_distance));
				return entered;
			}
		}
		return FALSE;
	}
	if (strstr(level, "08b_deltacontrol"))
	{
		if (hs_runtime_waits_for_text("tv_boss_platform") || platform_reached)
		{
			/* (once there it is kept: the fight is what is played) */
			/* (and again whenever the fight's loop waits for it: each of
			its cycles does - 08b stood there once and waited 4 minutes) */
			if (!platform_reached || hs_runtime_waits_for_text("tv_boss_platform"))
			{
				platform_reached = TRUE;
				platform_log("autoplay: tv_boss_platform is waited for: stood there (the boss fight)");
				main_test_inject("@tvs tv_boss_platform", 1);
			}
			return TRUE;
		}
		/* (e7's scarab loop - it rears back, then waits for the Brutes dead and BSP 0 -
		is left in the wrong BSP by the BSP waits of the threads that watch every BSP:
		back to BSP 0 while e8 is waited for) */
		/* (not while it waits for Johnson aboard: tv_e7_on_ledge, the general rules') */
		if (hs_runtime_waits_for_text("g_e8_started") && !hs_runtime_waits_for_text("g_e7_mars_johnson_aboard"))
		{
			/* (the loop's own wait: the Scarab's rear-back / rear-idle
			animation - device_animate_position scarab 1 over 2.3 / 4 s - to
			reach position 1. Its position logged each step (does the
			animation move it?); after three steps at the same position it is
			put at 1, as the animation's end would) */
			if (hs_runtime_waits_for_text("(device_get_position"))
			{
				static long same_steps;
				static real last_position = -1.0f;
				struct scenario *scenario = global_scenario_get();
				short name;

				for (name = 0; name < scenario->object_names.count; name++)
				{
					if (!strcmp(TAG_BLOCK_GET_ELEMENT(&scenario->object_names, name, struct scenario_object_name)->name, "scarab"))
						break;
				}
				if (name < scenario->object_names.count && object_index_from_name_index(name) != NONE)
				{
					long scarab = object_index_from_name_index(name);
					real position = device_get_position(scarab);

					same_steps = position == last_position ? same_steps + 1 : 0;
					last_position = position;
					platform_log("autoplay: e7's scarab loop waits for the Scarab's position 1: it is %.3f (%ld steps the same)",
						(double)position, same_steps);
					if (same_steps >= 3)
					{
						platform_log("autoplay: the Scarab's position stays %.3f: device_set_position_immediate scarab 1",
							(double)position);
						hs_compile_and_evaluate("device_set_position_immediate scarab 1");
						same_steps = 0;
					}
				}
			}
			if (global_structure_bsp_index_get() != 0)
			{
				platform_log("autoplay: e8 is waited for (e7's scarab loop) and BSP %d is loaded: back to BSP 0",
					(int)global_structure_bsp_index_get());
				main_test_autoplay_toward_bsp(global_scenario_get(), 0, "e7's scarab loop");
			}
			else
			{
				/* (kept in BSP 0 - the loop waits for the Brutes dead and a safe save - and the enemies cleared) */
				struct player_datum *player = player_get(player_index);
				struct object_iterator iterator;
				struct object_datum *object;
				long killed = 0;

				object_iterator_new(&iterator, _object_mask_biped, 0);
				while ((object = object_iterator_next(&iterator)) != NULL)
				{
					if (iterator.index != player->unit_index && !TEST_FLAG(object->object.damage_flags, _object_dead_bit) &&
						game_team_is_enemy((short)player->team_index, object->object.owner_team_index))
					{
						unit_kill(iterator.index);
						killed++;
					}
				}
				/* (the Brutes by name too: the units killed above stay up while the AI holds them) */
				hs_compile_and_evaluate("ai_kill e7_pro");
				hs_compile_and_evaluate("ai_kill e7_cov");
				platform_log("autoplay: e8 is waited for (e7's scarab loop), BSP 0 kept: %ld enemies killed, e7_pro and e7_cov ai_kill", killed);
			}
			return TRUE;
		}
		return FALSE;
	}
	if (strstr(level, "05b_deltatowers") && hs_runtime_waits_for_text("regret_times_dead"))
	{
		struct object_iterator iterator;
		struct object_datum *object;
		boolean throne = FALSE;

		object_iterator_new(&iterator, _object_mask_vehicle, 0);
		while ((object = object_iterator_next(&iterator)) != NULL)
		{
			if (strstr(tag_get_name(object->definition_index), "gravity_throne"))
				throne = TRUE;
		}
		if (throne)
		{
			short n;

			platform_log("autoplay: Regret is waited for: the player on the gravity throne's boarding seat, the action pressed");
			main_test_inject("@board 0 gravity_throne 1", 1);
			for (n = 0; n < 16; n++)
			{
				char command[48];

				snprintf(command, sizeof(command), "@aim pad 0 0 0 0 16 2");
				main_test_inject(command, 20 + n * 25);
			}
			return TRUE;
		}
	}
	return FALSE;
}

/* (@autoplay and the campaign harness) the team the first local player
fights for: a Halo 2 level's player's team; a Halo CE campaign player's
unit's own (the player's team there is the multiplayer one: 0, against
which a10's crew were "enemies") */
static short main_test_player_team(
	struct player_datum *player)
{
	boolean h2_scripts_level(void);

	if (!h2_scripts_level_fast() && player->unit_index != NONE)
		return object_get(player->unit_index)->object.owner_team_index;
	return (short)player->team_index;
}

/* (the same) whether a team is one the harness kills: an enemy of the
player's - on a Halo CE level never the player's or the humans' team (1, 2):
its allegiance table holds only each team's own until a script's
ai_allegiance, and a10's crew read as enemies */
/* (the harness kills an enemy the player is not fighting: its grenades dropped and live would blow up beside
the friendlies - a50's captain died of the return wave's grenades, then game_lost looped) */
static void main_test_harness_kill_unit(
	long unit_index)
{
	struct unit_datum *unit = unit_get(unit_index);
	short g;

	for (g = 0; g < NUMBER_OF_UNIT_GRENADE_TYPES; g++)
		unit->unit.grenade_counts[g] = 0;
	unit_kill(unit_index);
}

static boolean main_test_is_enemy(
	short player_team,
	short team)
{
	boolean h2_scripts_level(void);

	if (!h2_scripts_level_fast() && (team == 1 || team == 2))
		return FALSE;
	return game_team_is_enemy(player_team, team);
}

#if defined(HALO_LINUX) && !defined(HALO_RELEASE)
/* (the campaign harness on a Halo CE level) the living enemies of the
player's team in a Halo CE ai reference - an encounter, platoon or squad a
sleeping script waits to be few - killed; one killed before that did not die
(a scripted cannot-die actor) left alone */
static short main_test_ce_kill_enemies(
	long ai_reference,
	short player_team)
{
	struct ai_script_actor_reference_iterator iterator;
	struct actor_datum *actor;
	static long tried[64];
	static int tried_next;
	short killed = 0;

	if (ai_reference == NONE)
		return 0;
	ai_index_actor_iterator_new(ai_reference, &iterator);
	while ((actor = ai_index_actor_iterator_next(&iterator)) != NULL)
	{
		struct object_datum *object = actor->meta.unit_index != NONE ? object_try_and_get(actor->meta.unit_index) : NULL;
		int t;

		if (!object || TEST_FLAG(object->object.damage_flags, _object_dead_bit) ||
			!main_test_is_enemy(player_team, object->object.owner_team_index))
			continue;
		for (t = 0; t < 64 && tried[t] != actor->meta.unit_index; t++)
			;
		if (t < 64)
			continue;
		tried[tried_next++ % 64] = actor->meta.unit_index;
		main_test_harness_kill_unit(actor->meta.unit_index);
		killed++;
	}
	return killed;
}
#endif

/* (@autoplay) how near (world units) the player is to a switch to press it
as the player passing it would */
#define MAIN_TEST_CONTROL_REACH 25.f

/* (@autoplay) the usable control in the loaded BSP (or attached to an
object there) that sets device group `group`, nearest the player (NONE:
none), and its distance */
static long main_test_group_control(
	short group,
	real *distance)
{
	struct object_iterator iterator;
	struct object_datum *object;
	long best = NONE;
	real_point3d here = { 0.f, 0.f, 0.f };
	boolean have_player = local_player_get_player_index(0) != NONE &&
		player_get(local_player_get_player_index(0))->unit_index != NONE;

	*distance = 1.0e9f;
	if (have_player)
		object_get_origin(player_get(local_player_get_player_index(0))->unit_index, &here);
	object_iterator_new(&iterator, _object_mask_control, 0);
	while ((object = object_iterator_next(&iterator)) != NULL)
	{
		struct device_datum *device = (struct device_datum *)object;
		long root = iterator.index;
		real_point3d at;
		real d;

		if (device->device.position_group_index != group || TEST_FLAG(device->device.flags, 1) /* (devices.c's _device_not_usable_bit) */ ||
			(device->device.power_group_index != NONE && datum_try_and_get(device_groups_data, device->device.power_group_index) &&
				device_group_get_value(device->device.power_group_index) != 1.f))
		{
			continue;
		}
		/* (an attached one - 06a's switches on their piston -: its parent's
		place in the BSP) */
		while (object_get(root)->object.parent_object_index != NONE)
			root = object_get(root)->object.parent_object_index;
		if (object_get(root)->object.location.cluster_index == NONE)
			continue;
		object_get_origin(iterator.index, &at);
		d = have_player ? sqrtf(distance_squared3d(&here, &at)) : 0.f;
		if (d < *distance)
			*distance = d, best = iterator.index;
	}
	return best;
}

/* (@autoplay) control `control` used by the player, as the player's action
on it does (players.c: device_touched), the player stood beside it first
when not within reach; the group set as wanted when the press leaves it
short (a toggle already on) */
static void main_test_press_control(
	long control,
	short group,
	real value,
	char const *script)
{
	long unit_index = local_player_get_player_index(0) != NONE ?
		player_get(local_player_get_player_index(0))->unit_index : NONE;
	real before = device_group_get_value(group), after;
	real_point3d at, here;
	boolean stood = FALSE;

	if (unit_index == NONE)
		return;
	object_get_origin(control, &at);
	object_get_origin(unit_index, &here);
	if (sqrtf(distance_squared3d(&here, &at)) > 3.f)
	{
		int turn;

		/* (the floor a metre from it) */
		for (turn = 0; turn < 8; turn++)
		{
			real_point3d from = at;
			real_vector3d down = { 0.f, 0.f, -4.f };
			struct collision_result collision;

			from.x += 1.2f * cosf(turn * (real)_pi / 4.f);
			from.y += 1.2f * sinf(turn * (real)_pi / 4.f);
			from.z += 0.5f;
			if (scenario_leaf_index_from_point(&from) != NONE &&
				collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit),
					&from, &down, NONE, &collision))
			{
				real_point3d floor = collision.point;

				floor.z += 0.1f;
				main_test_move_player_unit(unit_index, &floor);
				stood = TRUE;
				break;
			}
		}
	}
	device_touched(control, unit_index);
	after = device_group_get_value(group);
	{
		short name_index = object_get(control)->object.name_index;
		struct scenario *scenario = global_scenario_get();

		platform_log("autoplay: %s waits for device group %d's value %.3f: pressed %s%s (%.2f -> %.2f)", script ? script : "",
			(int)group, (double)value, name_index >= 0 && name_index < scenario->object_names.count ?
			TAG_BLOCK_GET_ELEMENT(&scenario->object_names, name_index, struct scenario_object_name)->name :
			tag_get_name(object_get(control)->definition_index), stood ? ", stood beside it" : "", (double)before, (double)after);
	}
	if ((value > before && after < value) || (value < before && after > value))
	{
		platform_log("autoplay:   device group %d still %.2f: set", (int)group, (double)after);
		device_group_set_desired_value(group, value);
	}
}

/* (the campaign auto-run) a Halo 2 encounter thread's number - e12_cov_inf0_main:
12 -; -1 for a thread not named so (01b's 1st_waves, mission_*) */
static int main_test_encounter_number(
	char const *script)
{
	int n = 0, digits = 0;

	if (!script || script[0] != 'e')
		return -1;
	for (script++; *script >= '0' && *script <= '9' && digits < 3; script++, digits++)
		n = n * 10 + (*script - '0');
	return digits && *script == '_' ? n : -1;
}

/* (@autoplay: a scripted playthrough's next step) the players stood in a
trigger volume a sleeping script waits for them in (hs_runtime.c), the one
least often gone to, the mission's own threads first; one outside the loaded
structure BSP: a BSP switch trigger from this BSP pulled instead, in turn */
static void main_test_autoplay(
	void)
{
	long hs_runtime_waited_volumes(short *volumes, char const **scripts, long maximum);
	static unsigned char visits[1024], object_tries[2048];
	/* (each volume's BSPs it was found outside of: bit n, BSP n) */
	static unsigned long not_here[1024];
	static unsigned long generation = (unsigned long)-1;
	static int switch_turn;
	static short switched_for = NONE;
	short volumes[64];
	char const *scripts[64];
	long count = hs_runtime_waited_volumes(volumes, scripts, 64), k, best = NONE, best_score = 0x7FFFFFFF;
	/* (a device group waited for whose control is far from the player:
	pressed when nothing else is left to do) */
	short far_group = NONE;
	real far_group_value = 0.f;
	char const *far_group_script = NULL;
	struct scenario *scenario = global_scenario_get();

	if (generation != main_test_maps_loaded)
	{
		generation = main_test_maps_loaded;
		memset(visits, 0, sizeof(visits));
		memset(not_here, 0, sizeof(not_here));
		memset(object_tries, 0, sizeof(object_tries));
		switch_turn = 0;
		switched_for = NONE;
	}
	if (main_test_autoplay_boss())
		return;
	/* (an object value waited for - a cable shot down to no health, 04b; a
	device moved to a position, 04b's elevator, 05b's gondola - of an object
	in the loaded BSP: a health one shot at by the player, its first tries,
	then put at no health; a device's set to that position, as the player's
	switch or the shots would) */
	{
		long hs_runtime_waited_object_values(short *names, char *kinds, real *values, char const **scripts, long maximum);
		short names[32];
		char kinds[32];
		real values[32];
		char const *object_scripts[32];
		long objects = hs_runtime_waited_object_values(names, kinds, values, object_scripts, 32), n;

		for (n = 0; n < objects; n++)
		{
			long object_index;
			struct object_datum *object;
			char const *object_name;
			char command[96];

			/* (a device group - 05b's gondola control - set as its control's
			press would) */
			/* (housekeeping loops - breadcrumbs, ambient dialogue, kill
			volumes - wait on places all over the level: not followed) */
			/* (the level's end waiting on a device - b40's game_win_script on
			the control room door - is not pushed while any volume is still
			waited for: the push ended b40 a minute in) */
			if (object_scripts[n] && (strstr(object_scripts[n], "win") || strstr(object_scripts[n], "outro") ||
				main_test_ends_with(object_scripts[n], "_end")))
			{
				long v;

				for (v = 0; v < count && (volumes[v] < 0 || !scripts[v] || strstr(scripts[v], "music") ||
					strstr(scripts[v], "kill") || strstr(scripts[v], "breadcrumb") || strstr(scripts[v], "save") ||
					strstr(scripts[v], "dialog") || strstr(scripts[v], "help") || !strncmp(scripts[v], "obj", 3) ||
					strstr(scripts[v], "flavor")); v++)
					;
				if (v < count)
					continue;
			}
			if (!object_scripts[n] || strstr(object_scripts[n], "breadcrumb") || strstr(object_scripts[n], "kill") ||
				strstr(object_scripts[n], "music") || main_test_ends_with(object_scripts[n], "_amb") || strstr(object_scripts[n], "flavor") ||
				strstr(object_scripts[n], "reminder") ||
				/* (01a's training_done_tram reads the tram's position to time the
				doors: the mission starts the tram itself, after both are aboard -
				this step drove it from under Johnson and the player) */
				strstr(object_scripts[n], "done_tram"))
			{
				continue;
			}
			if (kinds[n] == 2)
			{
				/* (a group this engine made: 04b's elev_go named one past
				them, 366, and halted in datum_get) */
				/* (a group a control in the loaded BSP sets - 06a's group_ins,
				its ins_switch_a..d on piston_ins -: pressed as the player
				presses it, standing beside it, the first time the player is near;
				one farther off, or one pressed before, waits for the step that has
				nothing else to do (the piston loops wait on their groups again
				after every opening: pressing them each step took every step);
				none: set, as its control's press would) */
				if (names[n] + 1024 < (short)sizeof(object_tries) && datum_try_and_get(device_groups_data, names[n]) &&
					object_tries[names[n] + 1024] < 12)
				{
					real distance;
					long control = main_test_group_control(names[n], &distance);

					/* (pressed once already: the piston loop waits again after
					every opening - pressed again only when nothing else is left) */
					/* (a group a level's progression thread - <area>_start -
					waits on, never pressed yet: walked to and pressed now, far or
					not - 05b's gondola_01_switch was left for later, the steps
					went on to tower 2's and tower 3's volumes and both gondola
					rides were never taken) */
					boolean progression = object_scripts[n] && main_test_ends_with(object_scripts[n], "_start") &&
						object_tries[names[n] + 1024] == 0;

					if (control != NONE && !progression && (distance > MAIN_TEST_CONTROL_REACH || object_tries[names[n] + 1024] > 0))
					{
						if (far_group == NONE)
							far_group = names[n], far_group_value = values[n], far_group_script = object_scripts[n];
						continue;
					}
					object_tries[names[n] + 1024]++;
					if (control != NONE)
						main_test_press_control(control, names[n], values[n], object_scripts[n]);
					else
					{
						platform_log("autoplay: %s waits for device group %d's value %.3f: set", object_scripts[n], (int)names[n],
							(double)values[n]);
						device_group_set_desired_value(names[n], values[n]);
					}
					return;
				}
				continue;
			}
			/* (the players near a cutscene flag - 01a's zapper -: stood a
			little short of it (the flag's position is at 0x24 of this
			engine's 0x5C flag, as h2_scripts.c reads it)) */
			if (kinds[n] == 4)
			{
				/* (housekeeping loops near flags - 04b's bottling_fx and
				halls_up took every step: three tries each) */
				if (names[n] + 512 < (short)sizeof(object_tries) && object_tries[names[n] + 512]++ < 3 &&
					local_player_get_player_index(0) != NONE &&
					player_get(local_player_get_player_index(0))->unit_index != NONE)
				{
					real_point3d at;

					memcpy(&at, (unsigned char const *)scenario->cutscene_flags.address + 0x5C * names[n] + 0x24, sizeof(at));
					at.x += MAX(0.5f, MIN(values[n] * 0.5f, 2.f));
					at.z += 0.2f;
					main_test_move_player_unit(player_get(local_player_get_player_index(0))->unit_index, &at);
					platform_log("autoplay: %s waits for the players within %.1f of cutscene flag %d: stood there",
						object_scripts[n], (double)values[n], (int)names[n]);
					return;
				}
				continue;
			}
			object_index = object_index_from_name_index(names[n]);
			object = object_index != NONE ? object_try_and_get(object_index) : NULL;
			object_name = TAG_BLOCK_GET_ELEMENT(&scenario->object_names, names[n], struct scenario_object_name)->name;
			/* (an object Halo 2 places only in a BSP not loaded - 06a's
			qz_door, a door of BSP 2 standing in tv_qz_initial, which a step
			reached while BSP 1 was still loaded: the player walking there
			passes the switch trigger first -: toward its BSP, as the
			player's walk would go, before it is given up as not there) */
			if (!object && names[n] < 1024 && object_tries[names[n]] < 12)
			{
				struct scenario_object_name const *entry = TAG_BLOCK_GET_ELEMENT(&scenario->object_names, names[n],
					struct scenario_object_name);
				boolean h2_campaign_placement_bsps(struct scenario_object_datum const *placement, unsigned short *bsps);
				unsigned short bsps = 0;
				short wanted = NONE, b;

				if (entry->runtime_object_type >= 0 && entry->runtime_object_type < NUMBER_OF_OBJECT_TYPES &&
					object_type_definition_get(entry->runtime_object_type)->placement_tag_block_offset != NONE)
				{
					long element_size;
					struct tag_block *datums = scenario_get_object_type_scenario_datums(scenario, entry->runtime_object_type,
						&element_size);

					struct scenario_object_datum const *placement = entry->runtime_scenario_datum_index >= 0 &&
						entry->runtime_scenario_datum_index < datums->count ? (struct scenario_object_datum const *)
						tag_block_get_element_with_size(datums, entry->runtime_scenario_datum_index, element_size) : NULL;

					/* (one placed automatically: a script's own (object_create) is
					the script's to make) */
					if (placement && !TEST_FLAG(placement->placement_flags, _scenario_object_placement_not_automatic_bit) &&
						h2_campaign_placement_bsps(placement, &bsps) && !TEST_FLAG(bsps, global_structure_bsp_index_get()))
					{
						for (b = 0; b < scenario->structure_bsp_references.count && b < 16; b++)
						{
							if (TEST_FLAG(bsps, b) && (wanted == NONE || main_test_bsp_distance(scenario, global_structure_bsp_index_get(), b) <
								main_test_bsp_distance(scenario, global_structure_bsp_index_get(), wanted)))
							{
								wanted = b;
							}
						}
					}
				}
				if (wanted != NONE)
				{
					char why[96];

					object_tries[names[n]]++;
					snprintf(why, sizeof(why), "%s (on %s, placed in BSPs %x)", object_scripts[n], object_name, (unsigned)bsps);
					main_test_autoplay_toward_bsp(scenario, wanted, why);
					return;
				}
			}
			if (!object && names[n] < 1024 && object_tries[names[n]] == 0)
			{
				object_tries[names[n]] = 12;
				platform_log("autoplay: %s waits on %s, which is not there", object_scripts[n], object_name);
			}

			/* (the players waited for near an object outside the loaded BSP -
			07a's mausoleum hologram: toward the BSP it is likely in) */
			if (kinds[n] == 3 && object && object->object.location.cluster_index == NONE && names[n] < 1024 &&
				object_tries[names[n]] < 12)
			{
				short likely = main_test_autoplay_volume_bsp(scenario, &object->object.position, 0);

				if (likely != NONE)
				{
					object_tries[names[n]]++;
					main_test_autoplay_toward_bsp(scenario, likely, object_scripts[n]);
					return;
				}
			}
			/* (an attached object - 04b's cables and cable room switch on
			the cable room - has no location of its own: its parent's) */
			if (!object || (object->object.location.cluster_index == NONE && object->object.parent_object_index == NONE &&
				kinds[n] != 1) || names[n] >= 1024 ||
				object_tries[names[n]] >= 12 || strstr(object_scripts[n] ? object_scripts[n] : "", "kill") ||
				/* (a wait of a thread that is no script - an actor's command
				script, a console command -: twice at most; 03b's e22_door3 push
				to 0.02 took every step for 12 minutes, the script never saw it) */
				(object_scripts[n] && !object_scripts[n][0] && object_tries[names[n]] >= 2))
			{
				continue;
			}
			object_tries[names[n]]++;
			if (kinds[n] == 3)
			{
				/* (the players near it: stood on the floor beside it, a
				little nearer than the distance waited for) */
				real_point3d at = object->object.bounding_sphere_center;
				real along = MAX(0.5f, MIN(values[n] * 0.5f, 2.f));
				int turn;

				for (turn = 0; turn < 8; turn++)
				{
					real_point3d from = at;
					real_vector3d down = { 0.f, 0.f, -6.f };
					struct collision_result collision;

					from.x += along * cosf(turn * (real)_pi / 4.f);
					from.y += along * sinf(turn * (real)_pi / 4.f);
					from.z += 1.f;
					if (scenario_leaf_index_from_point(&from) != NONE &&
						collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit),
							&from, &down, NONE, &collision))
					{
						at = collision.point;
						at.z += 0.1f;
						break;
					}
				}
				if (local_player_get_player_index(0) != NONE &&
					player_get(local_player_get_player_index(0))->unit_index != NONE)
				{
					main_test_move_player_unit(player_get(local_player_get_player_index(0))->unit_index, &at);
				}
				platform_log("autoplay: %s waits for the players within %.1f of %s: stood there", object_scripts[n],
					(double)values[n], object_name);
				return;
			}
			if (kinds[n] == 0)
			{
				if (object_tries[names[n]] <= 4 && local_player_get_player_index(0) != NONE)
				{
					snprintf(command, sizeof(command), "object %s", object_name);
					player_control_aim_test_command(command);
					player_control_aim_test_command("pad 0 0 0 0 1 45");
					platform_log("autoplay: %s waits for %s's health %.2f: shot at (try %d)", object_scripts[n], object_name,
						(double)values[n], (int)object_tries[names[n]]);
				}
				else
				{
					object->object.body_vitality = values[n];
					object->object.shield_vitality = 0.f;
					platform_log("autoplay: %s waits for %s's health %.2f: set", object_scripts[n], object_name, (double)values[n]);
				}
			}
			else
			{
				/* (from the third try: at once - a10's crossfire door, asked
				to close, stayed open: a door the player stood near) */
				snprintf(command, sizeof(command), "device_set_position%s %s %.3f",
					object_tries[names[n]] > 2 ? "_immediate" : "", object_name, (double)values[n]);
				platform_log("autoplay: %s waits for %s's position %.3f: %s", object_scripts[n], object_name, (double)values[n],
					command);
				hs_compile_and_evaluate(command);
			}
			return;
		}
	}
	/* (a volume waited for in the loaded BSP goes first: a BSP waited for -
	07a's crate swap thread waits for each exterior BSP in turn - only once
	none is left here) */
	/* (the mission thread itself waits for another BSP - 04b's (= (structure_bsp_index) 2),
	the cable room -: a volume here visited three times already (04b's wind and
	wraparound_left) no longer keeps the switch waiting) */
	boolean mission_bsp = FALSE;

	for (k = 0; k < count; k++)
	{
		if (volumes[k] <= -2 && volumes[k] > -100 && (short)(-2 - volumes[k]) != global_structure_bsp_index_get() && scripts[k] &&
			!strncmp(scripts[k], "mission", 7))
			mission_bsp = TRUE;
	}
	for (k = 0; k < count; k++)
	{
		if (volumes[k] >= 0 && scripts[k] && !strstr(scripts[k], "kill") && !strstr(scripts[k], "breadcrumb") &&
			!strstr(scripts[k], "music") && !strstr(scripts[k], "flavor") && !strstr(scripts[k], "reminder") &&
			/* (fall kill volumes: 04b's plummet_*) */ !strstr(scripts[k], "plummet") &&
			volumes[k] < scenario->trigger_volumes.count && volumes[k] < (long)sizeof(visits) &&
			visits[volumes[k]] < (mission_bsp ? 3 : 12) && main_test_volume_in_loaded_bsp(TAG_BLOCK_GET_ELEMENT(&scenario->trigger_volumes,
				volumes[k], struct scenario_trigger_volume)))
		{
			break;
		}
	}
	/* (a thread that waits for a volume AND a BSP - 08b's e5_main, in
	tv_e5_main_begin with BSP 0 loaded -: stood in its volume three times
	already, its BSP pulled; the walk there passes the BSP's switch, the
	teleport does not) */
#ifndef HALO_RELEASE
	if (main_h2run_mode && k < count)
	{
		long b, v;

		for (b = 0; b < count; b++)
		{
			short bsp = (short)(-2 - volumes[b]);

			if (volumes[b] > -2 || volumes[b] <= -100 || bsp == global_structure_bsp_index_get() || !scripts[b] || !scripts[b][0])
				continue;
			for (v = 0; v < count; v++)
			{
				if (volumes[v] >= 0 && volumes[v] < (long)sizeof(visits) && visits[volumes[v]] >= 3 && scripts[v] &&
					!strcmp(scripts[v], scripts[b]))
				{
					h2_run_log("harness", "%s waits for a volume and BSP %d: the volume stood in %d times, the BSP pulled",
						scripts[b], (int)bsp, (int)visits[volumes[v]]);
					main_test_autoplay_toward_bsp(scenario, bsp, scripts[b]);
					return;
				}
			}
		}
	}
#endif
	/* (a structure BSP the mission waits for, not the loaded one: the
	switch trigger from here to it pulled) */
	for (k = k < count ? count : 0; k < count; k++)
	{
		short wanted = (short)(-2 - volumes[k]);

		/* (only the mission's own threads: housekeeping loops - kill
		volumes, music, breadcrumbs - wait on every BSP in turn) */
		if (volumes[k] > -2 || volumes[k] <= -100 || wanted == global_structure_bsp_index_get() || !scripts[k] ||
			/* (a thread that is no script - an actor's command script: 08b's took every
			other step back to BSP 1, e5_main's to BSP 0 the others, 4 minutes) */
			!scripts[k][0] ||
			strstr(scripts[k], "kill") || strstr(scripts[k], "breadcrumb") || strstr(scripts[k], "music") ||
			strstr(scripts[k], "save") || strstr(scripts[k], "flavor") || strstr(scripts[k], "spawner") ||
			strstr(scripts[k], "reminder") ||
			/* (the mission thread's BSP first, when it waits for one: c10's
			flicker_bridge (BSP 3) and mission_c10 (BSP 5) took turns) */
			(mission_bsp && strncmp(scripts[k], "mission", 7)))
		{
			continue;
		}
		main_test_autoplay_toward_bsp(scenario, wanted, scripts[k]);
		return;
	}
	for (k = 0; k < count; k++)
	{
		long score;
		char const *script = scripts[k] ? scripts[k] : "";
		boolean ce_level;

		if (volumes[k] < 0)
			continue;

		if (volumes[k] < 0 || volumes[k] >= scenario->trigger_volumes.count || volumes[k] >= (long)sizeof(visits) || visits[volumes[k]] >= 12)
			continue;
		/* (encounters' threads first; the mission thread's own wait - often
		the level's end volume, waited for from the start (07b's tv_e12_end)
		- last of all, after every encounter's volume has had its 12 visits:
		so the encounters are played on the way) */
		{
			boolean h2_scripts_level(void);

			ce_level = !h2_scripts_level_fast();
		}
		score = visits[volumes[k]] * 10 - ((strstr(script, "_main") || strstr(script, "start")) ? 5 : 0) +
			/* (a Halo CE level's mission_* threads are its progression - not
			last; its save_* checkpoints, dialogue, objectives, tutorials and
			kill volumes (a30's gotohell) are housekeeping: last) */
			(!strncmp(script, "mission", 7) && !ce_level ? 150 : 0) +
			(ce_level && (!strncmp(script, "save", 4) || strstr(script, "dialog") || !strncmp(script, "obj", 3) ||
				strstr(script, "hell") || strstr(script, "tutorial")) ? 300 : 0) +
			/* (housekeeping threads - 06a's music and breadcrumbs took every
			step, the mission's tv_hall_a none - after even that) */
			(strstr(script, "music") || strstr(script, "breadcrumb") || strstr(script, "flavor") || strstr(script, "plummet") ||
			/* (05a's lights and waterfall toggles: the steps went back and
			forth between their volumes and never to the mission's
			vol_approach) */
			!strcmp(script, "lights") || strstr(script, "_toggle") || strstr(script, "_looper") ? 300 : 0);
#ifndef HALO_RELEASE
		/* (the campaign auto-run harness: of the volumes waited for alike, the
		nearest first - the next area, not one across the level - a point a
		10 m) */
		if (main_h2run_mode && local_player_get_player_index(0) != NONE &&
			player_get(local_player_get_player_index(0))->unit_index != NONE)
		{
			struct scenario_trigger_volume *v = TAG_BLOCK_GET_ELEMENT(&scenario->trigger_volumes, volumes[k],
				struct scenario_trigger_volume);
			real_point3d here;

			object_get_origin(player_get(local_player_get_player_index(0))->unit_index, &here);
			score += (long)(sqrtf(distance_squared3d(&here, &v->position)) / 10.0f);
			/* (and the earlier encounter's first, as the level is walked - 03b:
			BSP 1 loaded for e16, the step went to e18's volume there and e17's,
			back in BSP 0, never played) */
			if (main_test_encounter_number(script) >= 0)
				score += 4 * main_test_encounter_number(script);
		}
#endif
		/* (one outside the loaded BSP last: going there switches BSPs, often
		back to an earlier encounter's) */
		{
			struct scenario_trigger_volume *volume = TAG_BLOCK_GET_ELEMENT(&scenario->trigger_volumes, volumes[k],
				struct scenario_trigger_volume);
			real_point3d centre = volume->position;

			if (volume->type != _scenario_trigger_volume_type_axis_aligned &&
				*(unsigned short const *)volume->unused != 0xB7B7)
			{
				real_matrix4x3 matrix;
				real_point3d middle = { volume->extents.i / 2.0f, volume->extents.j / 2.0f, volume->extents.k / 2.0f };

				matrix4x3_from_point_and_vectors(&matrix, &volume->position, &volume->forward, &volume->up);
				matrix4x3_transform_point(&matrix, &middle, &centre);
				if (scenario_leaf_index_from_point(&centre) == NONE)
					score += 25;
			}
		}
		if (score < best_score)
			best_score = score, best = k;
	}
	/* (the volume a BSP switch was made for last step, now in the loaded BSP:
	stood in first - a50's hangar and prison volumes, each in another BSP, took
	the steps in turn, each switching away from the other's) */
	for (k = 0; k < count && switched_for != NONE; k++)
	{
		if (volumes[k] == switched_for && volumes[k] < scenario->trigger_volumes.count &&
			main_test_volume_in_loaded_bsp(TAG_BLOCK_GET_ELEMENT(&scenario->trigger_volumes, volumes[k],
				struct scenario_trigger_volume)))
		{
			best = k;
			break;
		}
	}
	switched_for = NONE;
	/* (only housekeeping volumes left - b30's save_beach_* - and a vehicle
	waited for: the vehicle) */
	if (best != NONE && best_score >= 250)
	{
		for (k = 0; k < count && volumes[k] != -1 && volumes[k] > -100; k++)
			;
		if (k < count)
			best = NONE;
	}
	/* (only housekeeping volumes left, or none: a device group waited for
	whose control is far off - walked to and pressed) */
	if (far_group != NONE && (best == NONE || best_score >= 250))
	{
		real distance;
		long control = main_test_group_control(far_group, &distance);

		if (control != NONE && far_group + 1024 < (short)sizeof(object_tries))
		{
			object_tries[far_group + 1024]++;
			main_test_press_control(control, far_group, far_group_value, far_group_script);
			return;
		}
	}
	if (best == NONE)
	{
		/* (a vehicle the players are waited for in: the nearest one with a
		free seat, its first) */
		for (k = 0; k < count && volumes[k] != -1 && volumes[k] > -100; k++)
			;
		/* (a wait naming a vehicle that is there first: c40's banshee_music
		named one gone, and the step took a gun turret) */
		{
			long n;

			for (n = 0; n < count; n++)
			{
				if (volumes[n] <= -100 && object_index_from_name_index((short)(-100 - volumes[n])) != NONE)
				{
					k = n;
					break;
				}
			}
		}
		if (k < count && local_player_get_player_index(0) != NONE)
		{
			long unit_index = player_get(local_player_get_player_index(0))->unit_index;
			struct object_iterator iterator;
			struct object_datum *object;
			long nearest = NONE;
			real nearest_distance = 1.0e9f;

			/* (the vehicle the script names, when it is there: c40's Banshee,
			not the nearest Ghost) */
			long named = volumes[k] <= -100 ? object_index_from_name_index((short)(-100 - volumes[k])) : NONE;

			if (unit_index != NONE && object_get(unit_index)->object.parent_object_index == NONE)
			{
				object_iterator_new(&iterator, _object_mask_vehicle, 0);
				while ((object = object_iterator_next(&iterator)) != NULL)
				{
					real d = distance_squared3d(&object->object.position, &object_get(unit_index)->object.position);
					long child;
					boolean manned = FALSE;

					if (named != NONE && iterator.index != named)
						continue;

					/* (an empty one: the Banshee the mission waits for,
					not the Phantom its pilots fly - 04a) */
					for (child = object->object.first_child_object_index; child != NONE;
						child = object_get(child)->object.next_object_index)
					{
						if (object_get(child)->object.type == _object_type_biped &&
							!TEST_FLAG(object_get(child)->object.damage_flags, _object_dead_bit))
							manned = TRUE;
					}
					/* (and no dropship: 04a's Phantom, its crew killed in the intro) */
					if (strstr(tag_get_name(object->definition_index), "phantom") ||
						strstr(tag_get_name(object->definition_index), "pelican") ||
						/* (Halo CE's: b30's Covenant dropship and its guns) */
						strstr(tag_get_name(object->definition_index), "dropship") ||
						strstr(tag_get_name(object->definition_index), "cd_gun"))
					{
						manned = TRUE;
					}
					if (!manned && d < nearest_distance)
						nearest_distance = d, nearest = iterator.index;
				}
				if (nearest != NONE)
				{
					struct unit_definition const *definition = (struct unit_definition const *)tag_get('vehi',
						object_get(nearest)->definition_index);
					short seat;
					boolean entered = FALSE;

					for (seat = 0; definition && seat < definition->unit.seats.count && !entered; seat++)
						entered = unit_enter_seat(unit_index, nearest, seat);
					platform_log("autoplay: %s waits for a vehicle: %s %s (%.1f m)", scripts[k] ? scripts[k] : "",
						tag_get_name(object_get(nearest)->definition_index), entered ? "entered" : "not entered",
						(double)sqrtf(nearest_distance));
					return;
				}
			}
		}
		/* (nothing to stand in, no vehicle, no object: the fight is what is
		waited for - encounters' (<= (ai_living_count squad) 0) - the
		player's enemies killed, as the scripted fight would in time) */
		{
			long hs_runtime_waited_ai(long *ai, char const **scripts, long maximum);
			short h2_ai_harness_kill(long ai_index);
			boolean h2_scripts_level(void);
			long ai[32], n, waited = hs_runtime_waited_ai(ai, scripts, 32);
			short squads = 0;

			for (n = 0; n < waited; n++)
			{
				if (scripts[n] && (strstr(scripts[n], "music") || strstr(scripts[n], "breadcrumb")))
					continue;
#if defined(HALO_LINUX) && !defined(HALO_RELEASE)
				/* (a Halo CE level's encounter or squad: its living enemies) */
				if (!h2_scripts_level_fast())
				{
					squads += main_test_ce_kill_enemies(ai[n], local_player_get_player_index(0) != NONE ?
						main_test_player_team(player_get(local_player_get_player_index(0))) : 0) > 0;
					continue;
				}
#else
				if (!h2_scripts_level_fast())
					continue;
#endif
				squads += h2_ai_harness_kill(ai[n]);
			}
			if (squads)
			{
				platform_log("autoplay: nothing waited for (%ld volumes): %d squads waited to be cleared killed", count, (int)squads);
				return;
			}
		}
		if (local_player_get_player_index(0) != NONE)
		{
			struct player_datum *player = player_get(local_player_get_player_index(0));
			struct object_iterator iterator;
			struct object_datum *object;
			long killed = 0;

			object_iterator_new(&iterator, _object_mask_biped, 0);
			while ((object = object_iterator_next(&iterator)) != NULL)
			{
				if (iterator.index != player->unit_index && !TEST_FLAG(object->object.damage_flags, _object_dead_bit) &&
					main_test_is_enemy(main_test_player_team(player), object->object.owner_team_index))
				{
					platform_log("autoplay:   %s (team %d) killed", tag_get_name(object->definition_index),
						(int)object->object.owner_team_index);
					unit_kill(iterator.index);
					killed++;
				}
			}
			platform_log("autoplay: nothing waited for (%ld volumes): %ld enemies killed", count, killed);
			return;
		}
		platform_log("autoplay: nothing waited for (%ld volumes)", count);
		return;
	}
#ifndef HALO_RELEASE
	/* (the campaign auto-run, Halo 2 levels: a step to a later encounter's
	volume - eN_ - while an earlier one's thread - eM_, M < N - still sleeps
	on its squads is held, the earlier fight's waited squads killed instead,
	for ten minutes of game time per encounter at most (03a's e1 in REAL: 7.5 minutes of
	waves and the Phantom drop before the Pelican wakes e2), released after 90 s with no beat: 03a's once-a-minute move went to
	tv_e3_main_begin0 while the rooftop's waves still came, the Pelican never
	came for e1_cov_inf4_1 and the Hunters (e2) were never woken) */
	if (main_h2run_mode && scripts[best])
	{
		boolean h2_scripts_level(void);
		static long holds[100];
		static unsigned long holds_generation = (unsigned long)-1;
		long hs_runtime_waited_ai(long *ai, char const **scripts, long maximum);
		short h2_ai_harness_kill(long ai_index);
		long ai[32];
		char const *ai_scripts[32];
		long n, waited = hs_runtime_waited_ai(ai, ai_scripts, 32);
		int wanted = main_test_encounter_number(scripts[best]), earliest = 100;
		short killed = 0;

		static unsigned char bsp_tries[100];
		/* (and while beats still come: a minute and a half with none, the
		fight waited on is not moving on - 03a's e8 held the steps until the
		run's four-minute stuck check ended it) */
		static unsigned long hold_beats;
		static long hold_beat_tick;
		boolean quiet_too_long;

		if (h2_run_beats != hold_beats || hold_beat_tick > game_time_get())
			hold_beats = h2_run_beats, hold_beat_tick = game_time_get();
		quiet_too_long = game_time_get() - hold_beat_tick >= 90 * 30;

		if (holds_generation != main_test_maps_loaded)
		{
			holds_generation = main_test_maps_loaded;
			memset(holds, 0, sizeof(holds));
			memset(bsp_tries, 0, sizeof(bsp_tries));
		}
		/* (an earlier encounter's thread waits for another BSP - 08a's e2_main
		for BSP 1, the interior's cylinder room -: that BSP first, three tries;
		the step went to e6's ghost ledge in BSP 0 and e2-e5 never played) */
		for (n = 0; n < count && wanted >= 0; n++)
		{
			int e = scripts[n] ? main_test_encounter_number(scripts[n]) : -1;
			short bsp = (short)(-2 - volumes[n]);

			if (volumes[n] <= -2 && volumes[n] > -100 && e >= 0 && e < wanted && bsp != global_structure_bsp_index_get() &&
				bsp_tries[e] < 3 && h2_scripts_level_fast())
			{
				bsp_tries[e]++;
				h2_run_log("harness", "step to BSP %d first: e%d's %s waits for it, not %s's %s", (int)bsp, e, scripts[n],
					scripts[best], TAG_BLOCK_GET_ELEMENT(&scenario->trigger_volumes, volumes[best],
					struct scenario_trigger_volume)->name);
				main_test_autoplay_toward_bsp(scenario, bsp, scripts[n]);
				return;
			}
		}
		for (n = 0; n < waited; n++)
		{
			int e = ai_scripts[n] && !strstr(ai_scripts[n], "music") && !strstr(ai_scripts[n], "breadcrumb") ?
				main_test_encounter_number(ai_scripts[n]) : -1;

			/* (holds[e]: the tick of its first hold, 0 none; after a revert,
			from now) */
			if (e >= 0 && e < 100 && holds[e] > game_time_get())
				holds[e] = MAX(game_time_get(), 1);
			if (e >= 0 && e < earliest && (!holds[e] || game_time_get() - holds[e] < 600 * 30) && !quiet_too_long)
				earliest = e;
		}
		if (wanted >= 0 && earliest < wanted && h2_scripts_level_fast())
		{
			if (!holds[earliest])
				holds[earliest] = MAX(game_time_get(), 1);
			for (n = 0; n < waited; n++)
			{
				if (ai_scripts[n] && main_test_encounter_number(ai_scripts[n]) == earliest)
					killed += h2_ai_harness_kill(ai[n]);
			}
			h2_run_log("harness", "step held: e%d's threads still wait on their squads (%d squads killed), not %s's %s (%ld s)",
				earliest, (int)killed, scripts[best], TAG_BLOCK_GET_ELEMENT(&scenario->trigger_volumes, volumes[best],
				struct scenario_trigger_volume)->name, (game_time_get() - holds[earliest]) / 30);
			return;
		}
	}
#endif
	{
		struct scenario_trigger_volume *volume = TAG_BLOCK_GET_ELEMENT(&scenario->trigger_volumes, volumes[best],
			struct scenario_trigger_volume);

		visits[volumes[best]]++;
		/* (a music thread's volume in another BSP: not worth leaving the fight the
		mission waits on - 06a's last wave stayed unkilled in BSP 2 while the player
		went back for tv_ins_slide_bottom) */
		if (strstr(scripts[best], "music") && visits[volumes[best]] > 0)
		{
			platform_log("autoplay: %s stays (only %s waits on %s)", "the player", scripts[best], volume->name);
			return;
		}
		platform_log("autoplay: %s (waited for by %s, %ld candidates, visit %d)", volume->name, scripts[best], count,
			(int)visits[volumes[best]]);
		/* (who is in it as the step begins: a script's wait on an actor there -
		01a's Johnson in tv_tram - read from the log) */
		{
			struct object_iterator iterator;
			struct object_datum *object;

			object_iterator_new(&iterator, _object_mask_biped, 0);
			while ((object = object_iterator_next(&iterator)) != NULL)
			{
				if (!TEST_FLAG(object->object.damage_flags, _object_dead_bit))
				{
					platform_log("autoplay:   %s %s at %.2f %.2f %.2f, centre %.2f %.2f %.2f", tag_get_name(object->definition_index),
						scenario_trigger_volume_test_object(volumes[best], iterator.index) ? "IN it" : "outside",
						(double)object->object.position.x, (double)object->object.position.y, (double)object->object.position.z,
						(double)object->object.bounding_sphere_center.x, (double)object->object.bounding_sphere_center.y,
						(double)object->object.bounding_sphere_center.z);
				}
			}
		}
		/* (outside the loaded BSP: a switch trigger pulled instead - stood
		there, the player falls out of the world and dies, reverting the level
		(06a, 07a); the next step stands in it once its BSP is loaded) */
		if (!main_test_volume_in_loaded_bsp(volume) || !main_test_trigger_volume(volume->name, TRUE))
		{
			char arguments[32];
			short n, from_here = 0, likely;
			real_matrix4x3 matrix;
			real_point3d middle = { volume->extents.i / 2.0f, volume->extents.j / 2.0f, volume->extents.k / 2.0f }, centre;

			matrix4x3_from_point_and_vectors(&matrix, &volume->position, &volume->forward, &volume->up);
			matrix4x3_transform_point(&matrix, &middle, &centre);
			if (!main_test_volume_in_loaded_bsp(volume) && global_structure_bsp_index_get() >= 0 &&
				global_structure_bsp_index_get() < 32)
			{
				not_here[volumes[best]] |= 1UL << global_structure_bsp_index_get();
			}
			likely = main_test_autoplay_volume_bsp(scenario, &centre, not_here[volumes[best]]);
			/* (toward the BSP it is likely in, the first visits; then in turn) */
			if (likely != NONE && visits[volumes[best]] <= 6)
			{
				switched_for = volumes[best];
				main_test_autoplay_toward_bsp(scenario, likely, volume->name);
				return;
			}

			for (n = 0; n < scenario->bsp_switch_trigger_volumes.count; n++)
			{
				from_here += TAG_BLOCK_GET_ELEMENT(&scenario->bsp_switch_trigger_volumes, n,
					struct main_test_bsp_switch_trigger_volume)->source_structure_bsp_index == global_structure_bsp_index_get();
			}
			/* (switch volumes from here in turn, every third time - or none
			lead out of this BSP - the next BSP switched to, as the levels'
			cheat scripts do: 06a and 07a's BSP 2 has no way out) */
			if (from_here && switch_turn % 3 != 2)
			{
				snprintf(arguments, sizeof(arguments), "0 %d", switch_turn % from_here);
				platform_log("autoplay: %s is outside the loaded BSP: switch trigger %s", volume->name, arguments);
				main_test_bsp_switch_trigger(arguments);
			}
			else
			{
				short next = (short)((global_structure_bsp_index_get() + 1) % scenario->structure_bsp_references.count);

				platform_log("autoplay: %s is outside the loaded BSP: switched to BSP %d", volume->name, next);
				scenario_switch_structure_bsp(next);
			}
			switch_turn++;
		}
	}
}

#ifndef HALO_RELEASE
/* the campaign auto-run harness (tools/h2run.sh, "@h2run fast|real"): a
Halo 2 level played unattended, its events logged (h2_run.c). Both modes:
the player deathless with infinite ammo, shooting what it sees (the aim
test's fight); the run ends when the level is won (or the next map loads),
or at the limit. FAST: cinematics skipped, @autoplay's step every 15 s (the
volume a sleeping script waits for stood in, an encounter waited on
killed). REAL: cinematics watched, a step only when no beat came for 45 s
(an "assist", logged): the times between beats are the scripts' own */
static void main_test_h2run_update(
	void)
{
	static unsigned long generation = (unsigned long)-1;
	static int levels_seen;
	static long level_start, last_tick, last_beat_tick, last_step, last_fight, look_no_fire_tick = -1, last_shot, cinematic_since;
	static unsigned long last_beats;
	static short last_bsp;
	static boolean dead, in_cinematic;
	static char level[48];
	static long steps, shots, last_activity_tick;
	static unsigned long last_activity;
	boolean h2_scripts_level(void);
	boolean h2_run_level(void);
	extern boolean h2_run_shots_every;
	extern char h2_run_shot_pending[120];
	extern long h2_run_shot_pending_count, h2_run_shot_due;
	char name[64];
	long now;

	if (!main_h2run_mode)
		return;
	if (main_h2run_won && ++main_h2run_won > 3)
	{
		h2_run_log("harness", "end: won");
		exit(EXIT_SUCCESS);
	}
	if (!game_in_progress() || main_globals.main_menu_scenario_loaded || !h2_run_level())
		return;
	now = game_time_get();
	if (generation != main_test_maps_loaded)
	{
		char const *path = tag_get_name(global_scenario_index);
		char const *slash = strrchr(path, '\\');

		generation = main_test_maps_loaded;
		if (levels_seen++ > 0)
		{
			h2_run_log("harness", "end: the next level loaded (%s)", slash ? slash + 1 : path);
			exit(EXIT_SUCCESS);
		}
		csstrncpy(level, slash ? slash + 1 : path, sizeof(level) - 1);
		level_start = last_tick = last_beat_tick = last_activity_tick = now;
		last_step = last_fight = 0;
		last_shot = -100000;
		steps = shots = 0;
		h2_run_shot_pending_count = 0;
		last_beats = h2_run_beats;
		last_bsp = global_structure_bsp_index_get();
		dead = in_cinematic = FALSE;
		h2_run_log("harness", "level %s: %s mode, limit %ld s, bsp %d", level, main_h2run_mode == 2 ? "real" : "fast",
			main_h2run_limit / 30, (int)last_bsp);
		hs_compile_and_evaluate("cheat_deathless_player 1");
		hs_compile_and_evaluate("cheat_infinite_ammo 1");
		/* (a Halo CE level: its scripts written out as h2_scripts.c's dump
		does a Halo 2 level's - the expected timeline's source) */
		if (!h2_scripts_level_fast() && getenv("HALO_H2_SCRIPT_DUMP_FILE"))
		{
			void hs_runtime_dump_scripts_file(char const *path);

			hs_runtime_dump_scripts_file(getenv("HALO_H2_SCRIPT_DUMP_FILE"));
		}
	}
	if (now < last_tick - 1)
	{
		h2_run_log("revert", "the game went back from tick %ld to %ld", last_tick, now);
		last_beat_tick = now;
	}
	last_tick = now;
	if (h2_run_beats != last_beats)
		last_beats = h2_run_beats, last_beat_tick = now;
	/* (a Halo CE level: any script event is the mission going on - a
	tutorial's talk, an encounter's waves - for the steps' "nothing for 20 s") */
	{
		extern unsigned long h2_run_activity;

		if (h2_run_activity != last_activity)
			last_activity = h2_run_activity, last_activity_tick = now;
		if (last_activity_tick > now)
			last_activity_tick = now;
	}
	/* (the BSP loaded) */
	if (global_structure_bsp_index_get() != last_bsp)
	{
		last_bsp = global_structure_bsp_index_get();
		h2_run_log("bsp", "bsp_loaded %d", (int)last_bsp);
		if (!h2_run_shot_kind[0])
			csstrncpy(h2_run_shot_kind, "bsp", sizeof(h2_run_shot_kind) - 1);
	}
	/* (the player's death) */
	if (local_player_get_player_index(0) != NONE)
	{
		long unit_index = player_get(local_player_get_player_index(0))->unit_index;
		boolean now_dead = unit_index == NONE || TEST_FLAG(object_get(unit_index)->object.damage_flags, _object_dead_bit);

		if (now_dead && !dead && unit_index != NONE)
			h2_run_log("death", "player 0 died");
		dead = now_dead;
	}
	/* (cinematics: skipped in the fast mode once a second in) */
	if (cinematic_in_progress() != in_cinematic)
	{
		in_cinematic = cinematic_in_progress();
		cinematic_since = now;
		h2_run_log("cine", "%s", in_cinematic ? "cinematic began" : "cinematic ended");
	}
	/* (only with a skip point set - skipped without one, the game goes back
	to the last checkpoint and plays to the cinematic again: 03b's end - and
	not again once a skip went back to the same tick three times) */
	if (in_cinematic && main_h2run_mode == 1 && now - cinematic_since >= 30 && (now - cinematic_since) % 60 == 30)
	{
		extern boolean h2_run_skippable;
		static long skipped_from = NONE;
		static int skips;

		if (!h2_run_skippable)
		{
			if ((now - cinematic_since) % 1800 == 30)
				h2_run_log("harness", "cinematic: no skip point set (not skippable): watched");
		}
		else if (skipped_from == cinematic_since && skips >= 3)
		{
			if (skips++ == 3)
				h2_run_log("harness", "cinematic: skip loop (3 skips went back to tick %ld): watched", cinematic_since);
		}
		else
		{
			if (skipped_from != cinematic_since)
				skipped_from = cinematic_since, skips = 0;
			skips++;
			h2_run_log("harness", "skip the cinematic");
			main_skip_cinematic();
		}
	}
	/* (a tutorial's waits on the player's input - look up, look down, press
	this: training_look, 01a, 04a - pretended every 2 s while waited on) */
	if (!in_cinematic && (now - level_start) % 60 == 30)
	{
		long hs_runtime_waits_for_text(char const *needle);
		void player_control_action_test_pretend(void);
		struct player_control *control = local_player_get_player_index(0) != NONE ? player_control_get(0) : NULL;

		if (control && hs_runtime_waits_for_text("player0_looking_up"))
		{
			control->desired_angles.pitch = DEGREES_TO_RADIANS(40.0f);
			h2_run_log("harness", "input: looked up");
			last_fight = now;
		}
		else if (control && hs_runtime_waits_for_text("player0_looking_down"))
		{
			control->desired_angles.pitch = DEGREES_TO_RADIANS(-40.0f);
			h2_run_log("harness", "input: looked down");
			last_fight = now;
		}
		/* (a wait for the player to leave a volume - 01a's tv_start_spot,
		where the training wants a step forward: a few metres one way, then
		the others in turn, onto ground of the loaded BSP) */
		static long stepped_out_at = -100000;

		/* (only when nothing else moved the mission for 20 s, once in 10 s:
		music and flavour scripts wait for volumes to be left too - 06a) */
		if (local_player_get_player_index(0) != NONE && now - last_beat_tick >= 600 && now - stepped_out_at >= 300 &&
			hs_runtime_waits_for_text("(not (volume_test_object") &&
			player_get(local_player_get_player_index(0))->unit_index != NONE)
		{
			static int turn;

			stepped_out_at = now;
			long unit_index = player_get(local_player_get_player_index(0))->unit_index;
			real_point3d where, to;
			int k;

			object_get_origin(unit_index, &where);
			for (k = 0; k < 8; k++)
			{
				real angle = (real)((turn + k) % 8) * 0.785398f;
				char command[96];

				to.x = where.x + 4.0f * cosf(angle);
				to.y = where.y + 4.0f * sinf(angle);
				to.z = where.z + 0.3f;
				if (scenario_leaf_index_from_point(&to) == NONE)
					continue;
				snprintf(command, sizeof(command), "@goto %.2f %.2f %.2f", (double)to.x, (double)to.y, (double)to.z);
				main_test_goto(command);
				h2_run_log("harness", "input: stepped out of a volume a script waits to be left (%s)", command);
				break;
			}
			turn = (turn + k + 1) % 8;
		}
		if (hs_runtime_waits_for_text("player_action_test"))
		{
			player_control_action_test_pretend();
			h2_run_log("harness", "input: every action pretended");
		}
		/* (a wait for the player to look at someone - a10's tutorial: (
		objects_can_see_object (player0) <the tech> 15) -: the player faced
		at the living friendly bipeds within 20 m, the next one each time) */
		if (control && hs_runtime_waits_for_text("objects_can_see_object (player") &&
			!hs_runtime_waits_for_text("player0_looking_up") && !hs_runtime_waits_for_text("player0_looking_down") &&
			player_get(local_player_get_player_index(0))->unit_index != NONE)
		{
			static int look_turn;
			struct player_datum *player = player_get(local_player_get_player_index(0));
			struct object_iterator iterator;
			struct object_datum *object;
			real_point3d eye;
			long found = 0, chosen = NONE;
			real_point3d target = { 0.0f, 0.0f, 0.0f };

			object_get_origin(player->unit_index, &eye);
			eye.z += 0.6f;
			/* (what the script names first: a Halo CE ai's first living
			actor, or an object by name) */
			{
				long hs_runtime_waited_looks(long *targets, char *kinds, long maximum);
				long targets[8];
				char kinds[8];
				long n, looks = hs_runtime_waited_looks(targets, kinds, 8);
				static long looks_said = -1;

				if (looks != looks_said)
				{
					looks_said = looks;
					platform_log("autoplay: look-at: %ld things a script waits to be seen (first: kind %d, %lx)", looks,
						looks ? (int)kinds[0] : -1, looks ? (unsigned long)targets[0] : 0UL);
				}

				for (n = 0; n < looks && chosen == NONE; n++)
				{
					if (kinds[n] == 2)
					{
						/* (a flag's point at 0x24 of its 0x5C, Halo CE's and as
						h2_scripts.c reads Halo 2's) */
						memcpy(&target, (unsigned char const *)global_scenario_get()->cutscene_flags.address + 0x5C * targets[n] +
							0x24, sizeof(target));
						found = -1;
						chosen = player->unit_index;
						break;
					}
					if (kinds[n] == 1)
						chosen = object_index_from_name_index((short)targets[n]);
					else if (!h2_scripts_level_fast())
					{
						struct ai_script_actor_reference_iterator actors;
						struct actor_datum *actor;

						ai_index_actor_iterator_new(targets[n], &actors);
						while ((actor = ai_index_actor_iterator_next(&actors)) != NULL && chosen == NONE)
						{
							if (actor->meta.unit_index != NONE && object_try_and_get(actor->meta.unit_index))
								chosen = actor->meta.unit_index;
						}
					}
					if (chosen != NONE && object_try_and_get(chosen))
						target = object_get(chosen)->object.bounding_sphere_center, found = -1;
					else
						chosen = NONE;
				}
			}
			object_iterator_new(&iterator, _object_mask_biped, 0);
			while ((object = object_iterator_next(&iterator)) != NULL)
			{
				if (iterator.index == player->unit_index || TEST_FLAG(object->object.damage_flags, _object_dead_bit) ||
					main_test_is_enemy(main_test_player_team(player), object->object.owner_team_index) ||
					distance_squared3d(&object->object.bounding_sphere_center, &eye) > 20.0f * 20.0f)
					continue;
				if (found < 0)
					break;
				if (found++ == look_turn % 8 || chosen == NONE)
					chosen = iterator.index, target = object->object.bounding_sphere_center;
			}
			look_turn++;
			if (chosen != NONE)
			{
				real yaw = atan2f(target.y - eye.y, target.x - eye.x);
				real flat = sqrtf((target.x - eye.x) * (target.x - eye.x) + (target.y - eye.y) * (target.y - eye.y));

				control->desired_angles.yaw = yaw < 0.0f ? yaw + 2.0f * (real)_pi : yaw;
				control->desired_angles.pitch = atan2f(target.z - eye.z, MAX(flat, 0.1f));
				h2_run_log("harness", "input: looked at %s: %s (%ld near)", found < 0 ? "what a script waits to be seen" :
					"a friendly near", tag_get_name(object_get(chosen)->definition_index), found);
				last_fight = now;
				look_no_fire_tick = now;
			}
		}
	}
	/* (the fight: the nearest seen enemy faced and shot at, as cmds.py's;
	HALO_H2_RUN_PASSIVE=1: none - the H2EK reference runner's passive player) */
	if (getenv("HALO_H2_RUN_PASSIVE") && atoi(getenv("HALO_H2_RUN_PASSIVE")))
		;
	else if (!in_cinematic && now - last_fight >= 60)
	{
		last_fight = now;
		player_control_aim_test_command((now / 60) % 10 == 5 ? "near fight" : "face visible fight");
	}
	else if (!in_cinematic && now - last_fight == 1 && look_no_fire_tick != last_fight)
		player_control_aim_test_command("pad 0 0 0 0 1 55 fight");
	/* (the next step. fast, every 7.5 s: the player's enemies within 40 m
	killed (the fight here played out at once); else the enemies of the
	squads a sleeping script waits to be few (its next wave comes); else,
	with no beat for 20 s - or 2 minutes of that fighting with none -
	@autoplay's move to what the scripts wait for next. real: @autoplay's
	move only after 45 s with no beat) */
	/* (Halo CE fast: the near-enemy kill alone also every 2.5 s - a50's captain was killed by the
	return wave placed beside him before the 7.5 s step came; the rest keeps the 7.5 s pace) */
	static long last_full_step;
	boolean full_step;

	if (last_full_step > now)
		last_full_step = now;
	full_step = now - last_full_step >= (main_h2run_mode == 1 ? 225 : 450);
	if (!in_cinematic && now - level_start >= 600 && (full_step || (main_h2run_mode == 1 && !h2_scripts_level_fast() && now - last_step >= 75)) &&
		(main_h2run_mode == 1 || now - last_beat_tick >= 45 * 30))
	{
		short killed = 0, near = 0;

		last_step = now;
		if (full_step)
			last_full_step = now;
		if (main_h2run_mode == 1 && local_player_get_player_index(0) != NONE && now - last_beat_tick < 120 * 30)
		{
			struct player_datum *player = player_get(local_player_get_player_index(0));
			short team = main_test_player_team(player);

			if (player->unit_index != NONE)
			{
				struct object_iterator iterator;
				struct object_datum *object;
				real_point3d here;

				object_get_origin(player->unit_index, &here);
				object_iterator_new(&iterator, _object_mask_biped, 0);
				while ((object = object_iterator_next(&iterator)) != NULL)
				{
					if (iterator.index != player->unit_index && !TEST_FLAG(object->object.damage_flags, _object_dead_bit) &&
						main_test_is_enemy(team, object->object.owner_team_index) &&
						distance_squared3d(&object->object.position, &here) < 40.0f * 40.0f)
					{
						/* (one killed before that did not die - a scripted
						cannot-die actor - is left alone: the step goes on) */
						static long tried[64];
						static int tried_next;
						int t;

						for (t = 0; t < 64 && tried[t] != iterator.index; t++)
							;
						if (t < 64)
							continue;
						tried[tried_next++ % 64] = iterator.index;
						platform_log("autoplay: fight: %s (team %d, player's %d) killed", tag_get_name(object->definition_index),
							(int)object->object.owner_team_index, (int)team);
						main_test_harness_kill_unit(iterator.index);
						near++;
					}
				}
			}
			if (near)
				h2_run_log("harness", "fight: %d enemies within 40 m killed", (int)near);
			else if (full_step)
			{
				long hs_runtime_waited_ai(long *ai, char const **scripts, long maximum);
				short h2_ai_harness_kill_enemies(long ai_index, short player_team);
				long ai[32];
				char const *scripts[32];
				long n, waited = hs_runtime_waited_ai(ai, scripts, 32);

				for (n = 0; n < waited; n++)
				{
					if (!scripts[n] || (!strstr(scripts[n], "music") && !strstr(scripts[n], "breadcrumb")))
						killed += h2_scripts_level_fast() ? h2_ai_harness_kill_enemies(ai[n], team) : main_test_ce_kill_enemies(ai[n], team);
				}
				if (killed)
					h2_run_log("harness", "wave: %d enemies killed (%ld ai values waited on by sleeping scripts)", (int)killed, waited);
			}
		}
		/* (and a move at least once a minute, fighting or not: 06a's Flood
		keep coming within 40 m and the ai_place loops keep the beats going) */
		static long last_move;

		if (last_move > now)
			last_move = now;
		/* (Halo 2: no beat for 20 s; Halo CE: no script event either) */
		long quiet = h2_scripts_level_fast() ? now - last_beat_tick : MIN(now - last_beat_tick, now - last_activity_tick);

		if (full_step && ((!killed && !near && (main_h2run_mode != 1 || quiet >= 600)) ||
			(main_h2run_mode == 1 && now - last_move >= 1800 && (h2_scripts_level_fast() || quiet >= 600 || now - last_move >= 3600))))
		{
			long hs_runtime_waited_looks(long *targets, char *kinds, long maximum);
			static int look_holds;
			long look_targets[4];
			char look_kinds[4];

			last_move = now;
			/* (a script waits for the player to look at someone - a10's
			tech -: the look-at input turns to them; a step now would take
			the player into the next BSP, where they are not - held, 8 times) */
			/* (Halo 2: twice - 04a's always_get_banshee loops wait for the
			players NOT to see their flags all through the dogfight: the 8 holds
			cost 8 minutes) */
			if (hs_runtime_waited_looks(look_targets, look_kinds, 4) > 0 && look_holds < (h2_scripts_level_fast() ? 2 : 8))
			{
				look_holds++;
				h2_run_log("harness", "step held: a script waits for the player to look at something (%d)", look_holds);
			}
			else
			{
				if (!hs_runtime_waited_looks(look_targets, look_kinds, 4))
					look_holds = 0;
				steps++;
				h2_run_log("harness", "%s %ld", main_h2run_mode == 1 ? "step" : "assist: no beat for 45 s; step", steps);
				main_test_autoplay();
			}
		}
	}
	/* (HALO_H2_RUN_SHOTS: a shot at every beat and step - h2_run.c's
	pending one, the events since it was asked merged in - a third of a
	second apart at least; the game's own shot path, one a frame. Named
	<level>_<shot number>_<tick>_<first event's kind>; its "shot" line holds
	the step count and the first event) */
	if (h2_run_shots_every)
	{
		if (h2_run_shot_pending_count && now >= h2_run_shot_due && now - last_shot >= 10 && !halo_screenshot_name[0])
		{
			char kind[16];

			sscanf(h2_run_shot_pending, "%15s", kind);
			snprintf(name, sizeof(name), "%.8s_%04ld_%06ld_%s", level, ++shots, now, kind);
			csstrncpy(halo_screenshot_name, name, sizeof(halo_screenshot_name) - 1);
			real_point3d at = { 0.0f, 0.0f, 0.0f };

			if (local_player_get_player_index(0) != NONE && player_get(local_player_get_player_index(0))->unit_index != NONE)
				object_get_origin(player_get(local_player_get_player_index(0))->unit_index, &at);
			h2_run_log("shot", "%s step %ld at %.1f %.1f %.1f bsp %d events %ld: %s", name, steps, (double)at.x, (double)at.y,
				(double)at.z, (int)global_structure_bsp_index_get(), h2_run_shot_pending_count, h2_run_shot_pending);
			h2_run_shot_pending_count = 0;
			h2_run_shot_kind[0] = 0;
			last_shot = now;
		}
		else if (now < last_shot)
			last_shot = now;
		else if (now - last_shot >= 900 && !h2_run_shot_pending_count && !halo_screenshot_name[0])
		{
			snprintf(name, sizeof(name), "%.8s_%04ld_%06ld_%s", level, shots + 1, now, shots ? "time" : "start");
			shots++;
			csstrncpy(halo_screenshot_name, name, sizeof(halo_screenshot_name) - 1);
			h2_run_log("shot", "%s step %ld at - bsp %d events 0: 30 s with no beat", name, steps,
				(int)global_structure_bsp_index_get());
			last_shot = now;
		}
	}
	/* (the shots: a beat's, five seconds apart at least; one a minute) */
	else if (h2_run_shot_kind[0] && now - last_shot >= 150)
	{
		snprintf(name, sizeof(name), "%.3s_%06ld_%s", level, now, h2_run_shot_kind);
		csstrncpy(halo_screenshot_name, name, sizeof(halo_screenshot_name) - 1);
		h2_run_log("shot", "%s", name);
		h2_run_shot_kind[0] = 0;
		last_shot = now;
	}
	else if (now - last_shot >= 1800)
	{
		snprintf(name, sizeof(name), "%.3s_%06ld_minute", level, now);
		csstrncpy(halo_screenshot_name, name, sizeof(halo_screenshot_name) - 1);
		h2_run_log("shot", "%s", name);
		last_shot = now;
	}
	/* (stuck: no beat for 4 minutes - fast - or 10 - real: the script
threads and what they wait on logged, and the run ends) */
	if (now - last_beat_tick >= (main_h2run_mode == 1 ? 240 : 600) * 30)
	{
		void hs_runtime_log_threads(void);

		h2_run_log("harness", "end: stuck (no beat for %ld s)", (now - last_beat_tick) / 30);
		hs_runtime_log_threads();
		exit(4);
	}
	if (main_h2run_limit && now - level_start >= main_h2run_limit)
	{
		void hs_runtime_log_threads(void);

		h2_run_log("harness", "end: the limit (%ld s) reached", main_h2run_limit / 30);
		hs_runtime_log_threads();
		exit(3);
	}
}
#endif

static void main_test_goto(
	char const *command)
{
	real_point3d point;
	struct data_iterator iterator;
	struct player_datum *player;
	float yaw = 0.0f;
	char who[8] = "";
	int fields = command[1] == 'g' ? sscanf(command + 6, "%f %f %f %f %7s", &point.x, &point.y, &point.z, &yaw, who) : 0;
	boolean go = fields >= 3;

	/* ("@goto x y z yaw": the first local player's view turned to yaw
	degrees, level, too; "@goto x y z yaw local" or "... remote": this
	machine's players alone moved, or the other machines', the view not
	turned - a network game's players apart) */
	if (fields == 4)
	{
		/* (0 to 360: valid_euler_angles2d halts on a negative yaw) */
		yaw = fmodf(yaw, 360.0f);
		player_control_get(0)->desired_angles.yaw = DEGREES_TO_RADIANS(yaw < 0.0f ? yaw + 360.0f : yaw);
		player_control_get(0)->desired_angles.pitch = 0.0f;
	}

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		if (player->unit_index == NONE)
			continue;
		if (go && who[0] && (who[0] == 'l') != (player->local_player_index != NONE))
			continue;
		if (go)
			object_set_position(player->unit_index, &point, NULL, NULL);
		else
		{
			real_point3d where;

			object_get_origin(player->unit_index, &where);
			/* (and the loaded BSP, and its leaf there: NONE outside it) */
			platform_log("test command: @pos %.2f %.2f %.2f (bsp %d, leaf %ld)", where.x, where.y, where.z,
				(int)global_structure_bsp_index_get(), scenario_leaf_index_from_point(&where));
		}
	}
}

/* "@bsp P K": player P (-1 every player) stands in the middle of the Kth
switch trigger volume whose source is the loaded structure BSP (a
scenario's block of them, as players.c has it) */
static void main_test_bsp_switch_trigger(
	char const *arguments)
{
	struct scenario *scenario = global_scenario_get();
	long player_absolute_index = NONE;
	int wanted = 0;
	short index;
	int found = 0;

	sscanf(arguments, "%ld %d", &player_absolute_index, &wanted);
	for (index = 0; index < scenario->bsp_switch_trigger_volumes.count; index++)
	{
		struct main_test_bsp_switch_trigger_volume *switch_volume = TAG_BLOCK_GET_ELEMENT(
			&scenario->bsp_switch_trigger_volumes, index, struct main_test_bsp_switch_trigger_volume);
		struct scenario_trigger_volume *volume;
		real_point3d centre;
		struct data_iterator iterator;
		struct player_datum *player;

		if (player_absolute_index != -2 &&
			(switch_volume->source_structure_bsp_index != global_structure_bsp_index_get() || found++ != wanted))
		{
			continue;
		}
		volume = TAG_BLOCK_GET_ELEMENT(&scenario->trigger_volumes, switch_volume->trigger_volume_index,
			struct scenario_trigger_volume);
		if (volume->type == _scenario_trigger_volume_type_axis_aligned)
		{
			centre.x = (volume->bounds.x0 + volume->bounds.x1) / 2.0f;
			centre.y = (volume->bounds.y0 + volume->bounds.y1) / 2.0f;
			centre.z = (volume->bounds.z0 + volume->bounds.z1) / 2.0f;
		}
		else
		{
			real_matrix4x3 matrix;
			real_point3d middle = { volume->extents.i / 2.0f, volume->extents.j / 2.0f, volume->extents.k / 2.0f };

			matrix4x3_from_point_and_vectors(&matrix, &volume->position, &volume->forward, &volume->up);
			matrix4x3_transform_point(&matrix, &middle, &centre);
		}
		platform_log("test command: BSP switch trigger %d (%s, BSP %d to %d) at %.2f %.2f %.2f for player %ld", index,
			volume->name, (int)switch_volume->source_structure_bsp_index,
			(int)switch_volume->destination_structure_bsp_index, centre.x, centre.y, centre.z, player_absolute_index);
		/* ("@bsplist": every one listed, nobody moved) */
		if (player_absolute_index == -2)
			continue;
		data_iterator_new(&iterator, player_data);
		while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		{
			if (player->unit_index != NONE && (player_absolute_index == NONE ||
				DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == player_absolute_index))
			{
				object_set_position(player->unit_index, &centre, NULL, NULL);
			}
		}
		return;
	}
	if (player_absolute_index != -2)
		platform_log("test command: no BSP switch trigger %d from BSP %d", wanted, (int)global_structure_bsp_index_get());
}

/* (@fov) each local player's window as last drawn: the setting, the
vertical and horizontal fields of view (and the horizontal at 4:3), the
first-person weapon's (field_of_view.c), and where the unit's aim and its
aim assist's target land against the view's centre, the crosshair's (in
the window's pixels) */
static void main_test_field_of_view(
	void)
{
	long field_of_view_setting(void);
	real field_of_view_first_person_scale(short local_player_index);
	boolean render_camera_world_to_screen(const struct render_camera *camera, const struct render_frustum *frustum,
		const real_point3d *world_point, real_point2d *screen_point);
	short window_index;

	for (window_index = 0; window_index < MAXIMUM_WINDOWS; window_index++)
	{
		struct render_window const *window = &global_screenshot_count.windows[window_index];
		struct render_camera const *camera = &window->render_camera;
		struct render_frustum frustum;
		real width = (real)(camera->viewport_bounds.x1 - camera->viewport_bounds.x0);
		real height = (real)(camera->viewport_bounds.y1 - camera->viewport_bounds.y0);
		real vertical_tangent = tangent(camera->vertical_field_of_view * 0.5f);
		real first_person_scale;
		long unit_index;
		long target_index;
		real_point2d aim = { -1.0f, -1.0f };
		real_point2d target = { -1.0f, -1.0f };
		boolean aim_seen = FALSE;
		boolean target_seen = FALSE;

		if (window->console_window || window->local_player_index == NONE || width <= 0.0f || height <= 0.0f)
			continue;
		first_person_scale = field_of_view_first_person_scale(window->local_player_index);
		render_camera_build_frustum(camera, NULL, &frustum, TRUE);
		unit_index = player_control_get_unit_index(window->local_player_index);
		if (unit_index != NONE)
		{
			struct unit_datum *unit = unit_get(unit_index);
			real_point3d point;

			point_from_line3d(&camera->position, &unit->unit.aiming_vector, 20.0f, &point);
			aim_seen = render_camera_world_to_screen(camera, &frustum, &point, &aim);
		}
		target_index = player_control_get_target_object_index(window->local_player_index);
		if (target_index != NONE)
		{
			struct object_datum *object = object_get(target_index);

			target_seen = render_camera_world_to_screen(camera, &frustum, &object->object.bounding_sphere_center,
				&target);
		}
		platform_log("test command: field of view: window %d player %d setting %ld: vertical %.2f, horizontal %.2f "
			"(%dx%d), at 4:3 %.2f; first-person weapon at 4:3 %.2f (scale %.4f); aim %s %.2f %.2f from the centre; "
			"target %s %.2f %.2f",
			(int)window_index, (int)window->local_player_index, field_of_view_setting(),
			(double)RADIANS_TO_DEGREES(camera->vertical_field_of_view),
			(double)RADIANS_TO_DEGREES(2.0f * arctangent(vertical_tangent * width / height, 1.0f)), (int)width,
			(int)height, (double)RADIANS_TO_DEGREES(2.0f * arctangent(vertical_tangent * 4.0f / 3.0f, 1.0f)),
			(double)RADIANS_TO_DEGREES(2.0f * arctangent(vertical_tangent * 4.0f / 3.0f / first_person_scale, 1.0f)),
			(double)first_person_scale, aim_seen ? "at" : "off-screen",
			(double)(aim.x - (camera->viewport_bounds.x0 + width * 0.5f)),
			(double)(aim.y - (camera->viewport_bounds.y0 + height * 0.5f)),
			target_index == NONE ? "none" : target_seen ? "at" : "off-screen",
			(double)(target.x - (camera->viewport_bounds.x0 + width * 0.5f)),
			(double)(target.y - (camera->viewport_bounds.y0 + height * 0.5f)));
	}
}

static void main_test_camera(
	char const *arguments)
{
	float x, y, z, yaw, pitch;
	FILE *file;

	if (sscanf(arguments, "%f %f %f %f %f", &x, &y, &z, &yaw, &pitch) == 5 &&
		(file = fopen("d:\\camera.txt", "w")) != NULL)
	{
		real yaw_radians = DEGREES_TO_RADIANS(yaw), pitch_radians = DEGREES_TO_RADIANS(pitch);

		fprintf(file, "%f %f %f\n%f %f %f\n%f %f %f\n%f\n", x, y, z,
			cosine(yaw_radians) * cosine(pitch_radians), sine(yaw_radians) * cosine(pitch_radians), sine(pitch_radians),
			-cosine(yaw_radians) * sine(pitch_radians), -sine(yaw_radians) * sine(pitch_radians), cosine(pitch_radians),
			DEGREES_TO_RADIANS(70.0f));
		fclose(file);
		director_load_camera();
	}
}
#endif

#ifdef HALO_LINUX
/* (HALO_RENDER_PROFILE=1) the main thread's frame outside the render and
the present, by step, every 300 frames: the frame timing's "other" (with
the tick on its thread: the main loop's own work before the render, the
networked game's above all, and the wait for the tick after the present) */
enum
{
	_main_split_loop,
	_main_split_loop_menus,
	_main_split_loop_looks,
	_main_split_input,
	_main_split_network_start,
	_main_split_time_ui,
	_main_split_player_control,
	_main_split_network_end,
	_main_split_camera_engine,
	_main_split_join,
	_main_split_render,
	_main_split_present,
	NUMBER_OF_MAIN_SPLITS
};
static int main_split_enabled = -1;
static unsigned long long main_split_last, main_split_us[NUMBER_OF_MAIN_SPLITS];
static unsigned long main_split_frames;
/* (the frame's own, for the frame-hitch line: always measured, a few clock
reads a frame) */
static unsigned long long main_split_frame_us[NUMBER_OF_MAIN_SPLITS], main_split_frame_started;

static void main_split_mark(int step)
{
	extern unsigned long long vita_host_time_us(void) __attribute__((weak));
	unsigned long long now;

	if (!vita_host_time_us)
		return;
	if (main_split_enabled < 0)
	{
		const char *setting = getenv("HALO_RENDER_PROFILE");

		main_split_enabled = setting && atoi(setting) != 0;
	}
	now = vita_host_time_us();
	if (step >= 0 && main_split_last)
	{
		if (main_split_enabled > 0)
			main_split_us[step] += now - main_split_last;
		main_split_frame_us[step] += now - main_split_last;
	}
	main_split_last = now;
}

/* the frame-hitch lines' other parts: the waits the game thread's steps may
hold (load_profile.c: the cache file thread, the texture and sound caches,
the file calls; lruv_cache.c: the cache lock; dsound_sdl.c: the mixer's
lock), a map copy going on (the map's decompression into the cache
partition: the memory card's busiest), and on the Vita each core's busy
share and the helpers' run times (vita_fourth_core.c) */
extern volatile unsigned long long halo_cache_lock_wait_us[2];
extern volatile unsigned long long halo_mixer_game_wait_us __attribute__((weak));
#ifdef HALO_VITA
int vita_host_frame_cores(char *line, int size, int describe);
#endif
/* (network_coop.c: a co-op client's frames held for the host) */
int network_coop_client_pace_note(char *line, int size);

/* the game thread's frames are counted from one drawn frame to the next: a
loop that draws nothing (a co-op client held for its host, a tick not yet
due) runs again at once, and its steps add to the drawn frame's, so a gap
between two drawn frames is named whole. TRUE at a drawn frame's end (or
one not drawn for 5 s), when the frame's counts start again */
static boolean main_split_report(boolean presented)
{
	static const char *const names[NUMBER_OF_MAIN_SPLITS] =
		{ "loop", "loop_menus", "loop_looks", "input", "network_start", "time+ui", "player_control", "network_end", "camera+engine", "tick_join",
		"render", "present" };
	static unsigned long long lock_wait_before, mixer_wait_before;
	static unsigned long loops;
	char line[900];
	int n = 0, index;
	extern unsigned long long vita_host_time_us(void) __attribute__((weak));
	unsigned long long now, total, lock_wait, mixer_wait;

	if (!vita_host_time_us)
		return TRUE;
	loops++;
	now = vita_host_time_us();
	if (!presented && main_split_frame_started && now - main_split_frame_started < 5000000ull)
		return FALSE;
	{
		/* (a frame over 100 ms, from the last frame's end to this one's:
		the game thread's steps that frame, by name - "loop" is the main
		loop's top (a map's load, a revert, a save), "present" holds the
		wait for the worker - and what it waited for, so a hitch with no
		texture decoded, no shader and no wait for the worker says what it
		was, on the hardware too, with no switch on) */
		static unsigned long hitches;

		lock_wait = halo_cache_lock_wait_us[0];
		mixer_wait = &halo_mixer_game_wait_us ? halo_mixer_game_wait_us : 0;
		total = main_split_frame_started && now > main_split_frame_started ? now - main_split_frame_started : 0;
		if (total > 100000ull && hitches < 1000)
		{
			unsigned long long marked = 0;
			char cores[900];

			hitches++;
			for (index = 0; index < NUMBER_OF_MAIN_SPLITS; index++)
			{
				marked += main_split_frame_us[index];
				if (main_split_frame_us[index] >= 1000ull || index != _main_split_loop)
					n += snprintf(line + n, sizeof(line) - n, " %s %.1f", names[index], (double)main_split_frame_us[index] / 1000.0);
			}
			n += snprintf(line + n, sizeof(line) - n, ", other %.1f", (double)(total > marked ? total - marked : 0) / 1000.0);
			if (loops > 1 && n < (int)sizeof(line))
				n += snprintf(line + n, sizeof(line) - n, "; %lu loops drew nothing%s", loops - 1, presented ? "" : " (nor this one)");
			if (n < (int)sizeof(line) - 2 &&
				network_coop_client_pace_note(line + n + 2, (int)sizeof(line) - n - 2) > 0)
			{
				line[n] = ';';
				line[n + 1] = ' ';
				n += (int)strlen(line + n);
			}
			if (lock_wait - lock_wait_before >= 1000ull && n < (int)sizeof(line))
				n += snprintf(line + n, sizeof(line) - n, "; cache lock waits %.1f ms", (double)(lock_wait - lock_wait_before) / 1000.0);
			if (mixer_wait - mixer_wait_before >= 1000ull && n < (int)sizeof(line))
				n += snprintf(line + n, sizeof(line) - n, "; mixer lock waits %.1f ms", (double)(mixer_wait - mixer_wait_before) / 1000.0);
			if (cache_files_precache_in_progress() && n < (int)sizeof(line))
				n += snprintf(line + n, sizeof(line) - n, "; a map copy in progress");
			platform_log("frame-hitch: %.1f ms on the game thread:%s", (double)total / 1000.0, line);
			if (halo_load_profile_describe(line, sizeof(line)))
				platform_log("frame-hitch waits: %s", line);
#ifdef HALO_VITA
			if (vita_host_frame_cores(cores, sizeof(cores), 1) > 0)
				platform_log("frame-hitch cores: %s", cores);
#else
			(void)cores;
#endif
			n = 0;
		}
		else
		{
			/* (the samples go on; the holds noted are this frame's) */
#ifdef HALO_VITA
			vita_host_frame_cores(NULL, 0, 0);
#endif
			network_coop_client_pace_note(line, 0);
		}
		memset(main_split_frame_us, 0, sizeof(main_split_frame_us));
		main_split_frame_started = now;
		lock_wait_before = lock_wait;
		mixer_wait_before = mixer_wait;
		loops = 0;
	}
	if (main_split_enabled <= 0 || ++main_split_frames % 300)
		return TRUE;
	for (index = 0; index < NUMBER_OF_MAIN_SPLITS; index++)
	{
		n += snprintf(line + n, sizeof(line) - n, " %s %.2f", names[index], (double)main_split_us[index] / 1000.0 / 300.0);
		main_split_us[index] = 0;
	}
	platform_log("main-split (ms/frame):%s", line);
	return TRUE;
}
#define MAIN_SPLIT(step) main_split_mark(step)
#endif

void main_loop(
	void)
{
	boolean render_frame;
	long connection;
#ifdef HALO_LINUX
	boolean tick_running = FALSE;
	boolean simulate;
	boolean presented;
#endif

	if (!game_in_editor())
	{
		csstrncpy(main_globals.soloplayer_map_name, "levels\\b30\\b30", NUMBEROF(main_globals.soloplayer_map_name)-1);
		main_globals.soloplayer_map_name[NUMBEROF(main_globals.soloplayer_map_name)-1] = '\0';
	}

	main_globals.want_to_be_at_main_menu = !game_in_editor();
	main_globals.switch_to_structure_bsp_index = NONE;
	main_globals.halt_time_scale = TRUE;

	console_initialize();
	debug_keys_initialize();
	game_initialize();
	console_startup();
	main_setup_connection();
	main_initialize_time();

	while (TRUE)
	{
#ifdef HALO_LINUX
		main_test_commands_update();
		{
			/* (Halo 2's own main menu, the dev switch HALO_H2_MENU=1: its
			level asked for from this engine's main menu, once -
			port/linux/game/h2_menu.c) */
			void h2_menu_main_menu_update(void);

			h2_menu_main_menu_update();
		}
		{
			/* (the Online menus' live backdrop - a30's bsp, a scene pack's -
			switched to or from here, between frames, before the menus'
			cameras: menu_backdrop.c) */
			void menu_backdrop_update(void);

			menu_backdrop_update();
		}
		{
			/* (the Halo 3 menus' camera behind the screen opened, its
			point written here, between frames: menu_functions.c) */
			void menu_functions_scenes_update(void);

			menu_functions_scenes_update();
		}
		/* (perf/vita-fable: the loop's top split for the main-split line -
		the Vita's Nov 2 logs put 21-34 ms a frame in "loop" in game) */
		MAIN_SPLIT(_main_split_loop_menus);
		{
			/* (the scene packs built meanwhile loaded beside the map, its
			tag table grown, between frames: scene_packs.c) */
			void scene_packs_update(void);
			void player_models_update(void);
			void player_cosmetics_update(void);
			void h2_emblem_update(void);
			void forge_net_frame(void);
			void game_rules_net_frame(void);

			scene_packs_update();
			/* (network Forge's lobby: the host's hellos to its joiners and
			their answers, port/linux/game/forge_net.inc) */
			forge_net_frame();
			/* (an Infection game's lobby: the host asks each joiner whether
			it plays Infection, port/linux/game/infection_net.c) */
			game_rules_net_frame();
			/* (the player models from Custom Edition maps: the maps folder
			looked through once, the settings panel's choice taken:
			player_models.c) */
			player_models_update();
			/* (the settings panel's armour and visor colours taken:
			player_cosmetics.c) */
			player_cosmetics_update();
			{
				void player_looks_update(void);

				/* (what each player wears: player_looks.c) */
				player_looks_update();
			}
			/* (Halo 2 emblems: each player's unit given its own, h2_emblem.c) */
			h2_emblem_update();
			{
				void h2_loading_reveal_frame(void);

				/* (a Halo 2 level's loading screen taken down once its
				first view is whole: h2_loading.c) */
				h2_loading_reveal_frame();
			}
			{
				void h2_map_picture_test_frame(void);

				/* (tests: "@h2picture name") */
				h2_map_picture_test_frame();
			}
		}
		MAIN_SPLIT(_main_split_loop_looks);
		main_host_commands_update();
		{
			void halo_shader_tour_update(void);

			halo_shader_tour_update();
		}
#endif
		if (!game_in_editor())
		{
			if (main_globals.switch_to_structure_bsp_index!=NONE)
			{
				main_switch_to_structure_bsp_private();
			}

			if (main_globals.lost_map)
			{
				main_lost_map_private();
			}

			if (main_globals.won_map)
			{
				main_won_map_private();
			}

			if (main_globals.respawn)
			{
				main_respawn_private();
			}

			if (main_globals.save_map_completed)
			{
				main_saving_map_private();
			}

			if (main_globals.defer_map_change)
			{
				main_change_map_name();
			}

			if (main_globals.revert_map)
			{
				main_revert_map_private();
			}

			if (main_globals.skip_cinematic)
			{
				main_skip_cinematic_private();
			}

			if (main_globals.reset_map)
			{
				main_reset_map_private();
			}

			if (main_globals.save_core)
			{
				main_save_core_private();
			}

			if (main_globals.load_core)
			{
				main_load_core_private();
			}

			if (main_globals.want_to_be_at_main_menu)
			{
#ifdef HALO_LINUX
				/* port: a game left with the menus' live background chosen
				fades to black first (port/linux/game/menu_backdrop.c) */
				int menu_backdrop_leave_hold(void);

				/* (a game a failed structure bsp switch left with no bsp
				leaves at once, no fade: Halo 2 "must abort game"
				(main_switch_structure_bsp); its frames held for the fade
				ran the game on in a bsp that is not there) */
				boolean structure_bsp_lost = game_in_progress() && !main_globals.main_menu_scenario_loaded && !global_structure_bsp;

				if (structure_bsp_lost || !menu_backdrop_leave_hold())
#endif
				main_menu_load();
			}

			if (main_globals.load_last_solo_level)
			{
				main_load_last_solo_map();
			}

			if (main_globals.run_xdemos)
			{
				main_run_demos_private();
			}

			if (main_globals.skip)
			{
				main_skip_private();
			}

			if (main_globals.queue_map)
			{
				main_queue_map_private();
			}
#ifdef HALO_LINUX
			/* port: a lobby's precache whose start waited for the textures'
			loads (cache_files_give_time_to_precache), started once they are
			done: a host's map choice has no other ask */
			if (cache_files_precache_deferred(main_globals.multiplayer_map_name))
			{
				cache_files_give_time_to_precache(main_globals.multiplayer_map_name);
			}
#endif
		}
		else if (main_globals.reset_map)
		{
			main_reset_map_private();
		}

		profile_frame_start();
#ifdef HALO_LINUX
		halo_frame_timing(_frame_timing_frame_start, 0);
		MAIN_SPLIT(_main_split_loop);
		/* (frame interpolation: the setting as this frame has it, and the
		frame's times for its pacing) */
		halo_interpolation_latch();
		{
			extern unsigned long long vita_host_time_us(void) __attribute__((weak));

			main_interpolation_pacing.frame_started_us = vita_host_time_us ? vita_host_time_us() : 0;
			main_interpolation_pacing.slept_us = 0;
			main_interpolation_pacing.joined_us = 0;
			main_interpolation_pacing.update_ticks = 0;
		}
		presented = FALSE;
		main_test_hitch();
#endif
		input_frame_begin();
		input_update();
		input_abstraction_update();
		shell_idle();
		event_manager_update();
		telnet_console_process();

		if (!shell_application_is_paused())
		{
			render_frame = TRUE;

#ifdef HALO_DEDICATED_SERVER
			/* the dedicated server's hosting and commands
			(port/linux/game/dedicated_server.c); none of the tests' sessions */
			dedicated_server_update(main_globals.main_menu_scenario_loaded, main_globals.seconds_elapsed);
			/* the in-game chat's host: its settings sent, its lines relayed
			(port/linux/game/game_chat.c) */
			game_chat_update();
			MAIN_SPLIT(_main_split_input);
#elif defined(HALO_LINUX)
			/* automated system link tests (port/linux/game/network_test.c) */
			network_test_update(main_globals.main_menu_scenario_loaded, main_globals.seconds_elapsed);
			/* the offline bots' playlist (port/linux/game/bots_playlist.c) */
			bots_playlist_update(main_globals.main_menu_scenario_loaded, main_globals.seconds_elapsed);
			system_link_shortcut_update(main_globals.main_menu_scenario_loaded);
			/* the in-game chat (port/linux/game/game_chat.c): the host's
			settings, the party's lines, a typed line, the panel's mutes */
			game_chat_update();
			test_input_main_menu(main_globals.main_menu_scenario_loaded);
			MAIN_SPLIT(_main_split_input);
#endif
			connection = main_globals.connection;
			if (connection==_game_connection_network_client)
			{
				if (!network_game_client_start_frame())
				{
					display_error_when_main_menu_loaded(6);
					error(_error_silent, "the game host went down");
					network_game_abort();
				}
			}
			else if (connection==_game_connection_network_server)
			{
				if (!network_game_client_start_frame())
				{
					display_error_when_main_menu_loaded(1);
					error(_error_silent, "the game host went down");
					network_game_abort();
				}
				else if (!network_game_server_start_frame())
				{
					display_error_when_main_menu_loaded(1);
					error(_error_silent, "the game host went down");
					network_game_abort();
				}
			}
			else if (connection==_game_connection_film_playback)
			{
				break;
			}

#ifdef HALO_LINUX
			MAIN_SPLIT(_main_split_network_start);
#endif
			main_update_time();
			process_ui_widgets();
			bink_playback_update();
#ifdef HALO_LINUX
			MAIN_SPLIT(_main_split_time_ui);
#endif

			if ((!game_in_editor() && (input_key_is_down(_key_end) || input_key_is_down(_key_escape))) || editor_should_exit())
			{
				main_movie_stop();

				if (!game_engine_running())
				{
#ifdef HALO_LINUX
					if (!main_globals.reset_map)
						platform_log("escape or end key: the map starts over");
#endif
					main_reset_map();
				}
			}

			if (game_in_progress())
			{
#ifdef HALO_LINUX
				simulate = FALSE;
#endif
				terminal_update();

#ifdef HALO_LINUX
				/* (port: a game a failed structure bsp switch left with no bsp
				- the main menu loaded at the next frame's top, above - runs
				and draws nothing more: player control's aim assist looked the
				camera's leaf up in the missing bsp (the dev Vita's Cairo, Nov
				11: data abort in bsp3d_test_point), the view points' capture
				its camera's (the harness: global_structure_bsp_get's assert)) */
				if (!global_structure_bsp)
					render_frame = FALSE;
				else
#endif
				if (!console_update() || main_globals.connection!=_game_connection_local)
				{
#ifdef HALO_LINUX
					simulate = TRUE;
#endif
					debug_keys_update();
					cheats_update();
					player_control_update((real)main_globals.halt_time_scale*main_globals.seconds_elapsed);
#ifdef HALO_LINUX
					MAIN_SPLIT(_main_split_player_control);
#endif

					connection = main_globals.connection;
					if (connection>_game_connection_local && connection<=_game_connection_network_server && !network_game_client_end_frame())
					{
						display_error_when_main_menu_loaded(1);
						network_game_abort();
					}
#ifdef HALO_LINUX
					MAIN_SPLIT(_main_split_network_end);
#endif

#ifdef HALO_LINUX
					/* (port: with the tick on its thread it runs alongside
					this frame's render instead, below) */
					if (!halo_tick_thread_enabled())
					{
						halo_frame_timing(_frame_timing_tick_start, 0);
						halo_view_points_capture();
						/* (HALO_STRESS_DECALS, as tick_thread.c does it there) */
						{
							void decals_stress_update(void);

							decals_stress_update();
						}
						game_time_update((real)main_globals.halt_time_scale*main_globals.seconds_elapsed);
						halo_frame_timing(_frame_timing_tick_end, 0);
						main_interpolation_pacing.update_ticks = game_time_get_elapsed();
						main_interpolation_reference(game_time_get_tick_fraction());
						/* (frame interpolation draws from the poses as each
						tick left them: render_interpolation.c) */
						if (halo_interpolation_enabled())
						{
							void render_tick_poses_capture(void);
							void render_tick_poses_publish(void);

							render_tick_poses_capture();
							render_tick_poses_publish();
						}
					}
#else
					game_time_update((real)main_globals.halt_time_scale*main_globals.seconds_elapsed);
#endif

					render_frame = main_globals.main_menu_scenario_loaded ||
						(main_globals.halt_time_scale &&
							(game_time_get_paused() || game_time_get_elapsed()>0 || game_time_get_speed()<1.0f));
#ifdef HALO_LINUX
					/* frames between ticks too (render_interpolation.c),
					while two a tick fit (main_interpolation_pacing); else
					one a tick, as without */
					if (halo_interpolation_enabled() && main_interpolation_two_a_tick())
						render_frame = main_globals.main_menu_scenario_loaded || main_globals.halt_time_scale;
#endif
					render_frame &= !game_engine_running() || game_time_get()>=3;
#ifdef HALO_LINUX
					/* (port: a failed structure bsp switch left none, the
					main menu on its way: nothing drawn or moved in it -
					game_time.c) */
					if (!global_structure_bsp)
					{
						render_frame = FALSE;
						simulate = FALSE;
					}
					else
					{
#endif
					collision_log_continue_period(1);
					director_update((real)main_globals.halt_time_scale*main_globals.seconds_elapsed);
					observer_update((real)main_globals.halt_time_scale*main_globals.seconds_elapsed);
#ifdef HALO_LINUX
					}
#endif
#ifdef HALO_LINUX
					/* (port: Forge's monitor, a spike: what it holds goes
					where the camera just went, before the tick starts;
					port/linux/game/forge.c) */
					{
						void forge_update(void);
						void menu_scene_objects_update(void);

						forge_update();
						/* (and command mode's commander: port/linux/game/command.c) */
						{
							void command_update(void);

							command_update();
						}
						/* (and the characters in the Halo 3 menus'
						scenes: port/linux/game/menu_scene_objects.c) */
						menu_scene_objects_update();
					}
#endif
					collision_log_end_period();
					game_engine_update_non_deterministic((real)main_globals.halt_time_scale*main_globals.seconds_elapsed);
#ifdef HALO_LINUX
					MAIN_SPLIT(_main_split_camera_engine);
#endif
				}

#ifdef HALO_LINUX
				/* (port: with the tick on its thread it runs after this
				point, so the save check waits for the tick: below) */
				if (main_globals.saving_map && !halo_tick_thread_enabled())
#else
				if (main_globals.saving_map)
#endif
				{
					main_save_map_private();
				}

#ifdef HALO_LINUX
				if (simulate && halo_tick_thread_enabled())
				{
					/* (the cameras just updated: view_distance.c) */
					halo_view_points_capture();
					halo_tick_thread_start((real)main_globals.halt_time_scale*main_globals.seconds_elapsed);
					main_tick_pacing_tick_started();
					tick_running = TRUE;
				}
#endif
				if (render_frame && !debug_no_drawing)
				{
					profile_render_start();
#ifdef HALO_LINUX
					{
						/* (debug) HALO_ELAPSED_STATS=1: the elapsed ticks the
						render sees (game_time.c), counted every 300 frames */
						static int stats = -1;
						static unsigned long seen[4], frames;

						if (stats < 0)
							stats = getenv("HALO_ELAPSED_STATS") && atoi(getenv("HALO_ELAPSED_STATS"));
						if (stats)
						{
							short elapsed = game_time_get_elapsed();

							seen[elapsed <= 0 ? 0 : elapsed >= 3 ? 3 : elapsed]++;
							if (++frames % 300 == 0)
							{
								platform_log("render elapsed ticks: 0:%lu 1:%lu 2:%lu 3+:%lu", seen[0], seen[1], seen[2], seen[3]);
								memset(seen, 0, sizeof(seen));
							}
						}
					}
					halo_frame_timing(_frame_timing_render_start, 0);
					render_interpolation_frame_begin();
					{
						/* (harness) HALO_RENDER_SLOWDOWN=<factor>: the render
						takes that many times as long (a sleep for the rest),
						as HALO_TICK_SLOWDOWN the tick (tick_thread.c) */
						extern unsigned long long vita_host_time_us(void) __attribute__((weak));
						extern void vita_host_sleep_us(unsigned long microseconds) __attribute__((weak));
						extern double atof(const char *text);
						static real slowdown = -1.0f;
						unsigned long long render_started = vita_host_time_us ? vita_host_time_us() : 0;

						if (slowdown < 0.0f)
						{
							const char *setting = getenv("HALO_RENDER_SLOWDOWN");

							slowdown = setting ? (real)atof(setting) : 0.0f;
						}
						main_game_render((double)main_globals.seconds_elapsed);
						if (slowdown > 1.0f && render_started && vita_host_sleep_us)
							vita_host_sleep_us((unsigned long)((slowdown - 1.0f) * (real)(vita_host_time_us() - render_started)));
					}
					render_interpolation_frame_end();
					halo_frame_timing(_frame_timing_render_end, 0);
#else
					main_game_render((double)main_globals.seconds_elapsed);
#endif
					profile_render_end();
				}
			}
#ifdef HALO_DEDICATED_SERVER
			/* (a dedicated server: no loading screen either) */
			else if (FALSE)
#else
			else
#endif
			{
				profile_render_start();
				main_pregame_render();
				profile_render_end();
			}

#ifdef HALO_LINUX
			MAIN_SPLIT(_main_split_render);
			halo_frame_timing(_frame_timing_present_start, 0);
#endif
			main_rasterizer_throttle();

			if (render_frame && !debug_no_drawing)
			{
				main_present_frame();
#ifdef HALO_LINUX
				presented = TRUE;
#endif
			}
#ifdef HALO_LINUX
			halo_frame_timing(_frame_timing_present_end, 0);
			MAIN_SPLIT(_main_split_present);
			if (tick_running)
			{
				extern unsigned long long vita_host_time_us(void) __attribute__((weak));
				unsigned long long join_started = vita_host_time_us ? vita_host_time_us() : 0;

				main_tick_pacing_presented();
				halo_tick_thread_join();
				if (join_started)
					main_interpolation_pacing.joined_us = vita_host_time_us() - join_started;
				{
					extern volatile short halo_render_elapsed_ticks;

					main_interpolation_pacing.update_ticks = halo_render_elapsed_ticks;
				}
				main_interpolation_reference(halo_render_tick_fraction_get());
				main_tick_pacing_joined();
				MAIN_SPLIT(_main_split_join);
				halo_frame_timing_tick_threaded(halo_tick_thread_last_us() * 1000ull);
				tick_running = FALSE;
			}
			else if (halo_tick_thread_enabled())
			{
				/* (a frame with no tick elapsed no game time for the next
				frame's render to count down: game_time.c) */
				extern volatile short halo_render_elapsed_ticks;
				halo_render_elapsed_ticks = 0;
			}
			/* (port) the save check comes after the tick, as on the Xbox,
			where the tick ran before it in the same frame: a save the
			tick's scripts ask for is then taken at the top of the next
			frame, before the next tick. Checked before the threaded tick
			instead, the save landed a tick late, after the script's next
			step had already run - cinematic_skip_start's
			(sleep_until (not (game_saving)) 1) (not (game_reverted))
			was past when the checkpoint was taken, so skipping a cinematic
			reverted to a checkpoint inside it and replayed it */
			if (halo_tick_thread_enabled() && game_in_progress() && main_globals.saving_map)
			{
				main_save_map_private();
			}
#endif
		}

		input_frame_end();
		profile_frame_end();
#ifdef HALO_LINUX
		/* (frame interpolation: the frame's times for the pacing, and the
		frames presented, those of a new tick and those between, for the
		frame-timing line: frame_timing.c) */
		main_interpolation_frame_end(presented);
		{
			/* (paused: the pause menu's frames, which draw no tick either way;
			between: frame interpolation's frames between two ticks) */
			boolean paused = presented && game_in_progress() && game_time_get_paused();

			halo_frame_timing_presented(presented, presented && !paused && game_in_progress() &&
				halo_interpolation_enabled() && !render_interpolation_frame_drew_new_tick(), paused,
				halo_interpolation_enabled(), main_interpolation_two_a_tick());
		}
		halo_frame_timing(_frame_timing_frame_end, game_in_progress() ? (unsigned long)game_time_get() : 0);
		if (main_split_report(presented))
			halo_load_profile_frame_end();
		/* (port) a Halo 2 level's derived bitmaps the cache file thread
		parked: made here, on the game thread, with the load's open of the
		map (h2_texture_source.h) */
		{
			void h2_texture_source_pump_tick(void);

			h2_texture_source_pump_tick();
		}
		{
			void halo_net_detail_report(void);

			halo_net_detail_report();
		}
#endif
		main_frame_rate_debug();

		if (main_globals.restart_time)
		{
			main_globals.restart_time = FALSE;
			main_reset_time();
			main_globals.halt_time_scale = TRUE;
		}
	}

	error(_error_silent, "end of saved film");
	main_exit();

	return;
}

/* ---------- private code */

/* (@deck / @deckpos, above) */
void main_test_deck(
	char const *arguments,
	boolean go)
{
	char name[64];
	float forward = 0.0f, left = 0.0f, height = 0.3f;
	struct object_iterator iterator;
	struct object_datum *object;
	long player_index = local_player_get_player_index(0);
	struct player_datum *player = player_index != NONE ? player_get(player_index) : NULL;

	if (!player || player->unit_index == NONE || sscanf(arguments, "%63s %f %f %f", name, &forward, &left, &height) < 1)
		return;
	object_iterator_new(&iterator, _object_mask_device | _object_mask_vehicle | _object_mask_scenery, 0);
	while ((object = object_iterator_next(&iterator)) != NULL)
	{
		real_matrix4x3 const *root;
		real_point3d start, local, where;
		real_vector3d down;
		struct collision_result collision;

		if (!strstr(tag_get_name(object->definition_index), name))
			continue;
		root = object_get_node_matrix(iterator.index, 0);
		object_get_origin(player->unit_index, &where);
		if (!go)
		{
			matrix4x3_inverse_transform_point(root, &where, &local);
			platform_log("test command: @deckpos %.2f %.2f %.2f, in %s's root %.2f %.2f %.2f (root at %.2f %.2f %.2f)", where.x,
				where.y, where.z, name, local.x, local.y, local.z, root->position.x, root->position.y, root->position.z);
			return;
		}
		start = object->object.bounding_sphere_center;
		start.x += root->forward.i * forward + root->left.i * left;
		start.y += root->forward.j * forward + root->left.j * left;
		start.z += root->forward.k * forward + root->left.k * left + object->object.bounding_sphere_radius;
		set_real_vector3d(&down, 0.0f, 0.0f, -2.0f * object->object.bounding_sphere_radius);
		while (collision_test_vector(FLAG(_collision_test_objects_bit) | FLAG(_collision_test_objects_machines_bit) |
			FLAG(_collision_test_objects_scenery_bit) | FLAG(_collision_test_objects_vehicles_bit) |
			FLAG(_collision_test_front_facing_surfaces_bit), &start, &down, player->unit_index, &collision))
		{
			if (collision.object_index == iterator.index)
			{
				where = collision.point;
				where.z += height;
				object_set_position(player->unit_index, &where, NULL, NULL);
				set_real_vector3d(&object_get(player->unit_index)->object.translational_velocity, 0.0f, 0.0f, 0.0f);
				platform_log("test command: @deck %s %08lx node %d at %.2f %.2f %.2f", name, (unsigned long)iterator.index,
					(int)collision.node_index, where.x, where.y, where.z);
				return;
			}
			/* (another object over it: on past it) */
			start = collision.point;
			start.z -= 0.01f;
			down.k *= 1.0f - collision.t;
			if (down.k > -0.05f)
				break;
		}
		platform_log("test command: @deck %s: nothing of it under %.2f %.2f", name, start.x, start.y);
		return;
	}
	platform_log("test command: @deck %s: no such object", name);
}

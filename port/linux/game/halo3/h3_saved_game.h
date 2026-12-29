/*
H3_SAVED_GAME.H

port: a Halo 3 mission's last checkpoint kept in the profile's folder (h3_saved_game.c).

Halo 3 writes the profile's saved game when the player picks SAVE AND QUIT: the game reverted to its last checkpoint
and that state written. It writes none at the checkpoints themselves (they stay in memory and on the console's cache
drive) and none in co-op. RESUME SOLO GAME then begins the mission from that state.

This engine's game state is the one image the engine saves (savegame_h3.bin, beside the Halo CE campaign's
savegame.bin); what the Halo 3 campaign keeps with a checkpoint beside it - the mission's scripts, squads, machines,
objectives, AI tasks and sound - goes in a second file, savegame_h3_campaign.bin. Both are taken back only together,
on a level made the same way, of the same mission and difficulty; else the mission begins from its start and the
player is told why.
*/

#ifndef H3_SAVED_GAME_H
#define H3_SAVED_GAME_H

#include "cseries.h"

/* whether the level loaded is one of Halo 3's missions, whose saved game is savegame_h3.bin (h2_port_stubs.c's
halo2_save_file_name) */
boolean h3_saved_game_level(void);

/* (h3_pause.c, SAVE AND QUIT, after the engine wrote its game state) the campaign's side written beside it */
void h3_saved_game_write(void);

/* (h3_menu.c) RESUME SOLO GAME asked (TRUE) - the level's next load may take the saved game -, or another start */
void h3_saved_game_resume_asked(boolean asked);

/* (h3_campaign.c) a saved game taken at this level's start, whose campaign side is to be put back
(h3_saved_game_apply) */
boolean h3_saved_game_taken(void);
/* (h3_campaign.c, the level's first update) the campaign side put back into what the checkpoint keeps: FALSE if it
could not be */
boolean h3_saved_game_apply(void);
/* (h3_film.c) this level's game begun from the profile's saved game: a film of it, which plays back from the
mission's start, is not recorded (Halo 3 wrote the loaded game state into the film: saved_film_notify_game_state_load) */
boolean h3_saved_game_resumed(void);
/* (h3_campaign.c) a mission begun from its start: the saved game of this profile let go */
void h3_saved_game_discard(char const *why);

/* ---------- (h3_campaign.c) what a checkpoint keeps, part by part */

/* the parts' count */
long h3_campaign_checkpoint_part_count(void);
/* (a part's size, put with no buffer: any - the encounters' tag data. A cast, not ~0UL: the 64-bit builds' long is
32 bits - tools/lp64_rewrite.py -, a literal's suffix is not rewritten) */
#define H3_CHECKPOINT_PART_ANY_SIZE ((unsigned long)-1)
/* part `index`: its id and its size as the checkpoint has it now (the encounters' part: any size when put); copied out
(put FALSE) or in (put TRUE) when a buffer of that size is given */
unsigned long h3_campaign_checkpoint_part(long index, unsigned long *id, void *buffer, unsigned long size, boolean put);
/* whether one of Halo 3's own missions is loaded (its scripts read; not ODST's, not Firefight's, not a multiplayer level) */
boolean h3_campaign_mission_loaded(void);
boolean h3_campaign_mission_named(void);
/* whether the last checkpoint can be written and taken back on a fresh load (why not, in words), and its tick */
boolean h3_campaign_checkpoint_writable(char *why, unsigned long why_size, long *tick);
/* the checkpoint in a line, for the log */
void h3_campaign_checkpoint_line(char *line, unsigned long size);
/* (h3_saved_game_apply) every part put: the checkpoint is this level's to go back to */
void h3_campaign_checkpoint_parts_put(void);

#endif

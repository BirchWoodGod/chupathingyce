/*
GAME_MANAGER.H

(port) The menus' GAME MANAGER, its GAMES page (game_manager.c): each game the player has, whether it is installed, how many
maps, what they take on the card and one status - Good or Needs attention - with the details behind it: files missing,
truncated or changed, a Halo 2 level out of date. The checks (headers, and the SHA-256 of Halo 2's levels against the
manifest the PC helper writes) run on a thread of their own, with a progress line: the files are gigabytes on the PS Vita.
*/

#ifndef GAME_MANAGER_H
#define GAME_MANAGER_H

enum
{
	_game_manager_halo_ce,
	_game_manager_halo2,
	_game_manager_halo3,
	NUMBER_OF_GAME_MANAGER_GAMES,
	GAME_MANAGER_MAXIMUM_ISSUES = 24,
};

/* what is wrong with a file, for the menus to say in the player's language (not words here: game_manager.c runs on a thread) */
enum
{
	_game_manager_issue_not_a_map,
	_game_manager_issue_longer_than_header,
	_game_manager_issue_missing,
	_game_manager_issue_truncated,
	_game_manager_issue_changed_size,
	_game_manager_issue_changed_content,
	_game_manager_issue_out_of_date,
	_game_manager_issue_unreadable,
};

struct game_manager_issue
{
	int kind;
	/* the map's or level's name, no extension */
	char name[40];
};

struct game_manager_game
{
	int installed;
	int map_count;
	unsigned long long bytes;
	/* 0 not checked, 1 checking (progress), 2 good, 3 needs attention */
	int state;
	int progress;
	/* what is wrong (the first few; issue_count is all of them) */
	struct game_manager_issue issues[GAME_MANAGER_MAXIMUM_ISSUES];
	int issue_count;
	/* a manifest was found, and its files checked by their content */
	int manifest_used;
	/* a Halo 2 level the builder has since changed: its files can be deleted for it to be made again */
	int outdated_levels;
};

/* the checks begun (again) on their thread, unless one is running */
void game_manager_scan(void);
/* a game's state, as it stands (copied under the lock) */
void game_manager_get(int game, struct game_manager_game *out);
/* the old Halo 2 level files found deleted (an earlier insider's builder's: no longer used, each level is made as it
loads); how many */
int game_manager_delete_outdated(void);

#endif

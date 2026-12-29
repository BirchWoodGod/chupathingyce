/*
H3_SOUND_BANKS.H

The samples of MCC's Halo 3 sounds (h3_sound_banks.c): MCC keeps them out
of its maps, in FMOD sound banks beside them (halo3\fmod\pc: sfx.fsb and one
bank for each language's dialogue, each with a .fsb.info list), as Vorbis
whose setup headers the banks leave out. The setup headers are read from
the player's own halo3.dll, in their own MCC install, when the banks open;
nothing of FMOD's is in this engine. docs/reading/mcc_halo3_sound_banks.md
describes the files.

A sound tag's permutation names its stream by a number (the gestalt's
permutation, 0x10), the same number the bank's .info list gives each of its
streams: that is the one lookup here.

The install is the setting halo3.mcc_folder (HALO_H3_MCC_FOLDER: MCC's
folder, or its halo3 folder), else the folder the maps are in when it is
MCC's (its parent holds fmod\pc and halo3.dll), else MCC's in a Steam
library. Without the DLL or the banks nothing opens, and Halo 3 levels on
MCC's maps keep the sounds they had before (one log line says why). A
Workshop level's item's own banks open beside MCC's (h3_sound_banks_item).
*/

#ifndef __H3_SOUND_BANKS_H
#define __H3_SOUND_BANKS_H

#include "cseries.h"

/* the banks for the maps of a folder (the game's path of MCC's maps folder,
as h3_cache_open takes it): TRUE when they are open (opened once; again
only for another folder). why (why_size) says what is missing */
boolean h3_sound_banks_open(
	char const *maps_directory,
	char *why,
	long why_size);
boolean h3_sound_banks_ready(void);

/* a stream by its number (a permutation's 0x10): TRUE when a bank has it
and its samples can be decoded here, with its samples a channel, channels
(as decoded: quad and 5.1 streams come mixed to stereo), rate and bytes in
the bank */
boolean h3_sound_banks_find(
	unsigned long number,
	unsigned long *frames,
	int *channels,
	long *rate,
	unsigned long *bytes);

/* (a Workshop level loaded) its item's own banks - every <name>.fsb with
its .fsb.info in the item's halo3\fmod\pc (or fmod\pc), sfx.<name>.fsb in
the items seen - opened beside MCC's once those are open, their streams
found by number before MCC's while the level is loaded: item_folder the
item's folder as the game names it (d:\maps_halo3_workshop\<id>\); NULL or
"" for none, the last item's closed. Their Vorbis setup headers come from
MCC's halo3.dll as MCC's do. The banks open */
long h3_sound_banks_item(
	char const *item_folder);

/* whether a bank lists the stream (decodable here or not) */
boolean h3_sound_banks_listed(
	unsigned long number);

/* a stream's samples decoded: 16-bit, interleaved (*pcm, malloc'd - free
it), *frames a channel; FALSE when it cannot be (safe on any thread) */
boolean h3_sound_banks_decode(
	unsigned long number,
	short **pcm,
	unsigned long *frames);

#endif

/*
NET_FUZZ_FORGE_FILE.C

A map variant file from another player (File Share, a friend's, a network
Forge or map variant game's layout), read by forge_files.c's
forge_file_decode, every version (1 to 11: mode markers, the boundary, the
lobby camera, the blank canvas's removed-placement list, the mode settings).

The file's CRC-32 covers its whole payload, so a fuzzer's change past the
header is refused at the checksum and the checks after it are never
reached (net_fuzz_forge's layout pieces stop there). The input's first byte
says what this target makes right before reading the rest:
  bit 0  the header's payload size (the bytes after the header)
  bit 1  the checksum
  bit 2  read as Blood Gulch's (the expected map), else any map's
A file taken must pass the layout's own checks, be written again and read
back the same (the writer's and the reader's rules one).

The seeds (net_fuzz_cases/forge_file): forge_files_test --write-seeds DIR
writes each version's sample with its first byte 3.

Built as net_fuzz_forge.c is, by run_net_fuzz_test.sh (sec120).
*/

#include "../../linux/game/forge_files.c"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void fuzz_put_u32(
	unsigned char *bytes,
	int offset,
	unsigned int value)
{
	bytes[offset] = (unsigned char)value;
	bytes[offset + 1] = (unsigned char)(value >> 8);
	bytes[offset + 2] = (unsigned char)(value >> 16);
	bytes[offset + 3] = (unsigned char)(value >> 24);
}

static void fuzz_fail(
	char const *what)
{
	fprintf(stderr, "forge_file: %s\n", what);
	abort();
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	static unsigned char bytes[FORGE_FILE_MAXIMUM_SIZE + 1];
	static unsigned char written[FORGE_FILE_MAXIMUM_SIZE];
	static struct forge_file_layout layout;
	static struct forge_file_layout again;
	char why[128];
	int length, mode, result, written_size;

	if (size < 1 || size - 1 > sizeof(bytes))
		return 0;
	mode = data[0];
	length = (int)(size - 1);
	memcpy(bytes, data + 1, (size_t)length);
	if ((mode & 1) && length >= FORGE_FILE_HEADER_SIZE)
		fuzz_put_u32(bytes, 56, (unsigned int)(length - FORGE_FILE_HEADER_SIZE));
	if ((mode & 2) && length >= FORGE_FILE_HEADER_SIZE)
		fuzz_put_u32(bytes, 60, forge_file_crc32(0, bytes + FORGE_FILE_HEADER_SIZE, length - FORGE_FILE_HEADER_SIZE));
	result = forge_file_decode(bytes, length, (mode & 4) ? "bloodgulch" : NULL, &layout, why, (int)sizeof(why));
	if (result != _forge_file_ok)
	{
		/* (a refused file leaves nothing of it) */
		static struct forge_file_layout const empty;

		if (memcmp(&layout, &empty, sizeof(empty)))
			fuzz_fail("a refused file left a layout");
		return 0;
	}
	if (forge_file_layout_check(&layout, NULL) != _forge_file_ok)
		fuzz_fail("a file taken fails the layout's checks");
	if (layout.pack_count > FORGE_FILE_MAXIMUM_PACKS || layout.path_count > FORGE_FILE_MAXIMUM_PATHS ||
		layout.record_count > FORGE_FILE_MAXIMUM_RECORDS || layout.canvas.entry_count > FORGE_FILE_MAXIMUM_CANVAS_ENTRIES)
	{
		fuzz_fail("a count past its table");
	}
	written_size = forge_file_encode(&layout, written, (int)sizeof(written), &result);
	if (written_size <= 0 || result != _forge_file_ok)
		fuzz_fail("a file taken cannot be written again");
	if (forge_file_decode(written, written_size, NULL, &again, why, (int)sizeof(why)) != _forge_file_ok)
		fuzz_fail("a file written again is refused");
	if (memcmp(&layout, &again, sizeof(layout)))
		fuzz_fail("a file written again reads back otherwise");
	return 0;
}

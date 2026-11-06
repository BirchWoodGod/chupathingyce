/*
XGPU_STAGE_DUMP.H

(port, debug) HALO_STAGE_DUMP=<existing directory>: each draw of a
screenshot frame (@shot) as the device made it - its texture stages (the
texture's words, its first texels' hash, the description, the sampler state,
the texcoord scale), the pixel program's combiner words and the program
text it was translated to - written to <directory>/draws-<frame>.txt, the
program texts beside it once each (program-<hash>.txt). The GL device
(d3d8_gl.c) and the Vita's (d3d8_gxm.c, also the gxm-null harness) write
the same lines, so two runs at the same camera diff draw by draw.
Included by the two device files only.
*/

#ifndef __XGPU_STAGE_DUMP_H
#define __XGPU_STAGE_DUMP_H

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *stage_dump_buffer;
static unsigned long stage_dump_length, stage_dump_size, stage_dump_draws;

static const char *stage_dump_directory(void)
{
	static int read;
	static const char *directory;

	if (!read)
	{
		read = 1;
		directory = getenv("HALO_STAGE_DUMP");
		if (directory && !*directory)
			directory = NULL;
	}
	return directory;
}

static __attribute__((format(printf, 1, 2))) void stage_dump_printf(const char *format, ...)
{
	va_list arguments;
	int length;

	if (stage_dump_size - stage_dump_length < 4096)
	{
		unsigned long size = stage_dump_size ? stage_dump_size * 2 : (1UL << 20);
		char *buffer = (char *)realloc(stage_dump_buffer, size);

		if (!buffer)
			return;
		stage_dump_buffer = buffer;
		stage_dump_size = size;
	}
	va_start(arguments, format);
	length = vsnprintf(stage_dump_buffer + stage_dump_length, stage_dump_size - stage_dump_length, format, arguments);
	va_end(arguments);
	if (length > 0 && (unsigned long)length < stage_dump_size - stage_dump_length)
		stage_dump_length += (unsigned long)length;
}

static unsigned long stage_dump_hash(const void *data, unsigned long bytes)
{
	const unsigned char *p = (const unsigned char *)data;
	unsigned long hash = 2166136261UL, index;

	for (index = 0; p && index < bytes; index++)
		hash = (hash ^ p[index]) * 16777619UL;
	return hash;
}

/* the program text, written once by its hash; the hash returned */
static unsigned long stage_dump_program(const char *text)
{
	unsigned long hash = text ? stage_dump_hash(text, strlen(text)) : 0;
	char path[512];
	FILE *file;

	if (!text || !stage_dump_directory())
		return hash;
	snprintf(path, sizeof(path), "%s/program-%08lx.txt", stage_dump_directory(), hash);
	if ((file = fopen(path, "r")) != NULL)
	{
		fclose(file);
		return hash;
	}
	if ((file = fopen(path, "w")) != NULL)
	{
		fputs(text, file);
		fclose(file);
	}
	return hash;
}

/* a draw's indices: their count and the hash of their first 48 less the
first (the same mesh hashes the same wherever its vertices lie) */
static void stage_dump_mesh(const unsigned short *indices, unsigned long count)
{
	unsigned long index, hash = 2166136261UL;

	for (index = 0; indices && index < count && index < 48; index++)
	{
		unsigned short delta = (unsigned short)(indices[index] - indices[0]);

		hash = (hash ^ (delta & 0xff)) * 16777619UL;
		hash = (hash ^ (delta >> 8)) * 16777619UL;
	}
	stage_dump_printf(" mesh %lu %08lx\n", count, hash);
}

/* the frame's draws: written when the frame is a screenshot's, else forgotten */
static void stage_dump_frame_end(int screenshot, unsigned long frame)
{
	if (screenshot && stage_dump_directory() && stage_dump_length)
	{
		char path[512];
		FILE *file;

		snprintf(path, sizeof(path), "%s/draws-%05lu.txt", stage_dump_directory(), frame);
		if ((file = fopen(path, "w")) != NULL)
		{
			fwrite(stage_dump_buffer, 1, stage_dump_length, file);
			fclose(file);
		}
	}
	stage_dump_length = 0;
	stage_dump_draws = 0;
}

#endif

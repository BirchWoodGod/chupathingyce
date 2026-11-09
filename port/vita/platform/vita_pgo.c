/*
VITA_PGO.C

The PGO training build's profile writer (configure.py --vita-pgo-generate:
never a release). That build's clang side is compiled with clang's
front-end instrumentation (-fprofile-instr-generate) and linked with
compiler-rt's profile runtime as for bare metal (tools/vita_build.py): its
counters live in the __llvm_prf_* sections the linker bounds. Nothing
writes them at exit on the Vita (no atexit file writer, and the game's
exit is not a clean one), so the frame-timing line (frame_timing.c, every
HALO_FRAME_TIMING frames) calls halo_vita_pgo_report, which writes the
whole raw profile - the counters so far, a running total - to
HALO_PGO_FILE every HALO_PGO_EVERY lines (default 4): first to
HALO_PGO_FILE.tmp, then renamed, so the file pulled after a run is whole.
`llvm-profdata merge` of the pulled files makes the profile a
--pgo-profile build is optimised with.
*/

#include "platform.h"

#ifdef HALO_VITA_PGO_GENERATE

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* (compiler-rt's InstrProfilingInternal.h: the writer's interface) */
typedef struct pgo_io_vector
{
	const void *data;
	size_t element_size;
	size_t element_count;
	int zero_padding;
} pgo_io_vector;

struct pgo_writer;
typedef uint32_t (*pgo_write_proc)(struct pgo_writer *writer, pgo_io_vector *vectors, uint32_t vector_count);
typedef struct pgo_writer
{
	pgo_write_proc write;
	void *context;
} pgo_writer;

int lprofWriteData(pgo_writer *writer, void *value_data_reader, int skip_name_data);
void *lprofGetVPDataReader(void);

/* (the symbol an instrumented object asks for to bring the runtime in) */
int __llvm_profile_runtime;

static uint32_t pgo_write_file(pgo_writer *writer, pgo_io_vector *vectors, uint32_t vector_count)
{
	FILE *file = (FILE *)writer->context;
	static const char zeroes[64];
	uint32_t index;

	for (index = 0; index < vector_count; index++)
	{
		size_t size = vectors[index].element_size * vectors[index].element_count;

		if (vectors[index].data)
		{
			if (size && fwrite(vectors[index].data, 1, size, file) != size)
				return 1;
		}
		else if (vectors[index].zero_padding)
		{
			while (size)
			{
				size_t part = size < sizeof(zeroes) ? size : sizeof(zeroes);

				if (fwrite(zeroes, 1, part, file) != part)
					return 1;
				size -= part;
			}
		}
		else if (size && fseek(file, (long)size, SEEK_CUR) != 0)
			return 1;
	}
	return 0;
}

void halo_vita_pgo_report(void)
{
	static int lines;
	static int every;
	static const char *path;
	char temporary[512];
	pgo_writer writer;
	FILE *file;
	int failed;

	if (!every)
	{
		const char *text = getenv("HALO_PGO_EVERY");

		every = text && atoi(text) > 0 ? atoi(text) : 4;
		path = getenv("HALO_PGO_FILE");
		if (!path || !*path)
			path = "ux0:data/halo-pgo.profraw";
	}
	if (++lines % every)
		return;
	snprintf(temporary, sizeof(temporary), "%s.tmp", path);
	file = fopen(temporary, "wb");
	if (!file)
	{
		platform_log("pgo: cannot write %s", temporary);
		return;
	}
	writer.write = pgo_write_file;
	writer.context = file;
	failed = lprofWriteData(&writer, lprofGetVPDataReader(), 0);
	failed |= fclose(file);
	if (failed)
	{
		platform_log("pgo: writing %s failed", temporary);
		return;
	}
	remove(path);
	if (rename(temporary, path) != 0)
		platform_log("pgo: profile left in %s (rename failed)", temporary);
	else
		platform_log("pgo: profile written to %s (line %d)", path, lines);
}

#endif

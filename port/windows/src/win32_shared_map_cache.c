/* win32_shared_map_cache.c

The Linux dedicated server's shared map cache (port/linux/src/shared_map_cache.c: HALO_MAP_CACHE,
sv_map_cache, -mapcache) is not on Windows: it is made of POSIX file locks and renames that one machine's
several servers take turns on, and a Windows server is one per folder. Its four calls say so (cache_files_windows.c
then copies a map into the server's own slots, as without a shared cache); built only into `ninja windows-server`. */

#if defined(HALO_DEDICATED_SERVER) && defined(_WIN32)

#include <windows.h>

int shared_map_cache_enabled(void)
{
	return 0;
}

HANDLE shared_map_cache_open(const char *name, unsigned long checksum, long file_length)
{
	(void)name, (void)checksum, (void)file_length;
	return INVALID_HANDLE_VALUE;
}

int shared_map_cache_build_begin(const char *name, unsigned long checksum, long file_length, long size,
	HANDLE *handle)
{
	(void)name, (void)checksum, (void)file_length, (void)size;
	*handle = INVALID_HANDLE_VALUE;
	return -1;
}

HANDLE shared_map_cache_build_end(int finished, long file_length)
{
	(void)finished, (void)file_length;
	return INVALID_HANDLE_VALUE;
}

#else
typedef int win32_shared_map_cache_unused;
#endif

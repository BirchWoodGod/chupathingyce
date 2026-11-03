/*
HALO_VITA_PATHS.H

The Vita app's data folder: settings, logs, saves, maps, caches, Forge,
friends. The Halo 2 preview (configure.py --vita-variant h2preview:
HALO_VITA_H2_PREVIEW) has its own, so Halo CE's data and saves are never
read or written by it. (Both halves of the Vita build include it: the
game's clang side and the SDK's GCC side.)
*/

#ifndef __HALO_VITA_PATHS_H
#define __HALO_VITA_PATHS_H

/* the stable app's folder (HCEV00001) from 1.2.0, where Halo CE's game
files are: ux0:data/project-ark. 1.1.x's is ux0:data/haloce-vita, which the
stable app renames to project-ark at its first start (vita_main.c), and
read where only it is there (the insider app's reads: vita_host_stable_folder) */
#define HALO_VITA_STABLE_DATA_DIRECTORY "ux0:data/project-ark"
#define HALO_VITA_OLD_DATA_DIRECTORY "ux0:data/haloce-vita"

#ifdef HALO_VITA_H2_PREVIEW
#define HALO_VITA_DATA_DIRECTORY "ux0:data/haloce-vita-h2"
#elif defined(HALO_VITA_INSIDER)
/* (the insider app, PARK00001: everything it writes in its own folder;
Halo CE's game files - maps, default.xbe, movies, MCC's content - read from
the stable app's when its own has none, never written there: vita_main.c,
HALO_READ_FALLBACK) */
#define HALO_VITA_DATA_DIRECTORY "ux0:data/project-ark-insider"
#else
#define HALO_VITA_DATA_DIRECTORY HALO_VITA_STABLE_DATA_DIRECTORY
#endif

#endif

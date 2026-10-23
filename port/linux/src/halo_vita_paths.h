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

#ifdef HALO_VITA_H2_PREVIEW
#define HALO_VITA_DATA_DIRECTORY "ux0:data/haloce-vita-h2"
#else
#define HALO_VITA_DATA_DIRECTORY "ux0:data/haloce-vita"
#endif

#endif

#!/bin/sh
# Random combiner states through the Vita's fragment program generator
# (fragment_cg_fuzz.c), their Cg written as <hash>.fp.cg for the device's
# compiler: copy the folder to Vita3K's memory card and start the Vita build
# with HALO_SHADER_PRECOMPILE=ux0:data/project-ark/<folder> (vita_gxm.c);
# halo.log names each program that does not compile ("shader precompile:
# ... does not compile"). Nov 3 2026: 3400 of them (range clamps on, the
# kinds of states the game uses) all compiled in Vita3K.
#   run_fragment_cg_fuzz.sh <folder> [count] [seed] [clamps 0|1]
# Needs a configured tree (build/linux/platform_msvc_semantics.h).
set -e
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../.." && pwd)
folder=${1:?folder}
mkdir -p "$folder"
tool=${TMPDIR:-/tmp}/fragment_cg_fuzz.$$
cd "$root"
clang --target=i686-linux-gnu -m32 -fms-extensions -fshort-wchar -malign-double -fcommon -fno-strict-aliasing -fwrapv \
	-O1 -g -std=gnu11 -D_GNU_SOURCE -DHALO_LINUX_PLATFORM_LAYER -DHALO_GXM_NULL=1 -Wno-microsoft-anon-tag \
	-Wno-pragma-pack -Wno-ignored-attributes -Wno-unknown-pragmas -ffunction-sections \
	-include port/linux/include/halo_linux_prefix.h -include build/linux/platform_msvc_semantics.h \
	-Iport/linux/src -Iport/linux/include -Isource -Isource/cseries -idirafter port/include/xdk -Iport/vita/include \
	"$here/fragment_cg_fuzz.c" port/linux/src/xgpu_text.c -Wl,--gc-sections -o "$tool"
"$tool" "$folder" "${2:-1000}" "${3:-1}" "${4:-1}"
rm -f "$tool"
echo "$(ls "$folder" | wc -l) programs in $folder"

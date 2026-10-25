#!/bin/sh
# Halo 2 (MCC)'s sound effects made Xbox ADPCM (port/linux/src/h2_sound_codec.c,
# port/linux/game/h2_gestalt.c, with port/third_party/opus's decoder and the
# port's zlib), each built with AddressSanitizer and UBSan, 32-bit as the Vita
# and the Linux game are where the compiler can (else as the host is):
#   h2_sound_test.c  synthetic streams (sines through the converter, the copy
#                    of a 22 kHz mono stream, cut-off, stopping and garbage
#                    outputs, Opus packets of the TOC alone), and with the
#                    player's own maps their sound gestalt and sounds
# With HALO_TEST_H2_MAPS (a folder with zanzibar.map, shared.map and
# sounds_neutral.dat of MCC's Halo 2, default Steam's) the second part runs;
# with python3 and libopus its decodes are also compared with
# tools/h2mcc/h2_sound_reference.py's (HALO_TEST_H2_REFERENCE, a folder made
# here when there is none).
#   CC  the compiler (default clang if there is one, else cc)
set -e
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../.." && pwd)
out=${TMPDIR:-/tmp}/h2_sound_test.$$
. "$here/test_out.sh"
test_out_begin "$out"
cc=${CC:-$(command -v clang >/dev/null 2>&1 && echo clang || echo cc)}
mkdir -p "$out/obj"
sanitize="-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer"
opus="$root/port/third_party/opus"
opus_flags="-DOPUS_BUILD -DVAR_ARRAYS -DHAVE_LRINTF -DHAVE_LRINT -I$opus/include -I$opus/celt -I$opus/silk"
bits=-m32
echo 'int main(void) { return 0; }' > "$out/probe.c"
$cc $bits $sanitize "$out/probe.c" -o "$out/probe" 2>/dev/null && "$out/probe" || bits=
export ASAN_OPTIONS=detect_leaks=1:exitcode=99 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1:exitcode=98
status=0

# (Opus and zlib once, without the sanitizers: vendored code, a different test)
objects=
for source in $(cat "$opus/sources.txt"); do
	object="$out/obj/opus_$(echo "$source" | tr / _).o"
	$cc $bits -std=gnu11 -O2 $opus_flags -w -c "$opus/$source" -o "$object"
	objects="$objects $object"
done
for source in adler32 crc32 inffast inflate inftrees uncompr zutil; do
	object="$out/obj/zlib_$source.o"
	$cc $bits -std=gnu11 -O2 -DZ_PREFIX -Dz_errmsg=z_port_errmsg -w -c "$root/port/third_party/zlib/$source.c" -o "$object"
	objects="$objects $object"
done

$cc $bits $sanitize -g -O1 -fwrapv -fno-strict-aliasing -std=gnu11 -D_GNU_SOURCE -Wall -Wextra -Wno-unused-parameter \
	-I"$here/h2_sound_shim" -I"$root/port/linux/game" -I"$root/port/linux/src" -I"$root/port/third_party/ffmpeg-wma" $opus_flags \
	-o "$out/h2_sound_test" "$here/h2_sound_test.c" "$root/port/linux/src/h2_sound_codec.c" \
	"$root/port/third_party/ffmpeg-wma/wma_decoder.c" \
	"$root/port/linux/src/xbox_adpcm_encoder.c" "$root/port/linux/game/h2_gestalt.c" "$root/port/linux/game/h2_cache.c" \
	$objects -lm

maps=${HALO_TEST_H2_MAPS:-$HOME/.local/share/Steam/steamapps/common/Halo The Master Chief Collection/halo2/h2_maps_win64_dx11}
if [ -f "$maps/zanzibar.map" ] && [ -f "$maps/shared.map" ] && [ -f "$maps/sounds_neutral.dat" ]; then
	reference=${HALO_TEST_H2_REFERENCE:-$out/reference}
	if [ ! -f "$reference/index.txt" ] && command -v python3 >/dev/null 2>&1; then
		names=$(sed -n 's/^\t"\(sound[^"]*\)".*/\1/p' "$here/h2_sound_test.c" | head -0)
		python3 -I "$root/tools/h2mcc/h2_sound_reference.py" "$maps" "$reference" \
			'sound\weapons\smg\fire' 'sound\weapons\magnum\magnum_fire' 'sound\weapons\battle_rifle\fire_burst' \
			'sound\weapons\plasma_rifle\plasma_rifle_fire' 'sound\weapons\shotgun\fire' 'sound\weapons\sniper_rifle\fire' \
			'sound\weapons\rocket_launcher\fire' 'sound\weapons\needler\fire' 'sound\weapons\frag_grenade\frag_expl' \
			'sound\vehicles\warthog\new_warthog_left\track1\loop' 'sound\vehicles\ghost\ghost_left\track1\loop' \
			'sound\characters\footsteps\chief\dirt\walk' 'sound\characters\footsteps\chief\water_shallow\run' \
			'sound\materials\hard\terrain_stone\stone_med' 'sound\weapons\impacts_riccs\bullet_impact_metal_thick' \
			'sound\ui\shield_hit' 'sound\ui\shield_charge\charge\loop' 'sound\ui\pickup_health' \
			'sound\characters\masterchief\mc_warthog_d_enter' 'sound\dialog\combat\masterchief\death' \
			'sound\dialog\combat\masterchief\pain' 'sound\characters\bodyfalls\generic_non_havok' \
			'sound\weapons\flag\flag_ready' 'sound\vehicles\warthog\jeep_crash_hard' > "$out/reference.log" 2>&1 || reference=
	fi
	if [ -n "${reference:-}" ] && [ -f "$reference/index.txt" ]; then
		"$out/h2_sound_test" --maps "$maps" --reference "$reference" || status=1
	else
		"$out/h2_sound_test" --maps "$maps" || status=1
	fi
else
	"$out/h2_sound_test" || status=1
	echo "SKIP: the player's Halo 2 maps (HALO_TEST_H2_MAPS) are not here; the synthetic tests ran"
fi
test_out_done $status
exit $status

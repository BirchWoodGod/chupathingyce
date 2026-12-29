"""Halo 3 on MCC's maps: the sound banks' reader
(port/linux/game/halo2/h3_sound_banks.c, docs/reading/mcc_halo3_sound_banks.md).

The reader is compiled with fsb5.c, the repo's stb_vorbis and zlib's crc32
against a stand-in for the engine's headers, and run on an install made up
here, with no game file: a short Vorbis stream FFmpeg's libvorbis encodes
from a sine, its packets put in an FSB5 bank as FMOD lays them out (each a
16-bit size and the packet, the setup header named by its CRC-32 only), the
bank's .info list, and a 64-bit DLL whose table holds the setup header as a
base header with a run of bytes put over it. The stream decoded must be the
one FFmpeg decodes from the Ogg file (its samples, and its sample count).

Refused: a DLL whose table has no header with the bank's CRC (the banks
don't open, with a reason), and a stream whose CRC no header has (not found).

Also: a stream of four mono layers (MCC's quad sounds) is one Vorbis stream
of four channels, given out mixed to stereo (MCC's 5.1 streams are read the
same way; libvorbis's own 5.1 streams are not made here: their residue type
2 over five channels is one stb_vorbis decodes otherwise than FFmpeg, and
MCC's banks have none); a
Workshop item's own bank (its halo3/fmod/pc/sfx.<name>.fsb) is found
beside MCC's while it is open, and not once it is closed.
Skipped without a C compiler or without FFmpeg's libvorbis encoder."""
import shutil
import struct
import subprocess
import zlib
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
HALO2 = ROOT / "port" / "linux" / "game" / "halo2"
STB = ROOT / "port" / "third_party" / "stb"
ZLIB = ROOT / "port" / "third_party" / "zlib"

STUB_CSERIES = r"""
#ifndef CSERIES_H
#define CSERIES_H
typedef int boolean;
#define TRUE 1
#define FALSE 0
#define NONE (-1)
#endif
"""
STB_UNIT = r"""
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "stb_vorbis.c"
"""
HARNESS = r"""
#include <dirent.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "cseries.h"
#include "h3_sound_banks.h"
void platform_log(char const *f, ...) { va_list a; va_start(a, f); vfprintf(stderr, f, a); va_end(a); fputc('\n', stderr); }
void platform_translate_path(const char *x, char *h, unsigned long n) { snprintf(h, n, "%s", x); }
int halo2_files_mcc_install(char *p, unsigned long n) { (void)p; (void)n; return 0; }
void *posix_directory_open(const char *path) { return opendir(path); }
int posix_directory_next(void *d, char *name, unsigned long size)
{
	struct dirent *e;
	while ((e = readdir((DIR *)d)) != NULL)
		if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) { snprintf(name, size, "%s", e->d_name); return 1; }
	return 0;
}
void posix_directory_close(void *d) { closedir((DIR *)d); }
int posix_find_entry_case_insensitive(const char *dir, const char *name, char *result, unsigned long size)
{
	DIR *d = opendir(dir);
	struct dirent *e;
	int found = 0;
	if (!d) return 0;
	while (!found && (e = readdir(d)) != NULL)
		if (!strcasecmp(e->d_name, name)) { snprintf(result, size, "%s", e->d_name); found = 1; }
	closedir(d);
	return found;
}
/* harness MAPS OUT NUMBER...: each number's stream decoded to OUT/<number>.raw;
an argument item:<folder> opens a Workshop item's banks (item: none) */
int main(int argc, char **argv)
{
	char why[200];
	int i;
	if (!h3_sound_banks_open(argv[1], why, sizeof(why))) { printf("refused: %s\n", why); return 1; }
	for (i = 3; i < argc; i++)
	{
		unsigned long n, frames = 0, bytes = 0, got = 0;
		int channels = 0; long rate = 0; short *pcm = NULL; char path[600]; FILE *f;
		if (!strncmp(argv[i], "item:", 5)) { printf("item %ld\n", h3_sound_banks_item(argv[i] + 5)); continue; }
		n = strtoul(argv[i], NULL, 16);
		if (!h3_sound_banks_find(n, &frames, &channels, &rate, &bytes)) { printf("%08lx none\n", n); continue; }
		if (!h3_sound_banks_decode(n, &pcm, &got)) { printf("%08lx failed\n", n); continue; }
		snprintf(path, sizeof(path), "%s/%08lx.raw", argv[2], n);
		f = fopen(path, "wb"); fwrite(pcm, (size_t)(2 * channels), got, f); fclose(f);
		printf("%08lx %lu %lu %d %ld\n", n, got, frames, channels, rate);
		free(pcm);
	}
	return 0;
}
"""
NUMBER = 0x5EED0001
OTHER = 0x5EED0002
ITEM_NUMBER = 0x5EED0101
BASE = 0x180000000


def tool(name):
    found = shutil.which(name)
    if not found:
        pytest.skip(f"no {name}")
    return found


@pytest.fixture(scope="module")
def harness(tmp_path_factory):
    cc = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")
    if not cc:
        pytest.skip("no C compiler")
    work = tmp_path_factory.mktemp("h3_sound_banks")
    (work / "cseries.h").write_text(STUB_CSERIES)
    (work / "stb_unit.c").write_text(STB_UNIT)
    (work / "harness.c").write_text(HARNESS)
    out = work / "harness"
    subprocess.run([cc, "-O1", "-g", "-std=gnu99", "-DZ_PREFIX", f"-I{work}", f"-I{HALO2}", f"-I{STB}", "-o", str(out),
                    str(work / "harness.c"), str(HALO2 / "h3_sound_banks.c"), str(HALO2 / "fsb5.c"), str(work / "stb_unit.c"),
                    str(ZLIB / "crc32.c"), "-lm", "-lpthread"], check=True)
    return out


def ogg_packets(data):
    """an Ogg file's packets (one stream) and its last page's granule position"""
    packets, current, at, granule = [], b"", 0, 0
    while at < len(data):
        assert data[at:at + 4] == b"OggS"
        granule = struct.unpack_from("<q", data, at + 6)[0]
        count = data[at + 26]
        lacing = data[at + 27:at + 27 + count]
        at += 27 + count
        for size in lacing:
            current += data[at:at + size]
            at += size
            if size < 255:
                packets.append(current)
                current = b""
    return packets, granule


@pytest.fixture(scope="module")
def stream(tmp_path_factory):
    ffmpeg = tool("ffmpeg")
    work = tmp_path_factory.mktemp("h3_sound_banks_stream")
    ogg, raw = work / "tone.ogg", work / "tone.raw"
    made = subprocess.run([ffmpeg, "-hide_banner", "-loglevel", "error", "-f", "lavfi", "-i",
                           "sine=frequency=330:duration=1.3:sample_rate=48000", "-ac", "1", "-c:a", "libvorbis", "-q:a", "3",
                           str(ogg)])
    if made.returncode:
        pytest.skip("no libvorbis encoder in FFmpeg")
    subprocess.run([ffmpeg, "-hide_banner", "-loglevel", "error", "-i", str(ogg), "-f", "s16le", str(raw)], check=True)
    packets, samples = ogg_packets(ogg.read_bytes())
    ident, setup = packets[0], packets[2]
    if ident[28] != (11 << 4 | 8):
        pytest.skip("libvorbis chose other block sizes than FMOD's 256 and 2048")
    return dict(setup=setup, audio=packets[3:], samples=samples, reference=raw.read_bytes())


def fsb5(streams):
    """an FSB5 bank (version 1) of Vorbis streams: (packets, samples, setup CRC[, channels code, layers]) each -
    the channels code 0 mono, 1 stereo, 2 six channels"""
    table, data = b"", b""
    for packets, samples, crc, *more in streams:
        code, layers = (more + [0, 0])[:2]
        offset = len(data)
        word = 1 | (9 << 1) | (code << 5) | ((offset >> 5) << 7) | (samples << 34)
        if layers:
            table += struct.pack("<Q", word) + struct.pack("<I", 1 | (4 << 1) | (11 << 25)) + struct.pack("<I", crc)
            table += struct.pack("<I", (4 << 1) | (14 << 25)) + struct.pack("<I", layers)
        else:
            table += struct.pack("<Q", word) + struct.pack("<I", (4 << 1) | (11 << 25)) + struct.pack("<I", crc)
        body = b"".join(struct.pack("<H", len(p)) + p for p in packets)
        data += body + b"\0" * (-len(body) % 32)
    header = b"FSB5" + struct.pack("<IIIIII", 1, len(streams), len(table), 0, len(data), 15) + b"\0" * (0x3C - 28)
    return header + table + data


def info(numbers):
    return b"".join(struct.pack("<II", n, 0) + b"\0" * 16 + b"data\\sound\\test\\tone.aif".ljust(256, b"\0") for n in numbers)


def dll(setup, crc):
    """a 64-bit image with one section: the base header (some bytes spoiled), the run that mends them, the table entry"""
    offset, count = len(setup) - 40, 16
    spoiled = setup[:offset] + bytes(b ^ 0x5A for b in setup[offset:offset + count]) + setup[offset + count:]
    run = setup[offset:offset + count]
    rva = 0x1000
    body = spoiled + b"\0" * (-len(spoiled) % 8)
    run_at = len(body)
    body += run + b"\0" * (-len(run) % 8)
    entry = struct.pack("<QIIQII", BASE + rva + run_at, len(setup), crc, BASE + rva, offset, count)
    body += entry
    pe, sections = 0x40, 0x40 + 24 + 0xF0
    head = bytearray(0x400)
    head[0:2] = b"MZ"
    struct.pack_into("<I", head, 0x3C, pe)
    head[pe:pe + 4] = b"PE\0\0"
    struct.pack_into("<HHIIIHH", head, pe + 4, 0x8664, 1, 0, 0, 0, 0xF0, 0x22)
    struct.pack_into("<H", head, pe + 24, 0x20B)
    struct.pack_into("<Q", head, pe + 24 + 24, BASE)
    head[sections:sections + 8] = b".rdata\0\0"
    struct.pack_into("<IIII", head, sections + 8, len(body), rva, len(body), 0x400)
    return bytes(head) + body


def install(root, setup, dll_crc, streams, numbers):
    pc = root / "halo3" / "fmod" / "pc"
    pc.mkdir(parents=True)
    (root / "halo3" / "maps").mkdir()
    (pc / "sfx.fsb").write_bytes(fsb5(streams))
    (pc / "sfx.fsb.info").write_bytes(info(numbers))
    (root / "halo3" / "halo3.dll").write_bytes(dll(setup, dll_crc))
    return str(root / "halo3" / "maps") + "/"


def run(harness, maps, out, *numbers):
    out.mkdir(exist_ok=True)
    return subprocess.run([str(harness), maps, str(out)] + [n if isinstance(n, str) else "%08x" % n for n in numbers],
                          capture_output=True, text=True)


def test_a_stream_decodes_as_ffmpeg_decodes_it(harness, stream, tmp_path):
    crc = zlib.crc32(stream["setup"])
    maps = install(tmp_path, stream["setup"], crc, [(stream["audio"], stream["samples"], crc)], [NUMBER])
    result = run(harness, maps, tmp_path / "out", NUMBER)
    assert result.returncode == 0, result.stdout + result.stderr
    assert "1 of 1 Vorbis setup headers from halo3.dll" in result.stderr
    number, got, frames, channels, rate = result.stdout.split()
    assert int(number, 16) == NUMBER and (int(got), int(frames), int(channels), int(rate)) == (
        stream["samples"], stream["samples"], 1, 48000)
    ours = struct.unpack("<%dh" % stream["samples"], (tmp_path / "out" / ("%08x.raw" % NUMBER)).read_bytes())
    theirs = struct.unpack("<%dh" % (len(stream["reference"]) // 2), stream["reference"])
    assert len(theirs) == len(ours)
    assert max(abs(a - b) for a, b in zip(ours, theirs)) <= 4


def test_a_dll_without_the_header_is_refused(harness, stream, tmp_path):
    crc = zlib.crc32(stream["setup"])
    maps = install(tmp_path, stream["setup"], crc ^ 1, [(stream["audio"], stream["samples"], crc)], [NUMBER])
    result = run(harness, maps, tmp_path / "out", NUMBER)
    assert result.returncode == 1
    assert "holds none of the banks' 1 Vorbis setup headers" in result.stdout


def test_a_stream_naming_another_header_is_not_found(harness, stream, tmp_path):
    crc = zlib.crc32(stream["setup"])
    streams = [(stream["audio"], stream["samples"], crc), (stream["audio"], stream["samples"], crc ^ 0x80)]
    maps = install(tmp_path, stream["setup"], crc, streams, [NUMBER, OTHER])
    result = run(harness, maps, tmp_path / "out", NUMBER, OTHER)
    assert result.returncode == 0, result.stdout + result.stderr
    lines = result.stdout.splitlines()
    assert lines[0].startswith("%08x %d" % (NUMBER, stream["samples"]))
    assert lines[1] == "%08x none" % OTHER


def encoded(ffmpeg, work, name, sources, channels):
    """a stream libvorbis encodes from sines (one a channel), FMOD's block sizes; its setup, packets, samples, and
    FFmpeg's decode of it (16-bit, in FFmpeg's channel order: FFmpeg ends it 128 frames early)"""
    ogg, raw = work / (name + ".ogg"), work / (name + ".raw")
    inputs = []
    for frequency in sources:
        inputs += ["-f", "lavfi", "-i", "sine=frequency=%d:duration=0.9:sample_rate=48000" % frequency]
    layout = {4: "quad"}[channels]
    graph = "".join("[%d:a]" % k for k in range(channels)) + "join=inputs=%d:channel_layout=%s[a]" % (channels, layout)
    made = subprocess.run([ffmpeg, "-hide_banner", "-loglevel", "error"] + inputs + ["-filter_complex", graph, "-map", "[a]",
                           "-c:a", "libvorbis", "-q:a", "3", str(ogg)])
    if made.returncode:
        pytest.skip("no libvorbis encoder in FFmpeg")
    subprocess.run([ffmpeg, "-hide_banner", "-loglevel", "error", "-i", str(ogg), "-f", "s16le", str(raw)], check=True)
    packets, samples = ogg_packets(ogg.read_bytes())
    if packets[0][28] != (11 << 4 | 8):
        pytest.skip("libvorbis chose other block sizes than FMOD's 256 and 2048")
    pcm = raw.read_bytes()
    return packets[2], packets[3:], samples, struct.unpack("<%dh" % (len(pcm) // 2), pcm)


def stereo_of(theirs, channels):
    """FFmpeg's quad (FL FR BL BR) mixed to stereo as the reader mixes it"""
    out = []
    for at in range(0, len(theirs), channels):
        f = theirs[at:at + channels]
        left, right = f[0] + 0.7071 * f[2], f[1] + 0.7071 * f[3]
        out += [max(-32768, min(32767, int(round(v)))) for v in (left, right)]
    return out


def test_a_quad_stream_decodes_mixed_to_stereo(harness, tmp_path):
    ffmpeg, channels = tool("ffmpeg"), 4
    setup, audio, samples, theirs = encoded(ffmpeg, tmp_path, "quad", [220, 330, 440, 550], channels)
    crc = zlib.crc32(setup)
    # (one mono channel in four layers, as MCC's banks have it)
    maps = install(tmp_path, setup, crc, [(audio, samples, crc, 0, 4)], [NUMBER])
    result = run(harness, maps, tmp_path / "out", NUMBER)
    assert result.returncode == 0, result.stdout + result.stderr
    number, got, frames, out_channels, rate = result.stdout.split()
    assert (int(got), int(frames), int(out_channels)) == (samples, samples, 2)
    ours = struct.unpack("<%dh" % (2 * samples), (tmp_path / "out" / ("%08x.raw" % NUMBER)).read_bytes())
    expected = stereo_of(theirs[:samples * channels], channels)
    assert len(ours) >= len(expected) > len(ours) - 2 * 256
    assert max(abs(a - b) for a, b in zip(ours, expected)) <= 6


def test_a_workshop_items_bank_is_found_beside_mccs_while_open(harness, stream, tmp_path):
    crc = zlib.crc32(stream["setup"])
    bank = (stream["audio"], stream["samples"], crc)
    maps = install(tmp_path / "mcc", stream["setup"], crc, [bank], [NUMBER])
    item = tmp_path / "workshop" / "2900000001"
    pc = item / "Halo3" / "fmod" / "PC"
    pc.mkdir(parents=True)
    (pc / "sfx.testitem.fsb").write_bytes(fsb5([bank]))
    (pc / "sfx.testitem.fsb.info").write_bytes(info([ITEM_NUMBER]))
    result = run(harness, maps, tmp_path / "out", ITEM_NUMBER, "item:" + str(item) + "/", NUMBER, ITEM_NUMBER, "item:",
                 ITEM_NUMBER)
    assert result.returncode == 0, result.stdout + result.stderr
    lines = result.stdout.splitlines()
    assert lines[0] == "%08x none" % ITEM_NUMBER
    assert lines[1] == "item 1"
    assert lines[2].startswith("%08x %d" % (NUMBER, stream["samples"]))
    assert lines[3].startswith("%08x %d" % (ITEM_NUMBER, stream["samples"]))
    assert lines[4] == "item 0"
    assert lines[5] == "%08x none" % ITEM_NUMBER
    assert "1 banks of its own beside MCC's (sfx.testitem)" in result.stderr

"""The Xbox 360 map reader rebuilds a tag in MCC's layout
(port/linux/game/halo2/h3_x360.c with the tables of h3_x360_tags.inc). An
effect event that lasts one tick has that tick for its duration bounds, and
the two file sets do not tick alike: a 30th of a second in the 360's files, a
60th in MCC's. Every other duration is the same in both. The reader writes
MCC's 60th where both of an event's bounds are the 360's 30th, so a maker
that compares a lifetime with an event's duration sees one value for the
event whichever file set the map came from.

h3_x360.c is compiled as it is, with the output budget test's stand-ins for
the game's headers, and given a section made here: one effect tag with three
events. Nothing is read from a game file."""
import shutil
import struct
import subprocess

import pytest

from test_h3_x360_output_budget import CSERIES, HEAP, UNIT

HARNESS = r"""
#include "h3_x360.c"
#undef realloc
#undef calloc

enum
{
	EVENTS = 0x2C,
	EVENT_SIZE = 0x44,
	EVENT_DELAY = 0x10,
	EVENT_DURATION = 0x18,
};

static void put(unsigned char *tags, unsigned long at, unsigned long value)
{
	int k;

	for (k = 0; k < 4; k++)
		tags[at + k] = (unsigned char)(value >> (8 * (3 - k)));
}

static unsigned long get(unsigned char const *p)
{
	return (unsigned long)p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

/* argv: for each event four words - its delay bounds and its duration
bounds, the floats' bits: an effect tag with those events, translated; each
event's four words in MCC's layout printed */
int main(int argc, char **argv)
{
	struct h3x_section section;
	char why[128] = "";
	unsigned long size = 0x4000, events;
	unsigned char *tags = calloc(1, size + 16);
	long count = (argc - 1) / 4, i, k;

	if (!tags || count < 1 || count > 16)
		return 2;
	/* the index at 0x100: one group at 0x200, one tag at 0x300, the tag at
	0x1000 and its events at 0x2000 */
	tags[0x103] = 1;
	tags[0x106] = 0x02;
	tags[0x10B] = 1;
	tags[0x10E] = 0x03;
	put(tags, 0x200, 'effe');
	tags[0x306] = 0x10;
	put(tags, 0x1000 + EVENTS, (unsigned long)count);
	put(tags, 0x1000 + EVENTS + 4, 0x2000);
	for (i = 0; i < count; i++)
	{
		for (k = 0; k < 4; k++)
			put(tags, 0x2000 + EVENT_SIZE * i + EVENT_DELAY + 4 * k, strtoul(argv[1 + 4 * i + k], NULL, 0));
	}
	if (!h3x_translate(tags, size, 0, 0x100, &section, why, sizeof(why)) || section.tag_count < 1 || !section.tag_addresses[0] ||
		get(section.data + section.tag_addresses[0] + EVENTS) != (unsigned long)count)
	{
		printf("refused %s\n", why);
		return 1;
	}
	events = get(section.data + section.tag_addresses[0] + EVENTS + 4) << 2;
	for (i = 0; i < count; i++)
	{
		for (k = 0; k < 4; k++)
			printf("%lu ", get(section.data + events + EVENT_SIZE * i + EVENT_DELAY + 4 * k));
	}
	printf("\n");
	return 0;
}
"""


def bits(seconds):
    return struct.unpack("<I", struct.pack("<f", seconds))[0]


THIRTIETH = bits(1.0 / 30.0)
SIXTIETH = bits(1.0 / 60.0)


@pytest.fixture(scope="module")
def binary(tmp_path_factory):
    cc = shutil.which("clang") or shutil.which("cc") or shutil.which("gcc")
    if not cc:
        pytest.skip("no C compiler")
    directory = tmp_path_factory.mktemp("h3_x360_tick")
    (directory / "cseries.h").write_text(CSERIES)
    (directory / "h2_heap.h").write_text(HEAP)
    source = directory / "harness.c"
    source.write_text(HARNESS)
    (directory / "h3_x360.c").write_text(UNIT.read_text(encoding="utf-8"))
    out = directory / "harness"
    subprocess.run([cc, "-std=gnu99", "-O1", "-w", "-I", str(directory), "-I", str(UNIT.parent),
                    "-o", str(out), str(source)], check=True)
    return out


def translated(binary, *events):
    """each event (delay least, delay most, duration least, duration most) in seconds or bits: MCC's bits"""
    words = [w if isinstance(w, int) else bits(w) for event in events for w in event]
    result = subprocess.run([str(binary)] + [hex(w) for w in words], capture_output=True, text=True, timeout=60)
    assert result.returncode == 0, result.stdout
    out = [int(n) for n in result.stdout.split()]
    return [tuple(out[i:i + 4]) for i in range(0, len(out), 4)]


def test_the_ticks_are_the_floats_the_files_hold():
    assert THIRTIETH == 0x3D088889 and SIXTIETH == 0x3C888889


def test_an_event_of_one_tick_gets_mccs_tick(binary):
    assert translated(binary, (0.0, 0.0, THIRTIETH, THIRTIETH)) == [(0, 0, SIXTIETH, SIXTIETH)]


def test_every_other_duration_is_kept(binary):
    for seconds in (0.0, 0.01, 0.02, 0.03, 0.05, 0.1, 1.0, 15.0):
        assert translated(binary, (0.0, 0.0, seconds, seconds)) == [(0, 0, bits(seconds), bits(seconds))]
    # (a 60th is not the 360's tick; one bound alone at a 30th is no file's, and is left)
    assert translated(binary, (0.0, 0.0, SIXTIETH, SIXTIETH)) == [(0, 0, SIXTIETH, SIXTIETH)]
    assert translated(binary, (0.0, 0.0, THIRTIETH, 0.1)) == [(0, 0, THIRTIETH, bits(0.1))]
    assert translated(binary, (0.0, 0.0, 0.0, THIRTIETH)) == [(0, 0, 0, THIRTIETH)]


def test_a_delay_of_a_thirtieth_is_kept(binary):
    # (only the duration is a tick: no delay differs between the file sets)
    assert translated(binary, (THIRTIETH, THIRTIETH, 0.5, 0.5)) == [(THIRTIETH, THIRTIETH, bits(0.5), bits(0.5))]


def test_each_event_is_its_own(binary):
    assert translated(binary, (0.0, 0.0, THIRTIETH, THIRTIETH), (0.1, 0.2, 0.5, 0.75), (0.0, 0.0, THIRTIETH, THIRTIETH)) == [
        (0, 0, SIXTIETH, SIXTIETH), (bits(0.1), bits(0.2), bits(0.5), bits(0.75)), (0, 0, SIXTIETH, SIXTIETH)]

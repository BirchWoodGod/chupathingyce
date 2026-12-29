"""Runs the C tests of Halo 3's skill, experience and rank
(port/linux/game/halo3/h3_ratings.c, port/linux/tests/h3_ratings_test.c)
with the build machine's C compiler: the rank rule at its tables' edges, the
next promotion, the player classes, the ratings answer's reader, and the
test file read in the service's place.

Needs a C compiler; no game assets.

SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-FileCopyrightText: 2026 Milenko x Horrible Dev
SPDX-License-Identifier: GPL-3.0-or-later
"""
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
LINUX = ROOT / "port" / "linux"
HALO3 = LINUX / "game" / "halo3"


def test_h3_ratings(tmp_path):
    """the rule, the reader and the kept ratings, warnings as errors"""
    cc = next((path for path in map(shutil.which, ("clang", "cc", "gcc")) if path), None)
    if not cc:
        pytest.skip("no C compiler")
    binary = tmp_path / "h3_ratings_test"
    build = subprocess.run(
        [cc, "-std=gnu11", "-Wall", "-Wextra", "-Werror", "-O1",
         str(LINUX / "tests" / "h3_ratings_test.c"), str(HALO3 / "h3_ratings.c"), "-o", str(binary)],
        capture_output=True, text=True,
    )
    assert build.returncode == 0, build.stdout + build.stderr
    result = subprocess.run([str(binary), str(tmp_path)], capture_output=True, text=True)
    assert result.returncode == 0, result.stdout + result.stderr


def test_names_come_from_the_map():
    """no rank's name is written in the code: the map's player_rank list has them"""
    for path in (HALO3 / "h3_ratings.c", HALO3 / "h3_ratings.h"):
        text = path.read_text(encoding="utf-8").lower()
        for word in ("recruit\"", "apprentice", "sergeant\"", "lieutenant", "captain", "brigadier", "general\""):
            assert word not in text, (path.name, word)


def test_listed_in_the_build():
    modules = (ROOT / "tools" / "modules.txt").read_text(encoding="utf-8")
    assert "port/linux/game/halo3/h3_ratings.c" in modules

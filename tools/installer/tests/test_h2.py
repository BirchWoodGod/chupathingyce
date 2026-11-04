# SPDX-License-Identifier: GPL-3.0-only
"""Halo 2 (1.2.0): MCC's Halo 2 folder found and read, the plan of what goes
to the Vita and what the builder alone reads, the files copied and checked,
the Xbox map for the kit, the level builder found, unpacked as untrusted and
run (a stand-in here: no game), its output moved beside the other files, a
level kept when the same builder made it, and the uploads of all of it. Every
game file here is made up."""

import io
import os
import shutil
import struct
import sys
import tarfile
import zipfile

import pytest

import fakes
import halo_ce_vita_installer as hcv
from test_window import root  # noqa: F401 (the fixture)

MCC_PARTS = ("steamapps", "common", hcv.MCC_FOLDER_NAME)
H2_MAPS = ("zanzibar", "lockout", "coagulation", "cyclotron", "headlong", "beavercreek", "street_sweeper",
           "03a_oldmombasa")


def h2_map(stem):
    return b"daeh" + struct.pack("<I", 13) + stem.encode() * 40


def make_h2(root, language="en", textures=True, extra=True, fonts=True):
    """MCC's halo2/h2_maps_win64_dx11 stand-in: the maps (cache headers,
    version 13), the shared maps, the sound .dat files, textures.dat."""
    maps = os.path.join(root, *hcv.H2_MCC_PARTS)
    os.makedirs(maps, exist_ok=True)
    files = {}
    for stem in H2_MAPS + hcv.H2_SHARED_MAPS + (hcv.H2_CAMPAIGN_SHARED_MAP,):
        files[stem + ".map"] = h2_map(stem)
    files[hcv.H2_SOUND_NEUTRAL] = b"N" * 5000
    if language:
        files["sounds_%s.dat" % language] = b"L" * 3000
    if textures:
        files[hcv.H2_TEXTURES] = b"T" * 7000
    if extra:
        files["sounds_remastered.dat"] = b"R" * 100  # not needed
    for name, data in files.items():
        with open(os.path.join(maps, name), "wb") as file:
            file.write(data)
    if fonts:
        # (MCC's h2_fonts beside the maps folder: the table, the HUD's font on its fifth line)
        folder = os.path.join(os.path.dirname(maps), "h2_fonts")
        os.makedirs(folder, exist_ok=True)
        with open(os.path.join(folder, hcv.H2_FONT_TABLE), "wb") as file:
            file.write(b"fixedsys-9\r\nconduit-12\r\nhandel_gothic-11\r\nhandel_gothic-24\r\nconduit-13\r\nconduit-9\r\n")
        for name in ("conduit-13", "conduit-12", "handel_gothic-11", "chs_yahei-10"):
            with open(os.path.join(folder, name), "wb") as file:
                file.write(b"F" * 900)
    return maps, files


def test_plan_takes_the_hud_font(tmp_path):
    """The font table and the fonts it names (the HUD's, the table's fifth line, and the pause
    menu's Handel Gothic) that the folder has go to halo2/h2_fonts, nothing else of h2_fonts
    (the Chinese ones); without them a note."""
    root = tmp_path / "mcc"
    make_h2(str(root))
    plan = hcv.h2_plan(str(root), levels("zanzibar"))
    fonts = sorted("/".join(item.parts) for item in plan.files if item.kind == "font")
    assert fonts == ["halo2/h2_fonts/conduit-12", "halo2/h2_fonts/conduit-13", "halo2/h2_fonts/font_table.txt",
                     "halo2/h2_fonts/handel_gothic-11"]
    assert not [note for note in plan.notes if hcv.H2_TEXTURES not in note]
    out = tmp_path / "out"
    hcv.install_h2_files(plan, str(out), log=lambda message: None)
    uploads = {(item.folder, item.name) for item in hcv.staged_uploads(str(out))}
    assert ("ux0:data/project-ark/halo2/h2_fonts", "conduit-13") in uploads
    assert ("ux0:data/project-ark/halo2/h2_fonts", "font_table.txt") in uploads
    assert ("ux0:data/project-ark/halo2/h2_fonts", "handel_gothic-11") in uploads
    bare = tmp_path / "bare"
    make_h2(str(bare), fonts=False)
    plan = hcv.h2_plan(str(bare), levels("zanzibar"))
    assert not [item for item in plan.files if item.kind == "font"]
    assert [note for note in plan.notes if hcv.H2_TEXTURES not in note] == \
        ["Halo 2's font (h2_fonts) is not there: the text in game stays in Halo CE's"]


def xbox_bloodgulch():
    header = bytearray(0x800)
    header[0:4] = b"daeh"
    struct.pack_into("<I", header, 4, 5)
    header[0x7FC:0x800] = b"toof"
    return bytes(header) + b"B" * 4000


def make_xbox(folder):
    os.makedirs(os.path.join(folder, "maps"))
    with open(os.path.join(folder, "default.xbe"), "wb") as file:
        file.write(b"XBEH" + b"\0" * 300)
    with open(os.path.join(folder, "maps", "bloodgulch.map"), "wb") as file:
        file.write(xbox_bloodgulch())
    with open(os.path.join(folder, "maps", "a10.map"), "wb") as file:
        file.write(b"XMAP" * 100)


def make_builder(folder, version="1.2.0-insider.1", versions="H2_LEVEL_BUILDER_VERSION=5365"):
    """An unpacked level builder for this system (no program that runs: the
    tests run a stand-in)."""
    platform = hcv.h2_builder_platform()
    program = os.path.join(folder, "build", platform, "halo.exe" if platform == "windows" else "halo")
    os.makedirs(os.path.dirname(program))
    with open(program, "wb") as file:
        file.write(b"MZ" if platform == "windows" else b"\x7fELF")
    os.makedirs(os.path.join(folder, "port", "vita", "app0", "menus"))
    if platform == "linux":
        os.makedirs(os.path.join(folder, "lib"))
        with open(os.path.join(folder, "lib", "libSDL3.so.0"), "wb") as file:
            file.write(b"\x7fELF")
    with open(os.path.join(folder, "BUILDER.txt"), "w") as file:
        file.write("version %s\nplatform %s\nbuilder %s\n" % (version, platform, versions))
    return folder


def levels(*files):
    return [hcv.h2_level_named(name) for name in files]


# -- the maps offered

def test_levels_offered_and_named():
    offered = hcv.h2_levels()
    assert [level.file for level in offered][:3] == ["ascension", "backwash", "beavercreek"]
    assert [level.name for level in offered if level.campaign][:2] == ["The Heretic", "Armory"]
    assert len([level for level in offered if level.campaign]) == 15
    assert "street_sweeper" not in [level.file for level in offered]
    assert all(not level.campaign for level in hcv.h2_levels(campaign=False))
    assert hcv.h2_level_named("beavercreek").stem == "h2_beavercreek"
    assert hcv.h2_level_named("Ivory Tower").file == "cyclotron"
    assert hcv.h2_level_named("ZANZIBAR").name == "Zanzibar"
    assert hcv.h2_level_named("outskirts").campaign
    with pytest.raises(hcv.InstallerError, match="District"):
        hcv.h2_level_named("street_sweeper")
    with pytest.raises(hcv.InstallerError, match="No Halo 2 map"):
        hcv.h2_level_named("blood_gulch")


def test_campaign_is_offered_unless_turned_off(monkeypatch):
    assert hcv.h2_campaign_enabled()
    hcv.save_settings({hcv.H2_CAMPAIGN_SETTING: False})
    assert not hcv.h2_campaign_enabled()
    hcv.save_settings({})
    assert hcv.h2_campaign_enabled()
    monkeypatch.setenv("HALO_SETUP_H2_CAMPAIGN", "0")
    assert not hcv.h2_campaign_enabled()


def test_plan_sizes_and_times_by_kind(tmp_path):
    maps, _ = make_h2(str(tmp_path.joinpath("SteamLibrary", *MCC_PARTS)))
    both = hcv.h2_plan(maps, [hcv.h2_level_named("zanzibar"), hcv.h2_level_named("outskirts")])
    assert [level.file for level in both.multiplayer] == ["zanzibar"]
    assert [level.file for level in both.campaign] == ["03a_oldmombasa"]
    assert both.levels_bytes == hcv.H2_LEVEL_BYTES + hcv.H2_CAMPAIGN_LEVEL_BYTES
    assert both.build_seconds() == hcv.H2_LEVEL_SECONDS + hcv.H2_CAMPAIGN_LEVEL_SECONDS
    # (MCC's textures.dat goes to the Vita too: its own builder remakes a stale multiplayer map)
    assert both.vita_size == sum(item.size for item in both.files) + both.textures.size + both.levels_bytes + hcv.H2_KIT_BYTES
    assert any(item.parts[-1] == hcv.H2_CAMPAIGN_SHARED_MAP + ".map" for item in both.files)


# -- MCC's Halo 2 folder

def test_h2_folder_from_any_pick(tmp_path):
    root = tmp_path.joinpath("SteamLibrary", *MCC_PARTS)
    maps, _ = make_h2(str(root))
    for pick in (root, root / "halo2", maps, tmp_path / "SteamLibrary", tmp_path / "SteamLibrary" / "steamapps"):
        assert hcv.h2_maps_folder_of(str(pick)) == maps, pick
    assert hcv.h2_maps_folder_of(str(tmp_path)) is None
    assert hcv.h2_maps_folder_of(str(tmp_path / "nowhere")) is None
    assert hcv.h2_mcc_root_of_maps(maps) == str(root)
    assert hcv.h2_mcc_root_of_maps(str(tmp_path / "loose")) == str(tmp_path / "loose")


def test_find_h2_in_steam_libraries(tmp_path, monkeypatch):
    library = tmp_path / "SteamLibrary"
    maps, _ = make_h2(str(library.joinpath(*MCC_PARTS)))
    monkeypatch.setattr(hcv, "steam_library_folders", lambda: [str(library)])
    assert hcv.find_h2_mcc_folders() == [maps]
    # (MCC without Halo 2: not found; with Halo CE alone the Halo CE finder still does)
    other = tmp_path / "Other"
    fakes.make_mcc(str(other.joinpath(*MCC_PARTS)))
    monkeypatch.setattr(hcv, "steam_library_folders", lambda: [str(other)])
    assert hcv.find_h2_mcc_folders() == []
    assert hcv.find_mcc_folders() == [str(other.joinpath(*MCC_PARTS))]


def test_plan_of_two_maps(tmp_path):
    root = tmp_path.joinpath(*MCC_PARTS)
    maps, files = make_h2(str(root))
    plan = hcv.h2_plan(str(root), levels("zanzibar", "lockout"))
    assert plan.folder == maps and plan.language == "en" and not plan.missing
    assert sorted("/".join(item.parts) for item in plan.files) == [
        "halo2/h2_fonts/conduit-13", "halo2/h2_fonts/font_table.txt",
        "halo2/maps/lockout.map", "halo2/maps/mainmenu.map", "halo2/maps/shared.map", "halo2/maps/sounds_en.dat",
        "halo2/maps/sounds_neutral.dat", "halo2/maps/zanzibar.map"]
    assert plan.textures is not None and plan.textures.parts == (hcv.STAGING_H2_BUILD, "data", "halo2", "maps",
                                                                 "textures.dat")
    copied = sum(item.size for item in plan.files)
    assert copied == sum(len(files[item.parts[-1]]) for item in plan.files if item.kind != "font") + \
        sum(item.size for item in plan.files if item.kind == "font")
    assert plan.copy_size == copied + len(files["textures.dat"])
    assert plan.vita_size == copied + 2 * hcv.H2_LEVEL_BYTES + hcv.H2_KIT_BYTES
    assert plan.vita_free_needed == plan.vita_size + hcv.H2_VITA_CACHE_BYTES
    assert plan.build_seconds() == 2 * hcv.H2_LEVEL_SECONDS
    assert plan.needed(str(tmp_path / "out")) == plan.copy_size
    # (a campaign level brings single_player_shared.map; the maps left out are refused by name)
    plan = hcv.h2_plan(str(root), levels("outskirts"))
    assert "halo2/maps/single_player_shared.map" in ["/".join(item.parts) for item in plan.files]
    with pytest.raises(hcv.InstallerError, match="at least one"):
        hcv.h2_plan(str(root), [])
    (tmp_path / "elsewhere").mkdir()
    with pytest.raises(hcv.InstallerError, match="No Halo 2"):
        hcv.h2_plan(str(tmp_path / "elsewhere"), levels("zanzibar"))


def test_plan_names_what_is_missing(tmp_path):
    root = tmp_path.joinpath(*MCC_PARTS)
    maps, _ = make_h2(str(root), language="", textures=False)
    os.remove(os.path.join(maps, "lockout.map"))
    plan = hcv.h2_plan(str(root), levels("zanzibar", "lockout"))
    assert plan.missing == ["lockout.map", "sounds_<language>.dat (sounds_en.dat)", "textures.dat"]
    with pytest.raises(hcv.InstallerError, match="lacks lockout.map"):
        hcv.install_h2_files(plan, str(tmp_path / "out"), log=lambda message: None)
    # (another language's sounds do: the first found, in the game's order)
    maps, _ = make_h2(str(tmp_path / "de"), language="de")
    plan = hcv.h2_plan(str(tmp_path / "de"), levels("zanzibar"))
    assert plan.language == "de" and "halo2/maps/sounds_de.dat" in ["/".join(item.parts) for item in plan.files]


def test_install_h2_files(tmp_path):
    root = tmp_path.joinpath(*MCC_PARTS)
    maps, files = make_h2(str(root))
    out = tmp_path / "out"
    plan = hcv.h2_plan(str(root), levels("zanzibar", "lockout"))
    seen = []
    hcv.install_h2_files(plan, str(out), lambda message, done, total: seen.append((done, total)), lambda message: None)
    for name in ("zanzibar.map", "lockout.map", "shared.map", "mainmenu.map", "sounds_neutral.dat", "sounds_en.dat"):
        assert (out / "halo2" / "maps" / name).read_bytes() == files[name]
        # (Halo 2's own folder alone: never in Halo CE's maps folder)
        assert not (out / "maps" / name).exists()
    assert (out / "halo2" / "maps" / "textures.dat").read_bytes() == files["textures.dat"]
    assert (out / "halo2" / "maps" / "textures.dat").exists()   # (for the Vita's own builder too)
    assert not (out / "halo2" / "maps" / "sounds_remastered.dat").exists()
    assert seen[-1][0] == seen[-1][1] == plan.copy_size
    assert plan.needed(str(out)) == 0
    # (a second run copies nothing; a damaged map is refused before anything is copied)
    hcv.install_h2_files(plan, str(out), log=lambda message: None)
    with open(os.path.join(maps, "shared.map"), "wb") as file:
        file.write(b"not a map")
    with pytest.raises(hcv.InstallerError, match="header does not match"):
        hcv.install_h2_files(hcv.h2_plan(str(root), levels("zanzibar")), str(tmp_path / "out2"),
                             log=lambda message: None)
    assert not (tmp_path / "out2" / "halo2" / "maps").exists()


def test_uploads_of_halo_2(tmp_path):
    out = tmp_path / "out"
    (out / "halo2" / "maps").mkdir(parents=True)
    for name in ("zanzibar.map", "shared.map", "sounds_neutral.dat", "sounds_en.dat", "textures.dat", "other.dat"):
        (out / "halo2" / "maps" / name).write_bytes(b"x")
    # (a Halo 2 sound bank left in Halo CE's maps folder is not sent from there)
    (out / "maps").mkdir()
    (out / "maps" / "sounds_en.dat").write_bytes(b"x")
    levels_folder = out.joinpath(*hcv.STAGING_H2_LEVELS)
    levels_folder.mkdir(parents=True)
    for name in ("zanzibar.map", "zanzibar.h2hud", "zanzibar.h2menu", "h2kit.pack", "emblems.h2emblem",
                 "zanzibar.made", "notes.txt"):
        (levels_folder / name).write_bytes(b"y")
    (out / hcv.STAGING_H2_BUILD / "data" / "maps").mkdir(parents=True)
    (out / hcv.STAGING_H2_BUILD / "data" / "maps" / "shared.map").write_bytes(b"z")
    items = {(item.folder, item.name) for item in hcv.staged_uploads(str(out))}
    assert items == {
        ("ux0:data/project-ark/halo2/maps", "zanzibar.map"), ("ux0:data/project-ark/halo2/maps", "shared.map"),
        ("ux0:data/project-ark/halo2/maps", "sounds_neutral.dat"), ("ux0:data/project-ark/halo2/maps", "sounds_en.dat"),
        ("ux0:data/project-ark/halo2/levels", "zanzibar.map"), ("ux0:data/project-ark/halo2/levels", "zanzibar.h2hud"),
        ("ux0:data/project-ark/halo2/levels", "zanzibar.h2menu"), ("ux0:data/project-ark/halo2/levels", "h2kit.pack"),
        ("ux0:data/project-ark/halo2/levels", "emblems.h2emblem")}
    assert hcv.h2_staged_levels(str(out)) == ["zanzibar"]


# -- the Xbox map for the kit

def test_xbox_map_for_the_kit(tmp_path):
    xbox = tmp_path / "xbox"
    make_xbox(str(xbox))
    out = tmp_path / "out"
    assert not hcv.h2_ce_source_ready(str(out))
    hcv.install_h2_ce_source(str(xbox), str(out), log=lambda message: None)
    assert hcv.h2_ce_source_ready(str(out))
    assert (out / "maps" / "bloodgulch.map").read_bytes() == xbox_bloodgulch()
    # (the PC version's bloodgulch.map does not do)
    pc = tmp_path / "pc"
    make_xbox(str(pc))
    with open(os.path.join(str(pc), "maps", "bloodgulch.map"), "wb") as file:
        file.write(b"daeh" + struct.pack("<I", 7) + b"\0" * 3000)
    with pytest.raises(hcv.InstallerError, match="not the Xbox map"):
        hcv.install_h2_ce_source(str(pc), str(tmp_path / "out2"), log=lambda message: None)
    assert not (tmp_path / "out2" / "maps" / "bloodgulch.map").exists()
    # (a disc image works the same way)
    image = tmp_path / "halo.iso"
    fakes.make_xiso(str(image), fakes.xbox_tree({"bloodgulch.map": xbox_bloodgulch()}))
    hcv.install_h2_ce_source(str(image), str(tmp_path / "out3"), log=lambda message: None)
    assert hcv.h2_ce_source_ready(str(tmp_path / "out3"))


# -- the level builder

def builder_name(archive=""):
    return "halo-ce-vita-1.2.0-insider.1-h2-builder-%s%s" % (hcv.h2_builder_platform(), archive)


def test_builders_found_next_to_the_tool(tmp_path, monkeypatch):
    place = tmp_path / "here"
    place.mkdir()
    monkeypatch.setattr(hcv, "_tool_folder", lambda: str(place))
    monkeypatch.chdir(place)
    assert hcv.find_h2_builders() == []
    other = "windows" if hcv.h2_builder_platform() == "linux" else "linux"
    (place / ("halo-ce-vita-1.2.0-h2-builder-%s.zip" % other)).write_bytes(b"PK")
    (place / "halo-ce-vita-1.2.0-pc-linux.tar.gz").write_bytes(b"x")
    assert hcv.find_h2_builders() == []
    archive = ".zip" if hcv.h2_builder_platform() == "windows" else ".tar.gz"
    old = place / ("halo-ce-vita-1.1.9-h2-builder-%s%s" % (hcv.h2_builder_platform(), archive))
    old.write_bytes(b"x")
    make_builder(str(place / builder_name()))
    found = hcv.find_h2_builders()
    assert [os.path.basename(path) for path in found] == [builder_name(), old.name]


def test_builder_read_from_a_folder_and_an_archive(tmp_path):
    folder = make_builder(str(tmp_path / builder_name()))
    builder = hcv.read_h2_builder(folder, str(tmp_path / "out"), log=lambda message: None)
    assert builder.folder == folder and builder.version == "1.2.0-insider.1"
    assert builder.versions == "H2_LEVEL_BUILDER_VERSION=5365"
    assert os.path.isfile(builder.program) and os.path.isdir(builder.menus)
    # (packed, the archive is unpacked once into the output folder)
    if hcv.h2_builder_platform() == "windows":
        archive = tmp_path / builder_name(".zip")
        with zipfile.ZipFile(str(archive), "w") as package:
            for directory, _, names in os.walk(folder):
                for name in names:
                    full = os.path.join(directory, name)
                    package.write(full, os.path.join(builder_name(), os.path.relpath(full, folder)))
    else:
        archive = tmp_path / builder_name(".tar.gz")
        with tarfile.open(str(archive), "w:gz") as package:
            package.add(folder, arcname=builder_name())
    out = tmp_path / "out"
    unpacked = hcv.read_h2_builder(str(archive), str(out), log=lambda message: None)
    assert unpacked.folder.startswith(os.path.join(str(out), hcv.STAGING_H2_BUILD, "builder"))
    assert unpacked.version == "1.2.0-insider.1" and os.path.isfile(unpacked.program)
    if hcv.h2_builder_platform() == "linux":
        assert os.access(unpacked.program, os.X_OK)
    again = hcv.read_h2_builder(str(archive), str(out), log=lambda message: None)
    assert again.folder == unpacked.folder
    # (each version unpacked in a folder of its own: a newer archive never takes an older one's, as insider.3's
    # Setup took insider.2's builder - "halo-ce-vita-1" for both)
    assert os.path.basename(unpacked.folder) == builder_name()
    newer = tmp_path / os.path.basename(str(archive)).replace("insider.1", "insider.2")
    shutil.copy(str(archive), str(newer))
    assert hcv.read_h2_builder(str(newer), str(out), log=lambda message: None).folder != unpacked.folder
    with pytest.raises(hcv.InstallerError, match="Choose the Halo 2 level builder"):
        hcv.read_h2_builder("", str(out))
    with pytest.raises(hcv.InstallerError, match="not the Halo 2 level builder"):
        hcv.read_h2_builder(str(tmp_path), str(out))


def test_builder_archive_read_as_untrusted(tmp_path):
    out = tmp_path / "out"
    if hcv.h2_builder_platform() == "windows":
        pytest.skip("tar archives are the Linux builder's")
    archive = tmp_path / builder_name(".tar.gz")
    with tarfile.open(str(archive), "w:gz") as package:
        info = tarfile.TarInfo(builder_name() + "/../../escape")
        info.size = 1
        package.addfile(info, io.BytesIO(b"x"))
    with pytest.raises(hcv.InstallerError):
        hcv.read_h2_builder(str(archive), str(out), log=lambda message: None)
    assert not (tmp_path / "escape").exists()
    archive = tmp_path / ("other-" + builder_name(".tar.gz"))
    with tarfile.open(str(archive), "w:gz") as package:
        info = tarfile.TarInfo(builder_name() + "/build/linux/halo")
        info.type = tarfile.SYMTYPE
        info.linkname = "/bin/sh"
        package.addfile(info)
    with pytest.raises(hcv.InstallerError, match="link"):
        hcv.read_h2_builder(str(archive), str(out), log=lambda message: None)


def test_builder_environment():
    builder = hcv.H2Builder("/b", "/b/build/linux/halo", "/b/port/vita/app0/menus", "/b/lib", "1.2.0", "v")
    environment = hcv.h2_builder_environment(builder, "/d", "/s", hcv.h2_level_named("zanzibar"), 20, "/mcc")
    assert environment["HALO_DATA_ROOT"] == "/d" and environment["HALO_SAVE_ROOT"] == "/s"
    assert environment["HALO_NETWORK_TEST"] == "local:zanzibar:slayer" and environment["HALO_BOTS"] == "3"
    assert environment["HALO_EXIT_AFTER"] == "20" and environment["HALO_CONTENT_ROOT"] == "/mcc"
    assert environment["HALO_MENUS_FOLDER"] == "/b/port/vita/app0/menus" + os.sep
    assert environment["SDL_VIDEODRIVER"] == "offscreen" and "DISPLAY" not in environment
    assert environment["LD_LIBRARY_PATH"].startswith("/b/lib")
    assert "HALO_H2_NO_DECORATORS" not in environment
    campaign = hcv.h2_builder_environment(builder, "/d", "/s", hcv.h2_level_named("outskirts"), 120)
    assert campaign["HALO_H2_NO_DECORATORS"] == "1" and "HALO_NETWORK_TEST" not in campaign
    assert campaign["HALO_TEST_COMMANDS"] == "30:map_name scenarios\\solo\\03a_oldmombasa\\03a_oldmombasa"
    assert "HALO_CONTENT_ROOT" not in campaign


def test_made_line_read_from_the_log(tmp_path):
    log = tmp_path / "zanzibar.log"
    log.write_text("halo-linux: h2 loading: zanzibar: art in 10 ms\n"
                   "halo-linux: h2 level: zanzibar made in 2.6 s: 4792 tags (1330 the globals' pack's), BSP 4452 KB\n")
    assert hcv.h2_level_made_line(str(log), "zanzibar") == (True, "zanzibar made in 2.6 s: 4792 tags (1330 the globals' pack's), BSP 4452 KB")
    log.write_text("halo-linux: h2 level: zanzibar not made in 1.4 s: 0 tags, 62 instances: the player's Halo map "
                   "could not give the game's globals: none of its maps (bloodgulch...) is in the maps folder\n")
    assert hcv.h2_level_made_line(str(log), "zanzibar") == (
        False, "the player's Halo map could not give the game's globals: none of its maps (bloodgulch...) is in the "
               "maps folder")
    log.write_text("halo-linux: exiting after debug.exit_after\n")
    assert hcv.h2_level_made_line(str(log), "zanzibar") == (None, "")
    assert hcv.h2_level_made_line(str(tmp_path / "none.log"), "zanzibar") == (None, "")


class FakeRunner:
    """A stand-in for the builder's run: writes what the game would into the
    save folder, and its log."""

    def __init__(self, fail=None, forget=None, first_run_short=False, old_builder=False):
        self.runs = []
        self.old_builder = old_builder  # (a builder before Halo 2's own folder: its saves' t/h2)
        self.fail = fail  # level stem whose run says "not made"
        self.forget = forget or ()  # level stems whose first run ends without the files
        self.first_run_short = first_run_short

    def __call__(self, builder, environment, log_path, cancel=None):
        if environment.get("HALO_H2_BUILD_LEVELS"):
            # (one run for many levels: each made in turn, one log; the kit once)
            self.batches = getattr(self, "batches", []) + [environment["HALO_H2_BUILD_LEVELS"]]
            with open(log_path, "w"):
                pass
            for stem in environment["HALO_H2_BUILD_LEVELS"].split(","):
                one = dict(environment)
                del one["HALO_H2_BUILD_LEVELS"]
                one["HALO_NETWORK_TEST"] = "local:%s:slayer" % stem
                self(builder, one, log_path + ".one", cancel)
                with open(log_path + ".one") as part, open(log_path, "a") as log:
                    log.write(part.read())
            return 0
        stem = environment["HALO_NETWORK_TEST"].split(":")[1]
        self.runs.append((stem, environment["HALO_EXIT_AFTER"]))
        save = environment["HALO_SAVE_ROOT"]
        folder = os.path.join(save, "t", "h2") if self.old_builder else \
            os.path.join(environment["HALO_DATA_ROOT"], "halo2", "levels")
        os.makedirs(folder, exist_ok=True)
        assert os.path.isfile(os.path.join(environment["HALO_DATA_ROOT"], "halo2", "maps", stem + ".map"))
        assert os.path.isfile(os.path.join(environment["HALO_DATA_ROOT"], "halo2", "maps", "textures.dat"))
        assert not os.path.exists(os.path.join(environment["HALO_DATA_ROOT"], "maps", stem + ".map"))
        self.xbox_seen = os.path.isfile(os.path.join(environment["HALO_DATA_ROOT"], "maps", "bloodgulch.map"))
        with open(log_path, "w") as log:
            if stem == self.fail:
                log.write("halo-linux: h2 level: %s not made in 1.0 s: 0 tags, 62 instances: the level is too big\n" % stem)
                return 0
            if stem in self.forget and [run[0] for run in self.runs].count(stem) == 1:
                log.write("halo-linux: exiting after debug.exit_after\n")
                return 0
            log.write("halo-linux: h2 level: %s made in 2.0 s: 4000 tags\n" % stem)
        for name in [stem + suffix for suffix in hcv.H2_LEVEL_SUFFIXES] + list(hcv.H2_KIT_FILES):
            with open(os.path.join(folder, name), "wb") as file:
                file.write(("%s by %s" % (name, builder.version)).encode())
        return 0


def ready_out(tmp_path, maps=("zanzibar", "lockout")):
    root = tmp_path.joinpath(*MCC_PARTS)
    make_h2(str(root))
    out = tmp_path / "out"
    plan = hcv.h2_plan(str(root), levels(*maps))
    hcv.install_h2_files(plan, str(out), log=lambda message: None)
    xbox = tmp_path / "xbox"
    make_xbox(str(xbox))
    hcv.install_h2_ce_source(str(xbox), str(out), log=lambda message: None)
    builder = hcv.read_h2_builder(make_builder(str(tmp_path / builder_name())), str(out), log=lambda message: None)
    return out, plan, builder


def test_build_levels(tmp_path):
    out, plan, builder = ready_out(tmp_path)
    runner = FakeRunner()
    seen = []
    seconds = hcv.build_h2_levels(plan, str(out), builder, lambda message, done, total: seen.append((message, done, total)),
                                  lambda message: None, runner=runner)
    assert [stem for stem, _ in runner.runs] == ["zanzibar", "lockout"]
    assert sorted(seconds) == ["lockout", "zanzibar"]
    folder = out.joinpath(*hcv.STAGING_H2_LEVELS)
    assert sorted(os.listdir(folder)) == ["emblems.h2emblem", "h2kit.pack", "lockout.h2hud", "lockout.h2menu",
                                          "lockout.made", "lockout.map", "zanzibar.h2hud", "zanzibar.h2menu",
                                          "zanzibar.made", "zanzibar.map"]
    assert (folder / "zanzibar.map").read_bytes() == b"zanzibar.map by 1.2.0-insider.1"
    assert seen[-1][1:] == (2, 2)
    assert hcv.h2_staged_levels(str(out)) == ["lockout", "zanzibar"]
    # (the builder's maps folder: links or copies of the output folder's files, the textures, the Xbox map)
    data = out / hcv.STAGING_H2_BUILD / "data" / "halo2" / "maps"
    assert sorted(os.listdir(data)) == ["lockout.map", "mainmenu.map", "shared.map", "sounds_en.dat",
                                        "sounds_neutral.dat", "textures.dat", "zanzibar.map"]
    assert sorted(os.listdir(out / hcv.STAGING_H2_BUILD / "data" / "maps")) == ["bloodgulch.map"]
    assert sorted(os.listdir(out / hcv.STAGING_H2_BUILD / "data" / "halo2" / "h2_fonts")) == ["conduit-13",
                                                                                             "font_table.txt"]
    # (the same again: nothing run; a level made by another builder is made again, the other kept)
    hcv.build_h2_levels(plan, str(out), builder, log=lambda message: None, runner=runner)
    assert len(runner.runs) == 2
    (folder / "lockout.made").write_text("1.1.9|old|0|en\n")
    hcv.build_h2_levels(plan, str(out), builder, log=lambda message: None, runner=runner)
    assert [stem for stem, _ in runner.runs] == ["zanzibar", "lockout", "lockout"]
    # (the builder's save folder is that builder's: another's is cleared)
    save = out / hcv.STAGING_H2_BUILD / "save"
    assert (save / "BUILDER.txt").read_text().startswith("1.2.0-insider.1|")
    (save / "BUILDER.txt").write_text("1.1.9|old\n")
    (save / "z").mkdir()
    (save / "z" / "cache000.map").write_bytes(b"old copy")
    for name in os.listdir(folder):
        if name.startswith("zanzibar"):
            os.remove(os.path.join(str(folder), name))
    hcv.build_h2_levels(plan, str(out), builder, log=lambda message: None, runner=runner)
    assert not (save / "z").exists() and (save / "BUILDER.txt").read_text().startswith("1.2.0-insider.1|")


def test_build_levels_of_an_older_builder(tmp_path):
    """A builder from before Halo 2's own folder writes its levels to its
    saves' t/h2: read from there, staged in halo2/levels all the same."""
    out, plan, builder = ready_out(tmp_path)
    hcv.build_h2_levels(plan, str(out), builder, log=lambda message: None, runner=FakeRunner(old_builder=True))
    assert hcv.h2_staged_levels(str(out)) == ["lockout", "zanzibar"]
    assert (out.joinpath(*hcv.STAGING_H2_LEVELS) / "h2kit.pack").is_file()


def test_build_levels_tries_a_slow_pc_again_and_names_a_failure(tmp_path):
    out, plan, builder = ready_out(tmp_path)
    runner = FakeRunner(forget=("zanzibar",))
    hcv.build_h2_levels(plan, str(out), builder, log=lambda message: None, runner=runner)
    # (one run for both maps; zanzibar's ended without its files, so it is made alone after)
    together = str(hcv.H2_BUILD_RUN_SECONDS_SLOW + 2 * hcv.H2_BUILD_RUN_SECONDS)
    assert runner.batches == ["zanzibar,lockout"]
    assert runner.runs == [("zanzibar", together), ("lockout", together), ("zanzibar", str(hcv.H2_BUILD_RUN_SECONDS))]
    out2, plan2, builder2 = ready_out(tmp_path / "second")
    with pytest.raises(hcv.InstallerError, match="Lockout could not be made: the level is too big"):
        hcv.build_h2_levels(plan2, str(out2), builder2, log=lambda message: None, runner=FakeRunner(fail="lockout"))
    assert hcv.h2_staged_levels(str(out2)) == ["zanzibar"]
    # (asked to go on: the level is left out with its reason, the others made)
    out3, plan3, builder3 = ready_out(tmp_path / "third")
    left_out = {}
    said = []
    seconds = hcv.build_h2_levels(plan3, str(out3), builder3, log=said.append, runner=FakeRunner(fail="lockout"),
                                  left_out=left_out)
    assert list(left_out) == ["lockout"] and "too big" in left_out["lockout"] and list(seconds) == ["zanzibar"]
    assert hcv.h2_staged_levels(str(out3)) == ["zanzibar"] and any("Lockout could not be made" in line for line in said)
    out4, plan4, builder4 = ready_out(tmp_path / "fourth", maps=("lockout",))
    with pytest.raises(hcv.InstallerError, match="None of the maps could be made"):
        hcv.build_h2_levels(plan4, str(out4), builder4, log=lambda message: None, runner=FakeRunner(fail="lockout"),
                            left_out={})


def test_build_levels_without_the_xbox_map(tmp_path):
    """MCC alone: the builder takes MCC's own bloodgulch.map (no Xbox map in
    its folder), and the maps that would not fit with that kit are left out
    of the plan, with a note."""
    root = tmp_path.joinpath(*MCC_PARTS)
    make_h2(str(root))
    out = tmp_path / "out"
    plan = hcv.h2_plan(str(root), levels("zanzibar", "headlong"), xbox_kit=False)
    assert [level.file for level in plan.levels] == ["zanzibar"]
    assert plan.notes and plan.notes[0].startswith("Headlong left out")
    hcv.install_h2_files(plan, str(out), log=lambda message: None)
    builder = hcv.read_h2_builder(make_builder(str(tmp_path / builder_name())), str(out), log=lambda message: None)
    runner = FakeRunner()
    hcv.build_h2_levels(plan, str(out), builder, log=lambda message: None, runner=runner)
    assert not runner.xbox_seen
    assert hcv.h2_staged_levels(str(out)) == ["zanzibar"]
    assert (out.joinpath(*hcv.STAGING_H2_LEVELS) / "zanzibar.made").read_text().strip().endswith("|mcc")
    # (with the Xbox map, the same level is made again, its kit the Xbox one)
    xbox = tmp_path / "xbox"
    make_xbox(str(xbox))
    hcv.install_h2_ce_source(str(xbox), str(out), log=lambda message: None)
    plan = hcv.h2_plan(str(root), levels("zanzibar", "headlong"), xbox_kit=True)
    assert [level.file for level in plan.levels] == ["zanzibar", "headlong"] and not plan.notes
    hcv.install_h2_files(plan, str(out), log=lambda message: None)
    hcv.build_h2_levels(plan, str(out), builder, log=lambda message: None, runner=runner)
    assert runner.xbox_seen and [stem for stem, _ in runner.runs] == ["zanzibar", "zanzibar", "headlong"]


# -- the command line

def test_h2_command(tmp_path, monkeypatch, capsys):
    root = tmp_path.joinpath("SteamLibrary", *MCC_PARTS)
    make_h2(str(root))
    monkeypatch.setattr(hcv, "steam_library_folders", lambda: [str(tmp_path / "SteamLibrary")])
    xbox = tmp_path / "xbox"
    make_xbox(str(xbox))
    builder = make_builder(str(tmp_path / builder_name()))
    runner = FakeRunner()
    monkeypatch.setattr(hcv, "run_h2_builder", runner)
    out = tmp_path / "out"
    assert hcv.main(["--out", str(out), "h2", "--list"]) == 0
    listed = capsys.readouterr().out
    assert "zanzibar             Zanzibar" in listed and "street_sweeper       left out" in listed
    assert "Outskirts (campaign)" in listed
    assert hcv.main(["--out", str(out), "h2", "--list", "--no-campaign"]) == 0
    assert "(campaign)" not in capsys.readouterr().out
    assert hcv.main(["--out", str(out), "h2", "--maps", "zanzibar,Ivory Tower", "--xbox", str(xbox),
                     "--builder", builder]) == 0
    assert [stem for stem, _ in runner.runs] == ["zanzibar", "cyclotron"]
    assert hcv.h2_staged_levels(str(out)) == ["cyclotron", "zanzibar"]
    assert "Halo 2 ready in" in capsys.readouterr().out
    # (the Xbox map once there, --xbox is not needed; a map that is left out is refused)
    assert hcv.main(["--out", str(out), "h2", "--maps", "lockout", "--builder", builder]) == 0
    assert hcv.main(["--out", str(out), "h2", "--maps", "street_sweeper", "--builder", builder]) == 1
    assert "District" in capsys.readouterr().out
    # (no Xbox disc: the kit is MCC's own, and Headlong is left out with a note)
    assert hcv.main(["--out", str(tmp_path / "empty"), "h2", "--maps", "lockout,headlong", "--builder", builder]) == 0
    said = capsys.readouterr().out
    assert "Headlong left out" in said and hcv.h2_staged_levels(str(tmp_path / "empty")) == ["lockout"]


# -- the window: Halo 2 from the game page to Finish, the files gathered for USB

def test_halo_2_in_the_window_end_to_end(root, tmp_path, monkeypatch):
    from test_flow import advance, radios, checks, complaints
    found = complaints(monkeypatch)
    import time as time_module
    library = tmp_path / "SteamLibrary"
    maps, _ = make_h2(str(library.joinpath(*MCC_PARTS)))
    fakes.make_mcc(str(library.joinpath(*MCC_PARTS)))  # (Halo CE's MCC files too: it is always ticked)
    monkeypatch.setattr(hcv, "steam_library_folders", lambda: [str(library)])
    xbox = tmp_path / "xbox"
    make_xbox(str(xbox))
    builder = make_builder(str(tmp_path / builder_name()))
    runner = FakeRunner()
    monkeypatch.setattr(hcv, "run_h2_builder", runner)
    window = hcv.InstallerWindow(root, str(tmp_path / "out"))
    assert window.h2_root.get() == maps
    advance(window, root, "license")
    window.accepted.set("yes")
    advance(window, root, "game")
    assert checks(window)["Halo: Combat Evolved (required)"].instate(["disabled", "selected"])
    assert checks(window)["Halo 3"].instate(["disabled"])
    checks(window)["Halo 2"].invoke()
    root.update()
    assert window.chosen() == ("halo-ce", "halo-2")
    advance(window, root, "platform")
    assert window.platform.get() == "vita"
    assert radios(window)["PC"].instate(["disabled"])
    advance(window, root, "game_files", "halo2_files")
    assert window.h2_list.size() == len(hcv.h2_levels())
    assert len(window.h2_list.curselection()) == len(hcv.h2_levels())
    window.h2_list.selection_clear(0, "end")
    for index, level in enumerate(window.h2_listed):
        if level.file in ("zanzibar", "lockout"):
            window.h2_list.selection_set(index)
    window.h2_selection_changed()
    assert window.h2_estimate.get().startswith("2 multiplayer maps:")
    window.h2_xbox.set(str(xbox))
    window.h2_builder.set(builder)
    advance(window, root, "destination")
    assert len(window.h2_plan.levels) == 2
    radios(window)["Only gather them in that folder; I copy them with VitaShell's USB mode"].invoke()
    root.update()
    # (the free space box must be ticked)
    window.next_button.invoke()
    root.update()
    assert window.page == "destination" and found and "free space" in found[-1]
    for text, check in checks(window).items():
        if text.startswith("ux0: has at least"):
            check.invoke()
    root.update()
    advance(window, root, "status", "ready")
    summary = "\n".join(window.summary())
    assert "Halo 2 maps to make: 2" in summary and "Lockout, Zanzibar" in summary and "VitaShell's USB mode" in summary
    window.next_button.invoke()
    root.update()
    assert window.page == "installing"
    deadline = time_module.time() + 30
    while window.page != "finish" and time_module.time() < deadline:
        root.update()
        time_module.sleep(0.02)
    assert window.page == "finish" and window.outcome == "done", window.reason
    assert [stem for stem, _ in runner.runs] == ["lockout", "zanzibar"]
    out = tmp_path / "out"
    assert hcv.h2_staged_levels(str(out)) == ["lockout", "zanzibar"]
    assert hcv.h2_ce_source_ready(str(out))
    assert sorted(os.listdir(out / "maps")) == ["bloodgulch.map"]
    assert sorted(os.listdir(out / "halo2" / "maps")) == ["lockout.map", "mainmenu.map", "shared.map",
                                                          "sounds_en.dat", "sounds_neutral.dat", "zanzibar.map"]
    uploads = {(item.folder, item.name) for item in hcv.staged_uploads(str(out))}
    assert ("ux0:data/project-ark/halo2/levels", "zanzibar.map") in uploads
    assert ("ux0:data/project-ark/halo2/maps", "sounds_neutral.dat") in uploads
    assert not any(folder.endswith("/saves/t/h2") or (folder == "ux0:data/project-ark/maps" and name != "bloodgulch.map")
                   for folder, name in uploads)


# -- the uploads' manifest (the FTP server stand-in is test_ftp.py's)

def test_manifest_round_trip_and_scope(tmp_path):
    entries = {"ux0:data/project-ark/halo2/levels/zanzibar.h2menu": ("a" * 64, 621116, "1.2.0|v|1|en|mcc"),
               "ux0:data/project-ark/halo2/maps/sounds_en.dat": ("b" * 64, 5, "-")}
    text = hcv.manifest_text(entries)
    assert hcv.read_manifest(text) == entries
    assert hcv.read_manifest(None) == {} and hcv.read_manifest(b"garbage\n1 2\n") == {}
    maps = hcv.VITA_GAME_FOLDER + "/" + "/".join(hcv.STAGING_H2_MAPS)
    ce_maps = hcv.VITA_GAME_FOLDER + "/" + hcv.STAGING_MAPS
    levels = hcv.H2_MANIFEST_FOLDER
    assert levels == "ux0:data/project-ark/halo2/levels"
    assert not hcv.h2_upload_item(hcv.UploadItem("x", ce_maps, "zanzibar.map", 1))
    assert hcv.h2_upload_item(hcv.UploadItem("x", levels, "zanzibar.map", 1))
    assert hcv.h2_upload_item(hcv.UploadItem("x", levels, "h2kit.pack", 1))
    assert not hcv.h2_upload_item(hcv.UploadItem("x", levels, hcv.H2_MANIFEST, 1))
    assert hcv.h2_upload_item(hcv.UploadItem("x", maps, "sounds_neutral.dat", 1))
    assert hcv.h2_upload_item(hcv.UploadItem("x", maps, "h2_beavercreek.map", 1))
    assert hcv.h2_upload_item(hcv.UploadItem("x", maps, "shared.map", 1))
    assert not hcv.h2_upload_item(hcv.UploadItem("x", maps, "a10.map", 1))
    assert not hcv.h2_upload_item(hcv.UploadItem("x", maps, "bloodgulch.map", 1))
    assert not hcv.h2_upload_item(hcv.UploadItem("x", hcv.VITA_GAME_FOLDER, "default.xbe", 1))
    # (the digest cache: by size and time)
    path = tmp_path / "f.bin"
    path.write_bytes(b"one")
    first = hcv.file_digest(str(path))
    assert first == hcv.file_sha256(str(path))
    path.write_bytes(b"two")
    assert hcv.file_digest(str(path)) == hcv.file_sha256(str(path)) != first
    level = tmp_path / "zanzibar.map"
    level.write_bytes(b"x")
    assert hcv.item_stamp(hcv.UploadItem(str(level), levels, "zanzibar.map", 1)) == "-"
    (tmp_path / "zanzibar.made").write_text("1.2.0|v|1|en|mcc\n")
    assert hcv.item_stamp(hcv.UploadItem(str(level), levels, "zanzibar.map", 1)) == "1.2.0|v|1|en|mcc"


def test_campaign_tick_on_the_halo_2_page(root, tmp_path, monkeypatch):
    """Multiplayer maps and Campaign missions are each a tick, both on with
    Halo 2; unticking the missions clears them from the list (and their
    size and time from the estimate), ticking one back ticks the kind."""
    from test_flow import advance, checks, complaints
    complaints(monkeypatch)
    library = tmp_path / "SteamLibrary"
    make_h2(str(library.joinpath(*MCC_PARTS)))
    fakes.make_mcc(str(library.joinpath(*MCC_PARTS)))
    monkeypatch.setattr(hcv, "steam_library_folders", lambda: [str(library)])
    window = hcv.InstallerWindow(root, str(tmp_path / "out"))
    advance(window, root, "license")
    window.accepted.set("yes")
    advance(window, root, "game")
    checks(window)["Halo 2"].invoke()
    root.update()
    advance(window, root, "platform", "game_files", "halo2_files")
    boxes = checks(window)
    assert boxes["Multiplayer maps"].instate(["selected"]) and boxes["Campaign missions"].instate(["selected"])
    assert len(window.h2_list.curselection()) == len(hcv.h2_levels())
    import re
    assert re.match(r"\d+ multiplayer maps, 15 missions:", window.h2_estimate.get()), window.h2_estimate.get()
    boxes["Campaign missions"].invoke()
    root.update()
    assert [level.campaign for level in window.h2_levels_chosen()] == [False] * len(hcv.h2_levels(campaign=False))
    assert re.match(r"\d+ multiplayer maps:", window.h2_estimate.get())
    # (one mission picked in the list ticks the kind again)
    window.h2_list.selection_set(next(index for index, level in enumerate(window.h2_listed) if level.campaign))
    window.h2_selection_changed()
    assert window.h2_groups["campaign"].get()
    assert sum(level.campaign for level in window.h2_levels_chosen()) == 1
    assert re.match(r"\d+ multiplayer maps, 1 mission:", window.h2_estimate.get())
    boxes["Multiplayer maps"].invoke()
    root.update()
    assert [level.campaign for level in window.h2_levels_chosen()] == [True]
    assert window.h2_estimate.get().startswith("1 mission:")

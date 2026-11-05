# SPDX-License-Identifier: GPL-3.0-only
"""Halo 2 (1.2.0): MCC's Halo 2 folder found and read, the plan of what goes
to the Vita, the files copied and checked, the Xbox map for the kit (the
game makes the kit and each level itself), and the uploads of all of it.
Every game file here is made up."""

import os
import struct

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


def levels(*files):
    return [hcv.h2_level_named(name) for name in files]


# -- the maps offered

def test_levels_offered_and_named():
    offered = hcv.h2_levels()
    assert [level.file for level in offered][:3] == ["ascension", "backwash", "beavercreek"]
    assert [level.name for level in offered if level.campaign][:2] == ["The Heretic", "Armory"]
    assert len([level for level in offered if level.campaign]) == 15
    assert "street_sweeper" in [level.file for level in offered]  # (none is left out now)
    assert all(not level.campaign for level in hcv.h2_levels(campaign=False))
    assert hcv.h2_level_named("beavercreek").stem == "h2_beavercreek"
    assert hcv.h2_level_named("Ivory Tower").file == "cyclotron"
    assert hcv.h2_level_named("ZANZIBAR").name == "Zanzibar"
    assert hcv.h2_level_named("outskirts").campaign
    assert hcv.h2_level_named("District").file == "street_sweeper"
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


def test_plan_sizes_by_kind(tmp_path):
    maps, _ = make_h2(str(tmp_path.joinpath("SteamLibrary", *MCC_PARTS)))
    both = hcv.h2_plan(maps, [hcv.h2_level_named("zanzibar"), hcv.h2_level_named("outskirts")])
    assert [level.file for level in both.multiplayer] == ["zanzibar"]
    assert [level.file for level in both.campaign] == ["03a_oldmombasa"]
    # (MCC's files alone go to the Vita, textures.dat too: no level files, no kit - the game makes them)
    assert both.vita_size == sum(item.size for item in both.files) + both.textures.size
    assert any(item.parts[-1] == hcv.H2_CAMPAIGN_SHARED_MAP + ".map" for item in both.files)


# -- MCC's Halo 2 folder

def test_h2_folder_from_any_pick(tmp_path):
    root = tmp_path.joinpath("SteamLibrary", *MCC_PARTS)
    maps, _ = make_h2(str(root))
    for pick in (root, root / "halo2", maps, tmp_path / "SteamLibrary", tmp_path / "SteamLibrary" / "steamapps"):
        assert hcv.h2_maps_folder_of(str(pick)) == maps, pick
    assert hcv.h2_maps_folder_of(str(tmp_path)) is None
    assert hcv.h2_maps_folder_of(str(tmp_path / "nowhere")) is None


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
        "halo2/h2_fonts/conduit-12", "halo2/h2_fonts/conduit-13", "halo2/h2_fonts/font_table.txt",
        "halo2/h2_fonts/handel_gothic-11",
        "halo2/maps/lockout.map", "halo2/maps/mainmenu.map", "halo2/maps/shared.map", "halo2/maps/sounds_en.dat",
        "halo2/maps/sounds_neutral.dat", "halo2/maps/zanzibar.map"]
    assert plan.textures is not None and plan.textures.parts == ("halo2", "maps", "textures.dat")
    copied = sum(item.size for item in plan.files)
    assert copied == sum(len(files[item.parts[-1]]) for item in plan.files if item.kind != "font") + \
        sum(item.size for item in plan.files if item.kind == "font")
    assert plan.copy_size == copied + len(files["textures.dat"])
    assert plan.vita_size == plan.copy_size
    assert plan.vita_free_needed == plan.vita_size + hcv.H2_VITA_CACHE_BYTES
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
    # (levels an earlier Setup made, in halo2/levels or saves/t/h2, and its builder's folder: not sent)
    for folder in (out / "halo2" / "levels", out / "saves" / "t" / "h2", out / "h2-build" / "data" / "maps"):
        folder.mkdir(parents=True)
        for name in ("zanzibar.map", "zanzibar.h2hud", "zanzibar.h2menu", "h2kit.pack", "emblems.h2emblem"):
            (folder / name).write_bytes(b"y")
    items = {(item.folder, item.name) for item in hcv.staged_uploads(str(out))}
    assert items == {
        ("ux0:data/project-ark/halo2/maps", "zanzibar.map"), ("ux0:data/project-ark/halo2/maps", "shared.map"),
        ("ux0:data/project-ark/halo2/maps", "sounds_neutral.dat"), ("ux0:data/project-ark/halo2/maps", "sounds_en.dat"),
        # (textures.dat too: the game makes every level's textures from it; other .dat files are not sent)
        ("ux0:data/project-ark/halo2/maps", "textures.dat")}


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


# -- the command line

def test_h2_command(tmp_path, monkeypatch, capsys):
    root = tmp_path.joinpath("SteamLibrary", *MCC_PARTS)
    make_h2(str(root))
    monkeypatch.setattr(hcv, "steam_library_folders", lambda: [str(tmp_path / "SteamLibrary")])
    xbox = tmp_path / "xbox"
    make_xbox(str(xbox))
    out = tmp_path / "out"
    assert hcv.main(["--out", str(out), "h2", "--list"]) == 0
    listed = capsys.readouterr().out
    assert "zanzibar             Zanzibar" in listed and "street_sweeper       District" in listed
    assert "left out" not in listed and "Outskirts (campaign)" in listed
    assert hcv.main(["--out", str(out), "h2", "--list", "--no-campaign"]) == 0
    assert "(campaign)" not in capsys.readouterr().out
    assert hcv.main(["--out", str(out), "h2", "--maps", "zanzibar,Ivory Tower", "--xbox", str(xbox)]) == 0
    assert sorted(os.listdir(out / "halo2" / "maps")) == ["cyclotron.map", "mainmenu.map", "shared.map",
                                                          "sounds_en.dat", "sounds_neutral.dat", "textures.dat",
                                                          "zanzibar.map"]
    assert hcv.h2_ce_source_ready(str(out)) and not (out / "halo2" / "levels").exists()
    assert "Halo 2 ready in" in capsys.readouterr().out
    # (the Xbox map once there, --xbox is not needed; no builder is asked for)
    assert hcv.main(["--out", str(out), "h2", "--maps", "lockout"]) == 0
    assert (out / "halo2" / "maps" / "lockout.map").is_file()
    with pytest.raises(SystemExit):
        hcv.main(["--out", str(out), "h2", "--maps", "lockout", "--builder", "x"])
    capsys.readouterr()
    # (no Xbox disc: the kit is the game's to make from MCC's own; nothing is left out)
    assert hcv.main(["--out", str(tmp_path / "empty"), "h2", "--maps", "lockout,headlong"]) == 0
    assert (tmp_path / "empty" / "halo2" / "maps" / "headlong.map").is_file()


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
    assert not hasattr(window, "h2_builder")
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
    assert "Halo 2 maps to copy: 2" in summary and "Lockout, Zanzibar" in summary and "VitaShell's USB mode" in summary
    assert "builder" not in summary.lower() and "making" not in summary.lower()
    window.next_button.invoke()
    root.update()
    assert window.page == "installing"
    deadline = time_module.time() + 30
    while window.page != "finish" and time_module.time() < deadline:
        root.update()
        time_module.sleep(0.02)
    assert window.page == "finish" and window.outcome == "done", window.reason
    out = tmp_path / "out"
    assert not (out / "halo2" / "levels").exists() and not (out / "h2-build").exists()
    assert hcv.h2_ce_source_ready(str(out))
    assert sorted(os.listdir(out / "maps")) == ["bloodgulch.map"]
    assert sorted(os.listdir(out / "halo2" / "maps")) == ["lockout.map", "mainmenu.map", "shared.map",
                                                          "sounds_en.dat", "sounds_neutral.dat", "textures.dat",
                                                          "zanzibar.map"]
    uploads = {(item.folder, item.name) for item in hcv.staged_uploads(str(out))}
    # (to the app chosen: the window's default, the insider's)
    assert (hcv.H2_VITA_ROOT + "/halo2/maps", "zanzibar.map") in uploads
    assert (hcv.H2_VITA_ROOT + "/halo2/maps", "sounds_neutral.dat") in uploads
    assert not any(folder.endswith("/halo2/levels") for folder, name in uploads)
    assert not any(folder.endswith("/saves/t/h2") or (folder == "ux0:data/project-ark/maps" and name != "bloodgulch.map")
                   for folder, name in uploads)


# -- the uploads' manifest (the FTP server stand-in is test_ftp.py's)

def test_manifest_round_trip_and_scope(tmp_path):
    entries = {"ux0:data/project-ark/halo2/maps/zanzibar.map": ("a" * 64, 621116, "-"),
               "ux0:data/project-ark/halo2/maps/sounds_en.dat": ("b" * 64, 5, "-")}
    text = hcv.manifest_text(entries)
    assert hcv.read_manifest(text) == entries
    assert hcv.read_manifest(None) == {} and hcv.read_manifest(b"garbage\n1 2\n") == {}
    maps = hcv.VITA_GAME_FOLDER + "/" + "/".join(hcv.STAGING_H2_MAPS)
    ce_maps = hcv.VITA_GAME_FOLDER + "/" + hcv.STAGING_MAPS
    assert hcv.H2_MANIFEST_FOLDER == maps == "ux0:data/project-ark/halo2/maps"
    assert hcv.H2_MANIFEST_OLD_FOLDER == "ux0:data/project-ark/halo2/levels"
    levels = hcv.H2_MANIFEST_OLD_FOLDER
    assert not hcv.h2_upload_item(hcv.UploadItem("x", ce_maps, "zanzibar.map", 1))
    assert not hcv.h2_upload_item(hcv.UploadItem("x", levels, "zanzibar.map", 1))
    assert not hcv.h2_upload_item(hcv.UploadItem("x", maps, hcv.H2_MANIFEST, 1))
    assert hcv.h2_upload_item(hcv.UploadItem("x", maps, "textures.dat", 1))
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


def test_campaign_tick_on_the_halo_2_page(root, tmp_path, monkeypatch):
    """Multiplayer maps and Campaign missions are each a tick, both on with
    Halo 2; unticking the missions clears them from the list (and their
    size from the estimate), ticking one back ticks the kind."""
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

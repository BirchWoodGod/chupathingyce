# SPDX-License-Identifier: GPL-3.0-only
"""What is already there: the Vita asked over FTP (fakes.MiniVita) for the
app and its version, the shader compiler, Halo CE's game files in either
layout, Halo 2's MCC maps in halo2/maps;
this PC's install record; and the window's What Is There page, which does
only what is missing."""

import os
import struct
import time

import pytest

import fakes
import halo_ce_vita_installer as hcv

VITA_GAME = ("data", "project-ark")


def make_sfo(entries):
    """A param.sfo with these text entries."""
    keys = b""
    values = b""
    index = b""
    for key, value in entries.items():
        data = value.encode("utf-8") + b"\0"
        index += struct.pack("<HHIII", len(keys), 0x0204, len(data), (len(data) + 3) & ~3, len(values))
        keys += key.encode("ascii") + b"\0"
        values += data + bytes(((len(data) + 3) & ~3) - len(data))
    keys += bytes((4 - len(keys) % 4) % 4)
    header_size = 20 + len(index)
    return struct.pack("<4sIIII", b"\0PSF", 0x101, header_size, header_size + len(keys), len(entries)) + \
        index + keys + values


def write(root, parts, data=b"x"):
    path = os.path.join(root, *parts)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as file:
        file.write(data)


def install_app(vita, version="01.12"):
    write(vita, ("app", "HCEV00001", "eboot.bin"), b"eboot")
    write(vita, ("app", "HCEV00001", "sce_sys", "param.sfo"),
          make_sfo({"APP_VER": version, "TITLE_ID": "HCEV00001", "TITLE": "Halo CE"}))
    write(vita, ("data", "libshacccg.suprx"), b"shaders")  # (ur0:data maps under the same root)


def install_xbox_layout(vita, size=64, skip=(), sizes=None):
    write(vita, VITA_GAME + ("default.xbe",), b"XBEH" + bytes(60))
    names = list(hcv.XBOX_REQUIRED_MAPS) + [stem + ".map" for stem in hcv.XBOX_MULTIPLAYER_MAPS] + \
        [name for name, _ in hcv.PC_RESOURCE_MAPS]
    for name in names:
        if name in skip:
            continue
        write(vita, VITA_GAME + ("maps", name), bytes((sizes or {}).get(name, size)))


def connected(vita):
    client = hcv.VitaFtp("127.0.0.1", vita.port, 5.0)
    client.connect()
    return client


def test_param_sfo_is_read():
    data = make_sfo({"APP_VER": "01.11", "TITLE_ID": "HCEV00001", "TITLE": "Halo CE"})
    assert hcv.parse_sfo(data) == {"APP_VER": "01.11", "TITLE_ID": "HCEV00001", "TITLE": "Halo CE"}
    assert hcv.parse_sfo(None) == {} and hcv.parse_sfo(b"junk") == {} and hcv.parse_sfo(data[:30]) == {}
    assert hcv.app_version_of("1.1.1") == "01.11" and hcv.app_version_of("1.2.0") == "01.20"
    assert hcv.app_version_of("1.1.2-beta.3") == "01.12" and hcv.app_version_of("x") == ""


def test_an_empty_vita_has_nothing(tmp_path):
    with fakes.MiniVita(str(tmp_path / "vita")) as vita:
        found = hcv.vita_status(connected(vita))
    ce, h2 = found["halo-ce"], found["halo-2"]
    assert ce.state == "install" and not ce.found and ce.missing == ["the game (its VPK)"]
    assert any("libshacccg" in note for note in ce.notes)
    assert h2.state == "install" and not h2.found and h2.missing == [] and h2.notes == []
    assert ce.line() == "Not installed: will install"


def test_halo_ce_complete_in_the_xbox_layout_is_all_good(tmp_path):
    vita = str(tmp_path / "vita")
    install_app(vita)
    install_xbox_layout(vita)
    with fakes.MiniVita(vita) as server:
        found = hcv.vita_status(connected(server))
    ce = found["halo-ce"]
    assert ce.found and ce.version == "01.12" and ce.state == "good" and ce.line() == "Installed, all good"
    assert not ce.missing and not ce.outdated and ce.notes == ["Game files on the Vita: the Xbox game's, in maps."]
    assert "maps/a10.map" in ce.good and "bitmaps.map" in ce.good and "./default.xbe" in ce.good


def test_missing_and_changed_files_are_counted(tmp_path):
    """A map that is not there is missing; one the output folder holds at
    another size is out of date; the app's absence needs the VPK."""
    vita = str(tmp_path / "vita")
    install_xbox_layout(vita, skip=("b40.map", "loc.map"), sizes={"a10.map": 100})
    out = str(tmp_path / "out")
    write(out, ("maps", "a10.map"), bytes(200))  # (changed)
    write(out, ("maps", "a30.map"), bytes(64))  # (the same)
    with fakes.MiniVita(vita) as server:
        found = hcv.vita_status(connected(server), out)
    ce = found["halo-ce"]
    assert ce.found and ce.state == "fix"
    assert ce.missing == ["the game (its VPK)", "maps/b40.map", "loc.map"]
    assert ce.outdated == ["maps/a10.map"]
    assert ce.line() == "Installed, 4 files missing or out of date: will fix"


def test_halo_ce_from_mcc_is_read_in_its_own_layout(tmp_path):
    vita = str(tmp_path / "vita")
    install_app(vita, "01.11")
    mcc = VITA_GAME + ("mcc", "halo1")
    for stem in ("ui", "bitmaps") + hcv.MCC_CAMPAIGN_MAPS + hcv.MCC_MULTIPLAYER_MAPS:
        if stem != "timberland":
            write(vita, mcc + ("maps", stem + ".map"), bytes(64))
    for name, _ in hcv.PC_RESOURCE_MAPS:
        write(vita, mcc + ("maps", "custom_edition", name), bytes(64))
    write(vita, mcc + ("sound", "pc", hcv.MCC_SOUND_BANK), bytes(64))
    with fakes.MiniVita(vita) as server:
        found = hcv.vita_status(connected(server))
    ce = found["halo-ce"]
    assert ce.version == "01.11" and ce.state == "fix" and ce.missing == ["mcc/halo1/maps/timberland.map"]
    assert ce.notes == ["Game files on the Vita: from MCC, in mcc/halo1."]
    assert "mcc/halo1/sound/pc/sounds_adpcm.fsb" in ce.good and "bitmaps.map" in ce.good


def test_halo_2_maps_in_halo2_maps(tmp_path):
    """Halo 2 is there when MCC's maps are in halo2/maps: Zanzibar there and
    the output folder's size: good; Lockout there at another size: out of
    date; Ivory Tower not there: missing. The shared maps and the sound
    files and textures.dat are looked for too. An earlier Setup's
    halo2/levels, and Halo 2 maps in Halo CE's maps/, do not count."""
    vita = str(tmp_path / "vita")
    install_app(vita)
    install_xbox_layout(vita)
    maps = VITA_GAME + ("halo2", "maps")
    for stem in ("zanzibar", "lockout", "shared", "mainmenu"):
        write(vita, maps + (stem + ".map",), b"mcc " + stem.encode())
    write(vita, maps + ("sounds_en.dat",), b"sounds")
    write(vita, maps + ("textures.dat",), b"textures")
    write(vita, VITA_GAME + ("maps", "coagulation.map"), b"old place")
    for name in ("cyclotron.map", "cyclotron.h2menu", "h2kit.pack", "emblems.h2emblem"):
        write(vita, VITA_GAME + ("halo2", "levels", name), b"old level")
    out = tmp_path / "out"
    (out / "halo2" / "maps").mkdir(parents=True)
    (out / "halo2" / "maps" / "zanzibar.map").write_bytes(b"mcc zanzibar")
    (out / "halo2" / "maps" / "lockout.map").write_bytes(b"mcc lockout, updated")
    levels = {level.file: level for level in hcv.h2_levels()}
    wanted = [levels["zanzibar"], levels["lockout"], levels["cyclotron"]]
    with fakes.MiniVita(vita) as server:
        client = connected(server)
        found = hcv.vita_status(client, str(out), wanted)
        plain = hcv.vita_status(client)
    h2 = found["halo-2"]
    assert h2.found and h2.state == "fix"
    assert h2.good == ["shared.map", "mainmenu.map", "textures.dat", "Zanzibar"]
    assert h2.outdated == ["Lockout"] and h2.missing == ["Ivory Tower"]
    assert h2.line() == "Installed, 2 files missing or out of date: will fix"
    # (a mission wanted: single_player_shared.map too)
    with fakes.MiniVita(vita) as server:
        mission = hcv.vita_status(connected(server), "", [levels["03a_oldmombasa"]])["halo-2"]
    assert mission.missing == ["single_player_shared.map", "Outskirts"]
    # (an insider.4 or older Setup's card: MCC's maps and sounds but no
    # textures.dat, which the game needs now - not "all good")
    old = str(tmp_path / "old")
    install_app(old)
    for stem in ("zanzibar", "shared", "mainmenu"):
        write(old, maps + (stem + ".map",), b"mcc " + stem.encode())
    write(old, maps + ("sounds_en.dat",), b"sounds")
    for name in ("zanzibar.map", "h2kit.pack"):
        write(old, VITA_GAME + ("halo2", "levels", name), b"old level")
    with fakes.MiniVita(old) as server:
        older = hcv.vita_status(connected(server))["halo-2"]
    assert older.found and older.missing == ["textures.dat"] and older.state != "good"
    # (asked for nothing: how many maps are there, for the games page)
    assert plain["halo-2"].found and plain["halo-2"].notes == ["Halo 2 maps on the Vita: 2."]
    assert plain["halo-2"].state == "good"
    # (levels alone, an earlier Setup's, and no MCC maps in halo2/maps: Halo 2 is not there)
    bare = str(tmp_path / "bare")
    install_app(bare)
    for name in ("zanzibar.map", "zanzibar.h2menu", "h2kit.pack"):
        write(bare, VITA_GAME + ("halo2", "levels", name), b"old level")
    write(bare, VITA_GAME + ("maps", "zanzibar.map"), b"mcc zanzibar, old place")
    with fakes.MiniVita(bare) as server:
        assert not hcv.vita_status(connected(server))["halo-2"].found


def test_pc_status_reads_the_install_record(tmp_path):
    assert hcv.pc_status(None).state == "install"
    assert hcv.pc_status(str(tmp_path)).state == "install"
    from test_flow import installed
    folder = installed(tmp_path)
    status = hcv.pc_status(str(folder))
    assert status.found and status.state == "good" and status.version
    os.remove(os.path.join(str(folder), "build", "linux", "maps", "a10.map"))
    status = hcv.pc_status(str(folder))
    assert status.state == "fix" and status.missing == ["build/linux/maps/a10.map"]


# -- the window

def test_the_window_does_only_what_is_missing(root, tmp_path, monkeypatch):
    """Halo CE all there on the Vita, Halo 2 ticked with two maps wanted and
    one of them there: the page says so per game, Halo CE's steps are left
    out, and Halo 2's plan keeps the map that is missing."""
    from test_flow import advance, checks, complaints, radios, texts
    from test_h2 import MCC_PARTS, make_h2
    complaints(monkeypatch)
    library = tmp_path / "SteamLibrary"
    make_h2(str(library.joinpath(*MCC_PARTS)))
    fakes.make_mcc(str(library.joinpath(*MCC_PARTS)))
    monkeypatch.setattr(hcv, "steam_library_folders", lambda: [str(library)])
    vita = str(tmp_path / "vita")
    install_app(vita, hcv.app_version_of(hcv.VERSION))
    install_xbox_layout(vita)
    for stem in ("zanzibar", "shared", "mainmenu"):
        write(vita, VITA_GAME + ("halo2", "maps", stem + ".map"), b"mcc " + stem.encode())
    write(vita, VITA_GAME + ("halo2", "maps", "sounds_en.dat"), b"sounds")
    write(vita, VITA_GAME + ("halo2", "maps", "textures.dat"), b"textures")
    with fakes.MiniVita(vita) as server:
        window = hcv.InstallerWindow(root, str(tmp_path / "out"))
        window.vita_target.set("stable")  # (the stable app, HCEV00001, is the one installed here)
        advance(window, root, "license")
        window.accepted.set("yes")
        advance(window, root, "game")
        checks(window)["Halo 2"].invoke()
        root.update()
        advance(window, root, "platform", "game_files", "halo2_files")
        window.h2_list.selection_clear(0, "end")
        for index, level in enumerate(window.h2_listed):
            if level.file in ("zanzibar", "lockout"):
                window.h2_list.selection_set(index)
        window.h2_selection_changed()
        advance(window, root, "destination")
        window.host.set("127.0.0.1:%d" % server.port)
        window.h2_space_ok.set(True)
        advance(window, root, "status")
        deadline = time.time() + 20
        while (window.prober and window.prober.is_alive() or not window.statuses) and time.time() < deadline:
            root.update()
            time.sleep(0.02)
        root.update()
        shown = texts(window)
        assert any(text.startswith("Halo: Combat Evolved (version %s): Installed, all good" % hcv.app_version_of(hcv.VERSION))
                   for text in shown), shown
        assert any(text == "Halo 2: Installed, 1 file missing or out of date: will fix" for text in shown), shown
        assert any(text == "Missing: Lockout" for text in shown), shown
        assert "Fix Halo 2 (only what is missing or out of date is sent)" in checks(window)
        assert not window.game_work("halo-ce") and window.game_work("halo-2")
        # (the Vita's address is remembered for the next run)
        assert hcv.load_settings()["vita_host"] == "127.0.0.1:%d" % server.port
        advance(window, root, "ready")
        summary = "\n".join(window.summary())
        assert "Halo: Combat Evolved: Installed, all good" in summary and "Halo 2 maps to copy: 1 (the Vita has Zanzibar)" in summary
        tasks = window.vita_tasks()
        names = [task.label for task in tasks]
        assert "Copying the game files from MCC" not in names and "Sending the game package to the Vita" not in names
        assert names[-1] == "Sending the files to the Vita" and names[0] == "Copying Halo 2's files from MCC"
        assert any("Halo 2 maps to copy: 1 of 2" in line for line in window.log_lines)
        # (Halo 2 unticked for the fix: nothing is left to do)
        window.fix["halo-2"].set(False)
        assert [task.label for task in window.vita_tasks()] == ["Nothing to do: everything is there"]
        assert radios  # (imported for the page's radios; the USB choice is not taken here)


def test_the_games_page_pre_ticks_what_the_last_vita_has(root, tmp_path, monkeypatch):
    """Setup remembers the Vita's address: at its start it asks that Vita,
    and the games page says per game what it found; Halo 2 there is ticked."""
    from test_flow import advance, checks, texts
    vita = str(tmp_path / "vita")
    install_app(vita, "01.11")
    install_xbox_layout(vita, skip=("c10.map",))
    for stem in ("zanzibar", "shared", "mainmenu"):
        write(vita, VITA_GAME + ("halo2", "maps", stem + ".map"), b"mcc " + stem.encode())
    write(vita, VITA_GAME + ("halo2", "maps", "sounds_en.dat"), b"sounds")
    write(vita, VITA_GAME + ("halo2", "maps", "textures.dat"), b"textures")
    with fakes.MiniVita(vita) as server:
        hcv.save_settings({"vita_host": "127.0.0.1:%d" % server.port})
        hcv.VITA_TARGET_DEFAULT, default = "stable", hcv.VITA_TARGET_DEFAULT  # (the start's probe: the stable app's)
        try:
            window = hcv.InstallerWindow(root, str(tmp_path / "out"))
        finally:
            hcv.VITA_TARGET_DEFAULT = default
        assert window.host.get() == "127.0.0.1:%d" % server.port
        advance(window, root, "license")
        window.accepted.set("yes")
        advance(window, root, "game")
        deadline = time.time() + 20
        while not window.statuses and time.time() < deadline:
            root.update()
            time.sleep(0.02)
        root.update()
        shown = texts(window)
        assert any("On the PS Vita at 127.0.0.1: Installed, with 1 file missing or out of date (version 01.11)." in text
                   for text in shown), shown
        assert any("On the PS Vita at 127.0.0.1: Installed, all good." in text for text in shown), shown
        assert checks(window)["Halo 2"].instate(["selected"]) and window.chosen() == ("halo-ce", "halo-2")


@pytest.fixture
def root():
    tkinter = pytest.importorskip("tkinter", exc_type=ImportError)
    try:
        window = tkinter.Tk()
    except tkinter.TclError as error:
        pytest.skip("no display: %s" % error)
    yield window
    try:
        window.destroy()
    except tkinter.TclError:
        pass


def test_halo_ce_read_from_the_1_1_folder_name(tmp_path):
    """A Vita of 1.1.x has the game's folder as ux0:data/haloce-vita: What Is
    There reads it there (1.2.0's game renames it to project-ark at its first
    start); with both, project-ark is read."""
    vita = str(tmp_path / "vita")
    install_app(vita)
    write(vita, ("data", "haloce-vita", "default.xbe"), b"XBEH" + bytes(60))
    for name in list(hcv.XBOX_REQUIRED_MAPS) + [stem + ".map" for stem in hcv.XBOX_MULTIPLAYER_MAPS] + \
            [name for name, _ in hcv.PC_RESOURCE_MAPS]:
        write(vita, ("data", "haloce-vita", "maps", name), bytes(64))
    with fakes.MiniVita(vita) as server:
        status = hcv.vita_status(connected(server))
        assert status["halo-ce"].state == "good" and not status["halo-ce"].missing
    os.makedirs(os.path.join(vita, "data", "project-ark"))
    with fakes.MiniVita(vita) as server:
        status = hcv.vita_status(connected(server))
        assert status["halo-ce"].missing

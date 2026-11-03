# SPDX-License-Identifier: GPL-3.0-only
"""Halo 2's uploads resumed by content: the manifest on the Vita (its hashes
and builder stamps) decides what is sent again, against a small FTP server
of the tests' own (fakes.MiniVita: no pyftpdlib needed)."""

import os

import fakes
import halo_ce_vita_installer as hcv
def test_halo_2_files_resume_by_content(tmp_path):
    """Every .h2menu is the same size: a file made again by a newer builder
    passes a size check. Halo 2's files are resumed by the manifest on the
    Vita (their hashes), the other files by size as before."""
    out = tmp_path / "out"
    levels = out.joinpath(*hcv.STAGING_H2_LEVELS)
    levels.mkdir(parents=True)
    (out / "maps").mkdir()
    (out / "halo2" / "maps").mkdir(parents=True)
    (levels / "zanzibar.map").write_bytes(b"level one")
    (levels / "zanzibar.h2menu").write_bytes(b"menu-A")
    (levels / "zanzibar.made").write_text("1.2.0|v1|100|en|mcc\n")
    (levels / "h2kit.pack").write_bytes(b"kit")
    (out / "halo2" / "maps" / "zanzibar.map").write_bytes(b"mcc map")
    (out / "halo2" / "maps" / "sounds_en.dat").write_bytes(b"sounds")
    (out / "maps" / "a10.map").write_bytes(b"halo ce map")  # (Halo CE's: by size)
    items = hcv.staged_uploads(str(out))
    assert sum(1 for item in items if hcv.h2_upload_item(item)) == 5
    with fakes.MiniVita(str(tmp_path / "vita")) as vita:
        log = []
        result = hcv.upload_files("127.0.0.1", items, vita.port, log=log.append, timeout=5)
        assert result["copied"] == 6
        manifest = hcv.read_manifest(open(vita.path("data", "project-ark", "halo2", "levels", hcv.H2_MANIFEST), "rb").read())
        assert len(manifest) == 5
        assert manifest["ux0:data/project-ark/halo2/levels/zanzibar.h2menu"][1:] == (6, "1.2.0|v1|100|en|mcc")
        assert "ux0:data/project-ark/maps/a10.map" not in manifest
        # (where everything went on the Vita: Halo 2's own folder alone)
        assert os.path.isfile(vita.path("data", "project-ark", "halo2", "maps", "zanzibar.map"))
        assert os.path.isfile(vita.path("data", "project-ark", "halo2", "maps", "sounds_en.dat"))
        assert os.path.isfile(vita.path("data", "project-ark", "halo2", "levels", "zanzibar.map"))
        assert os.path.isfile(vita.path("data", "project-ark", "halo2", "levels", "h2kit.pack"))
        assert not os.path.exists(vita.path("data", "project-ark", "maps", "zanzibar.map"))
        assert not os.path.exists(vita.path("data", "project-ark", "saves"))
        assert os.path.isfile(vita.path("data", "project-ark", "maps", "a10.map"))
        # (nothing changed: all skipped)
        result = hcv.upload_files("127.0.0.1", items, vita.port, log=log.append, timeout=5)
        assert result == {"copied": 0, "skipped": 6, "retries": 0}
        # (a newer builder: the menu file changed, its size the same; a Halo CE
        # map changed at the same size is not seen, as before)
        (levels / "zanzibar.h2menu").write_bytes(b"menu-B")
        (levels / "zanzibar.made").write_text("1.2.0|v2|100|en|mcc\n")
        (out / "maps" / "a10.map").write_bytes(b"halo ce MAP")
        items = hcv.staged_uploads(str(out))
        result = hcv.upload_files("127.0.0.1", items, vita.port, log=log.append, timeout=5)
        assert result["copied"] == 1 and result["skipped"] == 5
        assert open(vita.path("data", "project-ark", "halo2", "levels", "zanzibar.h2menu"), "rb").read() == b"menu-B"
        manifest = hcv.read_manifest(open(vita.path("data", "project-ark", "halo2", "levels", hcv.H2_MANIFEST), "rb").read())
        assert manifest["ux0:data/project-ark/halo2/levels/zanzibar.h2menu"][2] == "1.2.0|v2|100|en|mcc"
        # (no manifest on the Vita - the files put there some other way -: sent again)
        os.remove(vita.path("data", "project-ark", "halo2", "levels", hcv.H2_MANIFEST))
        result = hcv.upload_files("127.0.0.1", items, vita.port, log=log.append, timeout=5)
        assert result["copied"] == 5 and result["skipped"] == 1


def test_levels_of_an_earlier_setup_are_sent_to_halo_2s_folder(tmp_path):
    """An output folder an earlier Setup made holds its levels in
    saves/t/h2: they are sent to halo2/levels (those of halo2/levels first),
    with their builder stamps; none at all is said plainly."""
    out = tmp_path / "out"
    old = out / "saves" / "t" / "h2"
    old.mkdir(parents=True)
    (out / "maps").mkdir()
    (out / "maps" / "zanzibar.map").write_bytes(b"mcc map, old place")
    (old / "zanzibar.map").write_bytes(b"old level")
    (old / "zanzibar.h2menu").write_bytes(b"old menu")
    (old / "zanzibar.made").write_text("1.2.0|old|1|en|mcc\n")
    (old / "03a_oldmombasa.map").write_bytes(b"outskirts")
    (old / "h2kit.pack").write_bytes(b"old kit")
    new = out.joinpath(*hcv.STAGING_H2_LEVELS)
    new.mkdir(parents=True)
    (new / "h2kit.pack").write_bytes(b"new kit")
    (out / "halo2" / "maps").mkdir(parents=True)
    (out / "halo2" / "maps" / "sounds_en.dat").write_bytes(b"sounds")
    items = hcv.staged_uploads(str(out))
    levels = {item.name: item.local for item in items if item.folder == "ux0:data/project-ark/halo2/levels"}
    assert sorted(levels) == ["03a_oldmombasa.map", "h2kit.pack", "zanzibar.h2menu", "zanzibar.map"]
    assert levels["h2kit.pack"] == str(new / "h2kit.pack")
    assert hcv.h2_levels_note(items).startswith("Halo 2 levels to send: 4 files")
    with fakes.MiniVita(str(tmp_path / "vita")) as vita:
        hcv.upload_files("127.0.0.1", items, vita.port, log=lambda message: None, timeout=5)
        folder = vita.path("data", "project-ark", "halo2", "levels")
        assert open(os.path.join(folder, "03a_oldmombasa.map"), "rb").read() == b"outskirts"
        assert open(os.path.join(folder, "h2kit.pack"), "rb").read() == b"new kit"
        assert not os.path.exists(vita.path("data", "project-ark", "saves"))
        manifest = hcv.read_manifest(open(os.path.join(folder, hcv.H2_MANIFEST), "rb").read())
        assert manifest["ux0:data/project-ark/halo2/levels/zanzibar.h2menu"][2] == "1.2.0|old|1|en|mcc"
    # (Halo 2's maps and no level anywhere: said plainly)
    bare = tmp_path / "bare"
    (bare / "halo2" / "maps").mkdir(parents=True)
    (bare / "halo2" / "maps" / "sounds_en.dat").write_bytes(b"sounds")
    assert hcv.h2_levels_note(hcv.staged_uploads(str(bare))).startswith("No Halo 2 levels found to send")
    assert hcv.h2_levels_note([]) == ""


def test_halo_2_to_the_insider_app(tmp_path):
    """The insider app's target: Halo 2's files (maps, font, levels and the
    manifest) to ux0:data/project-ark-insider/halo2, Halo CE's to the stable
    app's folder as before; the stable app's folder gets none of Halo 2's."""
    hcv.set_vita_target("insider")
    assert hcv.H2_MANIFEST_FOLDER == "ux0:data/project-ark-insider/halo2/levels"
    out = tmp_path / "out"
    levels = out.joinpath(*hcv.STAGING_H2_LEVELS)
    levels.mkdir(parents=True)
    (levels / "zanzibar.map").write_bytes(b"level")
    (levels / "zanzibar.h2menu").write_bytes(b"menu")
    (levels / "zanzibar.made").write_text("1.2.0|v1|1|en|mcc\n")
    (out / "halo2" / "maps").mkdir(parents=True)
    (out / "halo2" / "maps" / "zanzibar.map").write_bytes(b"mcc map")
    (out / "halo2" / "h2_fonts").mkdir()
    (out / "halo2" / "h2_fonts" / "conduit-13").write_bytes(b"font")
    (out / "maps").mkdir()
    (out / "maps" / "a10.map").write_bytes(b"halo ce map")
    items = hcv.staged_uploads(str(out))
    folders = {item.name: item.folder for item in items}
    assert folders["a10.map"] == "ux0:data/project-ark/maps"
    assert folders["conduit-13"] == "ux0:data/project-ark-insider/halo2/h2_fonts"
    assert folders["zanzibar.h2menu"] == "ux0:data/project-ark-insider/halo2/levels"
    assert sum(1 for item in items if hcv.h2_upload_item(item)) == 3
    with fakes.MiniVita(str(tmp_path / "vita")) as vita:
        hcv.upload_files("127.0.0.1", items, vita.port, log=lambda message: None, timeout=5)
        insider = vita.path("data", "project-ark-insider", "halo2")
        assert os.path.isfile(os.path.join(insider, "levels", "zanzibar.map"))
        assert os.path.isfile(os.path.join(insider, "maps", "zanzibar.map"))
        assert os.path.isfile(os.path.join(insider, "h2_fonts", "conduit-13"))
        assert os.path.isfile(os.path.join(insider, "levels", hcv.H2_MANIFEST))
        assert not os.path.exists(vita.path("data", "project-ark", "halo2"))
        assert os.path.isfile(vita.path("data", "project-ark", "maps", "a10.map"))
    # (a PC build's copy: the stable layout always)
    assert {item.folder for item in hcv.pc_uploads(str(out))} >= {"ux0:data/project-ark/halo2/levels"}
    # (the command line's --target)
    hcv.set_vita_target("stable")
    assert hcv.staged_uploads(str(out))[0].folder.startswith("ux0:data/project-ark")
    assert hcv.vita_target() == "stable"


def test_the_game_folder_by_the_name_the_vita_has(tmp_path):
    """1.2.0's stable app keeps its files in ux0:data/project-ark and renames
    1.1.x's ux0:data/haloce-vita to it at its first start: a Vita with only
    the old folder gets the files there (renamed with it), one with the new
    (or both) in the new; the insider's go to its own either way."""
    out = tmp_path / "out"
    (out / "maps").mkdir(parents=True)
    (out / "maps" / "a10.map").write_bytes(b"halo ce map")
    levels = out.joinpath(*hcv.STAGING_H2_LEVELS)
    levels.mkdir(parents=True)
    (levels / "zanzibar.map").write_bytes(b"level")
    for layout in ("old", "new", "both"):
        with fakes.MiniVita(str(tmp_path / ("vita-" + layout))) as vita:
            if layout in ("old", "both"):
                os.makedirs(vita.path("data", "haloce-vita", "data"))
            if layout in ("new", "both"):
                os.makedirs(vita.path("data", "project-ark", "data"))
            hcv.set_vita_target("stable")
            log = []
            hcv.upload_files("127.0.0.1", hcv.staged_uploads(str(out)), vita.port, log=log.append, timeout=5)
            game = "haloce-vita" if layout == "old" else "project-ark"
            other = "project-ark" if layout == "old" else "haloce-vita"
            assert os.path.isfile(vita.path("data", game, "maps", "a10.map")), layout
            assert os.path.isfile(vita.path("data", game, "halo2", "levels", "zanzibar.map")), layout
            assert os.path.isfile(vita.path("data", game, "halo2", "levels", hcv.H2_MANIFEST)), layout
            assert not os.path.exists(vita.path("data", other, "maps")), layout
            assert any("1.1 name" in line for line in log) == (layout == "old")
            # (the insider: its Halo 2 in its own folder, Halo CE's in the stable app's by its name)
            hcv.set_vita_target("insider")
            hcv.upload_files("127.0.0.1", hcv.staged_uploads(str(out)), vita.port, log=lambda line: None, timeout=5)
            assert os.path.isfile(vita.path("data", "project-ark-insider", "halo2", "levels", "zanzibar.map")), layout
            assert os.path.isfile(vita.path("data", game, "maps", "a10.map")), layout
            hcv.set_vita_target("stable")

# SPDX-License-Identifier: GPL-3.0-only
"""Halo 2's uploads resumed by content: the manifest on the Vita (its hashes)
decides what is sent again, against a small FTP server of the tests' own
(fakes.MiniVita: no pyftpdlib needed). Setup sends MCC's files alone: the
game prepares each level as it loads."""

import os

import fakes
import halo_ce_vita_installer as hcv


def test_halo_2_files_resume_by_content(tmp_path):
    """An MCC update can change a map and keep its size: such a file passes
    a size check. Halo 2's files are resumed by the manifest on the Vita
    (halo2/maps/h2-manifest.txt, their hashes), the other files by size as
    before."""
    out = tmp_path / "out"
    (out / "maps").mkdir(parents=True)
    (out / "halo2" / "maps").mkdir(parents=True)
    (out / "halo2" / "maps" / "zanzibar.map").write_bytes(b"mcc map A")
    (out / "halo2" / "maps" / "shared.map").write_bytes(b"shared")
    (out / "halo2" / "maps" / "sounds_en.dat").write_bytes(b"sounds")
    (out / "maps" / "a10.map").write_bytes(b"halo ce map")  # (Halo CE's: by size)
    items = hcv.staged_uploads(str(out))
    assert sum(1 for item in items if hcv.h2_upload_item(item)) == 3
    manifest_path = ("data", "project-ark", "halo2", "maps", hcv.H2_MANIFEST)
    with fakes.MiniVita(str(tmp_path / "vita")) as vita:
        log = []
        result = hcv.upload_files("127.0.0.1", items, vita.port, log=log.append, timeout=5)
        assert result["copied"] == 4
        manifest = hcv.read_manifest(open(vita.path(*manifest_path), "rb").read())
        assert len(manifest) == 3
        assert manifest["ux0:data/project-ark/halo2/maps/zanzibar.map"][1:] == (9, "-")
        assert "ux0:data/project-ark/maps/a10.map" not in manifest
        # (where everything went on the Vita: Halo 2's own folder alone, no levels folder)
        assert os.path.isfile(vita.path("data", "project-ark", "halo2", "maps", "zanzibar.map"))
        assert os.path.isfile(vita.path("data", "project-ark", "halo2", "maps", "sounds_en.dat"))
        assert not os.path.exists(vita.path("data", "project-ark", "halo2", "levels"))
        assert not os.path.exists(vita.path("data", "project-ark", "maps", "zanzibar.map"))
        assert not os.path.exists(vita.path("data", "project-ark", "saves"))
        assert os.path.isfile(vita.path("data", "project-ark", "maps", "a10.map"))
        # (nothing changed: all skipped)
        result = hcv.upload_files("127.0.0.1", items, vita.port, log=log.append, timeout=5)
        assert result == {"copied": 0, "skipped": 4, "retries": 0}
        # (MCC's map changed, its size the same: sent again; a Halo CE map
        # changed at the same size is not seen, as before)
        (out / "halo2" / "maps" / "zanzibar.map").write_bytes(b"mcc map B")
        (out / "maps" / "a10.map").write_bytes(b"halo ce MAP")
        items = hcv.staged_uploads(str(out))
        result = hcv.upload_files("127.0.0.1", items, vita.port, log=log.append, timeout=5)
        assert result["copied"] == 1 and result["skipped"] == 3
        assert open(vita.path("data", "project-ark", "halo2", "maps", "zanzibar.map"), "rb").read() == b"mcc map B"
        # (no manifest on the Vita - the files put there some other way -: sent again)
        os.remove(vita.path(*manifest_path))
        result = hcv.upload_files("127.0.0.1", items, vita.port, log=log.append, timeout=5)
        assert result["copied"] == 3 and result["skipped"] == 1


def test_an_earlier_setups_levels_and_manifest(tmp_path):
    """Levels an earlier Setup made (the output folder's halo2/levels and
    saves/t/h2) are not sent. Its manifest on the Vita, in halo2/levels, is
    read when halo2/maps has none: the maps it lists are not sent again, and
    the new manifest in halo2/maps keeps their lines but not the levels'.
    The Vita's halo2/levels is left as it is."""
    out = tmp_path / "out"
    for folder in (out / "halo2" / "levels", out / "saves" / "t" / "h2"):
        folder.mkdir(parents=True)
        (folder / "zanzibar.h2menu").write_bytes(b"old menu")
        (folder / "h2kit.pack").write_bytes(b"old kit")
    (out / "halo2" / "maps").mkdir(parents=True)
    (out / "halo2" / "maps" / "zanzibar.map").write_bytes(b"mcc map")
    (out / "halo2" / "maps" / "sounds_en.dat").write_bytes(b"sounds")
    items = hcv.staged_uploads(str(out))
    assert sorted((item.folder, item.name) for item in items) == [
        ("ux0:data/project-ark/halo2/maps", "sounds_en.dat"), ("ux0:data/project-ark/halo2/maps", "zanzibar.map")]
    vita_root = tmp_path / "vita"
    old = vita_root / "data" / "project-ark" / "halo2" / "levels"
    maps = vita_root / "data" / "project-ark" / "halo2" / "maps"
    old.mkdir(parents=True)
    maps.mkdir(parents=True)
    (maps / "zanzibar.map").write_bytes(b"mcc map")
    (maps / "sounds_en.dat").write_bytes(b"sounds")
    (old / "zanzibar.h2menu").write_bytes(b"old menu")
    (old / hcv.H2_MANIFEST).write_bytes(hcv.manifest_text({
        "ux0:data/project-ark/halo2/maps/zanzibar.map": (hcv.file_sha256(str(out / "halo2" / "maps" / "zanzibar.map")),
                                                         7, "-"),
        "ux0:data/project-ark/halo2/levels/zanzibar.h2menu": ("0" * 64, 8, "1.2.0|old|1|en|mcc")}))
    with fakes.MiniVita(str(vita_root)) as vita:
        result = hcv.upload_files("127.0.0.1", items, vita.port, log=lambda message: None, timeout=5)
        assert result["copied"] == 1 and result["skipped"] == 1  # (the sounds: not in the old manifest)
        manifest = hcv.read_manifest((maps / hcv.H2_MANIFEST).read_bytes())
        assert sorted(manifest) == ["ux0:data/project-ark/halo2/maps/sounds_en.dat",
                                    "ux0:data/project-ark/halo2/maps/zanzibar.map"]
        assert sorted(os.listdir(str(old))) == [hcv.H2_MANIFEST, "zanzibar.h2menu"]
        assert not os.path.exists(vita.path("data", "project-ark", "saves"))


def test_halo_2_to_the_insider_app(tmp_path):
    """The insider app's target: Halo 2's files (maps, font and the manifest)
    to ux0:data/project-ark-insider/halo2, Halo CE's to the stable app's
    folder as before; the stable app's folder gets none of Halo 2's."""
    hcv.set_vita_target("insider")
    assert hcv.H2_MANIFEST_FOLDER == "ux0:data/project-ark-insider/halo2/maps"
    out = tmp_path / "out"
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
    assert folders["zanzibar.map"] == "ux0:data/project-ark-insider/halo2/maps"
    assert sum(1 for item in items if hcv.h2_upload_item(item)) == 1
    with fakes.MiniVita(str(tmp_path / "vita")) as vita:
        hcv.upload_files("127.0.0.1", items, vita.port, log=lambda message: None, timeout=5)
        insider = vita.path("data", "project-ark-insider", "halo2")
        assert os.path.isfile(os.path.join(insider, "maps", "zanzibar.map"))
        assert os.path.isfile(os.path.join(insider, "h2_fonts", "conduit-13"))
        assert os.path.isfile(os.path.join(insider, "maps", hcv.H2_MANIFEST))
        assert not os.path.exists(os.path.join(insider, "levels"))
        assert not os.path.exists(vita.path("data", "project-ark", "halo2"))
        assert os.path.isfile(vita.path("data", "project-ark", "maps", "a10.map"))
    # (a PC build's copy: the stable layout always)
    assert {item.folder for item in hcv.pc_uploads(str(out))} >= {"ux0:data/project-ark/halo2/maps"}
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
    (out / "halo2" / "maps").mkdir(parents=True)
    (out / "halo2" / "maps" / "zanzibar.map").write_bytes(b"mcc map")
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
            assert os.path.isfile(vita.path("data", game, "halo2", "maps", "zanzibar.map")), layout
            assert os.path.isfile(vita.path("data", game, "halo2", "maps", hcv.H2_MANIFEST)), layout
            assert not os.path.exists(vita.path("data", other, "maps")), layout
            assert any("1.1 name" in line for line in log) == (layout == "old")
            # (the insider: its Halo 2 in its own folder, Halo CE's in the stable app's by its name)
            hcv.set_vita_target("insider")
            hcv.upload_files("127.0.0.1", hcv.staged_uploads(str(out)), vita.port, log=lambda line: None, timeout=5)
            assert os.path.isfile(vita.path("data", "project-ark-insider", "halo2", "maps", "zanzibar.map")), layout
            assert os.path.isfile(vita.path("data", game, "maps", "a10.map")), layout
            hcv.set_vita_target("stable")


def test_textures_dat_goes_to_the_vita(tmp_path):
    """textures.dat, staged beside the maps, is sent to Halo 2's maps folder
    on the Vita (the game makes every level's textures from it). It used to
    be staged and then left out of the uploads, so no Vita ever got it
    (insider.5 tester report). A Vita with the maps and sounds already there
    (an insider.4 card) gets textures.dat alone; a second run sends nothing."""
    out = tmp_path / "out"
    (out / "halo2" / "maps").mkdir(parents=True)
    for name, data in (("zanzibar.map", b"mcc zanzibar"), ("shared.map", b"shared"),
                       ("sounds_en.dat", b"sounds"), ("textures.dat", b"textures")):
        (out / "halo2" / "maps" / name).write_bytes(data)
    vita = tmp_path / "vita"
    old = vita.joinpath("data", "project-ark", "halo2", "maps")
    old.mkdir(parents=True)
    for name, data in (("zanzibar.map", b"mcc zanzibar"), ("shared.map", b"shared"), ("sounds_en.dat", b"sounds")):
        (old / name).write_bytes(data)
    items = hcv.staged_uploads(str(out))
    assert [item.name for item in items if hcv.h2_upload_item(item)].count("textures.dat") == 1
    with fakes.MiniVita(str(vita)) as server:
        hcv.upload_files("127.0.0.1", items, server.port, log=lambda line: None, timeout=5)
        assert open(server.path("data", "project-ark", "halo2", "maps", "textures.dat"), "rb").read() == b"textures"
        manifest = hcv.read_manifest(open(server.path("data", "project-ark", "halo2", "maps", hcv.H2_MANIFEST),
                                          "rb").read())
        assert "ux0:data/project-ark/halo2/maps/textures.dat" in manifest
        again = hcv.upload_files("127.0.0.1", hcv.staged_uploads(str(out)), server.port, log=lambda line: None,
                                 timeout=5)
        assert again["copied"] == 0

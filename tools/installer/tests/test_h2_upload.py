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
        manifest = hcv.read_manifest(open(vita.path("data", "haloce-vita", "halo2", "levels", hcv.H2_MANIFEST), "rb").read())
        assert len(manifest) == 5
        assert manifest["ux0:data/haloce-vita/halo2/levels/zanzibar.h2menu"][1:] == (6, "1.2.0|v1|100|en|mcc")
        assert "ux0:data/haloce-vita/maps/a10.map" not in manifest
        # (where everything went on the Vita: Halo 2's own folder alone)
        assert os.path.isfile(vita.path("data", "haloce-vita", "halo2", "maps", "zanzibar.map"))
        assert os.path.isfile(vita.path("data", "haloce-vita", "halo2", "maps", "sounds_en.dat"))
        assert os.path.isfile(vita.path("data", "haloce-vita", "halo2", "levels", "zanzibar.map"))
        assert os.path.isfile(vita.path("data", "haloce-vita", "halo2", "levels", "h2kit.pack"))
        assert not os.path.exists(vita.path("data", "haloce-vita", "maps", "zanzibar.map"))
        assert not os.path.exists(vita.path("data", "haloce-vita", "saves"))
        assert os.path.isfile(vita.path("data", "haloce-vita", "maps", "a10.map"))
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
        assert open(vita.path("data", "haloce-vita", "halo2", "levels", "zanzibar.h2menu"), "rb").read() == b"menu-B"
        manifest = hcv.read_manifest(open(vita.path("data", "haloce-vita", "halo2", "levels", hcv.H2_MANIFEST), "rb").read())
        assert manifest["ux0:data/haloce-vita/halo2/levels/zanzibar.h2menu"][2] == "1.2.0|v2|100|en|mcc"
        # (no manifest on the Vita - the files put there some other way -: sent again)
        os.remove(vita.path("data", "haloce-vita", "halo2", "levels", hcv.H2_MANIFEST))
        result = hcv.upload_files("127.0.0.1", items, vita.port, log=log.append, timeout=5)
        assert result["copied"] == 5 and result["skipped"] == 1

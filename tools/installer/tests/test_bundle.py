"""The insider zip's own package (BUNDLED_PACKAGES, find_bundle): the VPK
and the PC build that come beside Setup, used only when the zip's
SHA256SUMS.txt names Setup itself with its own bytes and the package's bytes
match it; the download then starts unticked. With BUNDLED_PACKAGES off (the
public release) nothing changes from the signed download."""

import hashlib
import sys

import pytest

import halo_ce_vita_installer as hcv
from test_flow import advance, checks, complaints, fake_steam, tar_release, texts, to_game_files, wait_for_finish
from test_flow import wizard, zip_release
from test_vpk_download import make_vpk, to_destination
from test_window import root  # noqa: F401 (the fixture)

INSIDER = "1.2.0-insider.6"
VPK = "project-ark-insider-%s-vita.vpk" % INSIDER
SETUP = "halo2-helper/setup/halo_ce_vita_installer.py"


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def make_bundle(tmp_path, vpk=True, pc=False, extra=None, leave_out=()):
    """An insider zip unpacked: the VPK (and the PC build) at its root,
    Setup in halo2-helper/setup/, SHA256SUMS.txt naming them all."""
    zip_root = tmp_path / "zip"
    setup = zip_root / SETUP
    setup.parent.mkdir(parents=True, exist_ok=True)
    setup.write_bytes(b"# Setup, as packed\n")
    files = {SETUP: setup}
    if vpk:
        files[VPK] = make_vpk(zip_root / VPK, b"bundled")
    if pc:
        name = "project-ark-insider-%s%s" % (INSIDER, hcv.pc_package_suffix())
        if sys.platform == "win32":
            zip_release(zip_root / name)
        else:
            tar_release(zip_root / name)
        files[name] = zip_root / name
    for name, path in (extra or {}).items():
        files[name] = path
    (zip_root / hcv.BUNDLE_SUMS).write_text("".join(
        "%s  %s\n" % (sha(path), name) for name, path in files.items() if name not in leave_out))
    return zip_root, setup


# -- finding it

def test_the_zips_own_vpk_is_found(tmp_path):
    zip_root, setup = make_bundle(tmp_path)
    found = hcv.bundled_vpk(str(setup))
    assert found.path == str(zip_root / VPK) and found.version == INSIDER
    assert hcv.shown_version(found) == INSIDER
    assert hcv.bundle_still_matches(found)


def test_a_changed_setup_is_not_the_zips(tmp_path):
    _, setup = make_bundle(tmp_path)
    setup.write_bytes(b"# someone else's Setup\n")
    assert hcv.find_bundle(str(setup)) is None and hcv.bundled_vpk(str(setup)) is None


def test_a_list_without_setup_is_not_its_package(tmp_path):
    _, setup = make_bundle(tmp_path, leave_out=(SETUP,))
    assert hcv.bundled_vpk(str(setup)) is None


def test_a_changed_vpk_is_not_used(tmp_path):
    zip_root, setup = make_bundle(tmp_path)
    make_vpk(zip_root / VPK, b"swapped")
    assert hcv.bundled_vpk(str(setup)) is None


def test_a_vpk_the_list_does_not_name_is_not_used(tmp_path):
    zip_root, setup = make_bundle(tmp_path, leave_out=(VPK,))
    assert hcv.bundled_vpk(str(setup)) is None


def test_two_vpks_are_none(tmp_path):
    second = tmp_path / "zip" / "project-ark-insider-1.2.0-insider.5-vita.vpk"
    second.parent.mkdir(parents=True)
    make_vpk(second, b"old")
    _, setup = make_bundle(tmp_path, extra={second.name: second})
    assert hcv.bundled_vpk(str(setup)) is None


def test_names_that_leave_the_folder_are_left_out(tmp_path):
    sums = tmp_path / hcv.BUNDLE_SUMS
    sums.write_text("%s  ../evil.vpk\n%s  /abs.vpk\n%s  a/./b\n%s  C:x.vpk\n%s  good.vpk\nnot a line\n"
                    % (("a" * 64,) * 5))
    assert hcv.read_bundle_sums(str(sums)) == {"good.vpk": "a" * 64}


def test_a_setup_outside_any_zip_finds_nothing(tmp_path):
    lone = tmp_path / "Downloads" / "halo_ce_vita_installer.py"
    lone.parent.mkdir()
    lone.write_bytes(b"# Setup\n")
    make_vpk(lone.parent / VPK)  # (a well-named VPK beside it, no list)
    assert hcv.find_bundle(str(lone)) is None and hcv.bundled_vpk(str(lone)) is None


def test_the_public_release_switch_turns_it_off(tmp_path, monkeypatch):
    _, setup = make_bundle(tmp_path, pc=True)
    monkeypatch.setattr(hcv, "BUNDLED_PACKAGES", False)
    assert hcv.bundled_vpk(str(setup)) is None and hcv.bundled_pc_package(str(setup)) is None


def test_the_version_is_120():
    assert hcv.VERSION == "1.2.0" and hcv.shown_version(None) == "1.2.0"


# -- the window, the Vita

def bundle_window(root, tmp_path, monkeypatch, **options):
    zip_root, setup = make_bundle(tmp_path, **options)
    monkeypatch.setattr(hcv, "_setup_file", lambda: str(setup))
    return zip_root, wizard(root, tmp_path)


def no_questions(monkeypatch):
    from tkinter import messagebox
    asked = []
    monkeypatch.setattr(messagebox, "askyesno", lambda title, text, **options: asked.append(text) or True)
    return asked


def test_the_window_sends_the_bundled_vpk_unasked(root, tmp_path, monkeypatch):
    errors = complaints(monkeypatch)
    asked = no_questions(monkeypatch)
    uploaded = []
    monkeypatch.setattr(hcv, "upload_files", lambda host, items, *a, **k: uploaded.append(
        [(item.name, open(item.local, "rb").read() if item.name.endswith(".vpk") else None) for item in items]) or {})
    monkeypatch.setattr(hcv, "download_vpk", lambda *a, **k: pytest.fail("downloaded"))
    monkeypatch.setattr(hcv, "match_signed_vpk", lambda *a, **k: pytest.fail("compared with the release"))
    zip_root, window = bundle_window(root, tmp_path, monkeypatch)
    assert window.download_vpk_box.get() is False and window.vpk.get() == str(zip_root / VPK)
    assert any(INSIDER in text for text in texts(window))  # (the welcome page's version)
    to_destination(window, root, tmp_path, monkeypatch)
    assert any("came with this build" in text for text in texts(window))
    advance(window, root, "status", "ready")
    assert not asked
    assert "%s (came with this build, checked against its SHA256SUMS.txt)" % VPK in \
        window.summary_box.get("1.0", "end")
    window.next_button.invoke()
    wait_for_finish(window, root)
    assert not errors and window.outcome == "done", window.reason
    assert uploaded[-1] == [(VPK, (zip_root / VPK).read_bytes())]


def test_a_bundled_vpk_changed_before_it_is_sent_is_not_sent(root, tmp_path, monkeypatch):
    complaints(monkeypatch)
    no_questions(monkeypatch)
    uploaded = []
    monkeypatch.setattr(hcv, "upload_files", lambda host, items, *a, **k: uploaded.append(
        [item.name for item in items]) or {})
    zip_root, window = bundle_window(root, tmp_path, monkeypatch)
    to_destination(window, root, tmp_path, monkeypatch)
    advance(window, root, "status", "ready")
    make_vpk(zip_root / VPK, b"swapped after Setup looked")
    window.next_button.invoke()
    wait_for_finish(window, root)
    assert window.outcome == "failed" and "no longer matches" in window.reason
    assert all(not name.endswith(".vpk") for names in uploaded for name in names)


def test_without_a_bundle_the_download_is_on(root, tmp_path, monkeypatch):
    _, setup = make_bundle(tmp_path)
    monkeypatch.setattr(hcv, "_setup_file", lambda: str(setup))
    monkeypatch.setattr(hcv, "BUNDLED_PACKAGES", False)
    window = wizard(root, tmp_path)
    assert window.download_vpk_box.get() is True and window.vpk.get() == ""
    assert window.download_build.get() is True and window.package.get() == ""


def test_a_vpk_chosen_in_place_of_the_bundled_one_is_warned_about(root, tmp_path, monkeypatch):
    from tkinter import messagebox
    _, window = bundle_window(root, tmp_path, monkeypatch)
    to_destination(window, root, tmp_path, monkeypatch)
    window.vpk.set(str(make_vpk(tmp_path / "mine.vpk", b"y")))
    asked = []
    monkeypatch.setattr(messagebox, "askyesno", lambda title, text, **given: asked.append(text) or False)
    window.next_button.invoke()
    root.update()
    assert window.page == "destination" and "mine.vpk is not signature-checked" in asked[0]


# -- the window, a PC install

def test_the_window_installs_the_bundled_pc_build_and_offers_launch(root, tmp_path, monkeypatch):
    errors = complaints(monkeypatch)
    asked = no_questions(monkeypatch)
    monkeypatch.setattr(hcv, "download_pc_build", lambda *a, **k: pytest.fail("downloaded"))
    monkeypatch.setattr(hcv, "match_signed_package", lambda *a, **k: pytest.fail("compared with the release"))
    fake_steam(tmp_path, monkeypatch)
    zip_root, window = bundle_window(root, tmp_path, monkeypatch, vpk=False, pc=True)
    assert window.download_build.get() is False and window.package.get().startswith(str(zip_root))
    window.install_folder.set(str(tmp_path / "Halo CE"))
    to_game_files(window, root, "pc")
    advance(window, root, "destination")
    assert any("came with this build" in text for text in texts(window))
    advance(window, root, "status", "ready")
    assert not [text for text in asked if "not signature-checked" in text]
    assert "came with this build, checked against its SHA256SUMS.txt" in window.summary_box.get("1.0", "end")
    window.next_button.invoke()
    wait_for_finish(window, root)
    assert not errors and window.outcome == "done", window.reason
    assert "Launch Halo CE" in checks(window)
    # (checked by the zip's list, not by the release key: never the signed download's floor)
    assert hcv.read_install(str(tmp_path / "Halo CE"))["verified"] is False
    monkeypatch.setattr(hcv, "launch_pc", lambda folder: None)
    window.next_button.invoke()


# -- the command line

def test_the_command_line_sends_the_bundled_vpk(tmp_path, monkeypatch, capsys):
    zip_root, setup = make_bundle(tmp_path)
    monkeypatch.setattr(hcv, "_setup_file", lambda: str(setup))
    monkeypatch.setattr(hcv, "download_vpk", lambda *a, **k: pytest.fail("downloaded"))
    sent = []
    monkeypatch.setattr(hcv, "upload_vpk", lambda host, vpk, *a, **k: sent.append(open(vpk, "rb").read()) or VPK)
    assert hcv.main(["--out", str(tmp_path / "out"), "vpk", "192.168.1.20"]) in (0, None)
    assert sent == [(zip_root / VPK).read_bytes()]
    assert "came with this build and matches its SHA256SUMS.txt" in capsys.readouterr().out


def test_the_command_line_without_a_bundle_downloads(tmp_path, monkeypatch):
    _, setup = make_bundle(tmp_path)
    monkeypatch.setattr(hcv, "_setup_file", lambda: str(setup))
    monkeypatch.setattr(hcv, "BUNDLED_PACKAGES", False)
    asked = []

    def download(*arguments, **options):
        asked.append(True)
        raise hcv.InstallerError("(the test's: no network)")
    monkeypatch.setattr(hcv, "download_vpk", download)
    monkeypatch.setattr(hcv, "upload_vpk", lambda *a, **k: pytest.fail("sent without the download"))
    assert hcv.main(["--out", str(tmp_path / "out"), "vpk", "192.168.1.20"]) not in (0, None) and asked == [True]

#!/usr/bin/env python3
"""The Windows dedicated server's release package (port/linux/DEDICATED_SERVER.md, "On Windows"): one zip,
dist/halo-ce-vita-server-<version>-windows-x86.zip, with halo-server.exe and SDL3.dll, the Windows README-SERVER.md
(port/windows/server-package), the guide, init.txt.example and examples/ (as the Linux package has them),
start-server.bat and allow-firewall.bat, the licences and SHA256SUMS. No game data.

    python3 configure.py --portable --release --lto off --pgo off --windows-xwin DIR
    python3 tools/package_server_windows.py [--version VERSION] [--no-build]

builds build/windows/halo-server.exe with `ninja windows-server` (the clang/lld cross build with xwin's SDK,
as the game's: tools/windows_build.py) unless --no-build. The zip's bytes depend only on its inputs (fixed
order, dates and owners).
"""

import argparse
import hashlib
import re
import subprocess
import sys
import time
import zipfile
from pathlib import Path
from typing import List, Tuple

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / "build/windows"


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def version_of(given: str) -> str:
    if given:
        return given
    result = subprocess.run(["git", "-C", str(ROOT), "describe", "--tags", "--always", "--dirty"],
                            capture_output=True, text=True)
    return result.stdout.strip() or "dev"


def extras() -> List[Tuple[Path, str]]:
    """(source, path in the package) beside the program"""
    windows = ROOT / "port/windows/server-package"
    linux = ROOT / "port/linux/server-package"
    files = [
        (windows / "README-SERVER.md", "README-SERVER.md"),
        (windows / "start-server.bat", "start-server.bat"),
        (windows / "allow-firewall.bat", "allow-firewall.bat"),
        (ROOT / "port/linux/DEDICATED_SERVER.md", "DEDICATED_SERVER.md"),
        (linux / "init.txt.example", "init.txt.example"),
        (ROOT / "LICENSE", "LICENSE"),
    ]
    for example in sorted((linux / "examples").glob("*.txt")):
        files.append((example, f"examples/{example.name}"))
    # the licences of what is linked into the program
    for folder in sorted((ROOT / "port/third_party").iterdir()):
        for notice in sorted(folder.iterdir()):
            if re.match(r"(LICEN[CS]E|COPYING|COPYRIGHT)", notice.name, re.IGNORECASE) and notice.is_file():
                files.append((notice, f"licenses/{folder.name}-{notice.name.split('.')[0]}.txt"))
    sdl = sorted((BUILD / "third_party").glob("SDL3-*/LICENSE.txt"))
    if sdl:
        files.append((sdl[0], "licenses/SDL3-LICENSE.txt"))
    return files


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--version", default="")
    parser.add_argument("--no-build", action="store_true", help="package build/windows/halo-server.exe as it is")
    parser.add_argument("--dist", default=str(ROOT / "dist"))
    options = parser.parse_args()

    if not options.no_build:
        subprocess.run(["ninja", "windows-server"], cwd=ROOT, check=True)
    exe, dll = BUILD / "halo-server.exe", BUILD / "SDL3.dll"
    for needed in (exe, dll):
        if not needed.is_file():
            sys.exit(f"{needed}: not built (configure.py --windows-xwin DIR, then ninja windows-server)")
    version = version_of(options.version)
    name = f"halo-ce-vita-server-{version}-windows-x86"
    entries: List[Tuple[Path, str]] = [(exe, "halo-server.exe"), (dll, "SDL3.dll")] + extras()
    entries.sort(key=lambda entry: entry[1])
    sums = "".join(f"{sha256(source)}  {path}\n" for source, path in entries)
    dist = Path(options.dist)
    dist.mkdir(parents=True, exist_ok=True)
    archive = dist / f"{name}.zip"
    # (the commit's date, so that the same tree gives the same bytes)
    result = subprocess.run(["git", "-C", str(ROOT), "log", "-1", "--format=%ct"], capture_output=True, text=True)
    epoch = int(result.stdout.strip() or 0)
    stamp = time.gmtime(max(epoch, 315532800))[:6]
    with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as package:
        for source, path in entries + [(None, "SHA256SUMS")]:
            info = zipfile.ZipInfo(f"{name}/{path}", stamp)
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            package.writestr(info, sums.encode() if source is None else source.read_bytes())
    print(f"{archive} ({archive.stat().st_size} bytes, sha256 {sha256(archive)})")


if __name__ == "__main__":
    main()

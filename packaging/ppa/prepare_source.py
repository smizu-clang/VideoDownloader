"""Prepare a Debian quilt source tree and upstream tarball for a PPA build."""

import argparse
from datetime import datetime, timezone
from email.utils import format_datetime
from pathlib import Path
import re
import shutil
import tarfile

ROOT = Path(__file__).resolve().parents[2]
SOURCE_ITEMS = ("CMakeLists.txt", "CMakePresets.json", "README.md", "LICENSE", "src", "resources", "tests", "packaging")


def prepare(output: Path, tag: str, name: str, email: str, revision: int = 1) -> Path:
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    match = re.search(r"project\s*\(\s*VideoDownloader\s+VERSION\s+(\d+\.\d+\.\d+)\b", cmake)
    if not match:
        raise ValueError("Cannot determine the CMake project version")
    version = match.group(1)
    if tag != f"v{version}":
        raise ValueError(f"Release tag must be v{version}")
    if not name.strip() or any(c in name for c in "\r\n<>") or not re.fullmatch(r"[^\s<>@]+@[^\s<>@]+\.[^\s<>@]+", email):
        raise ValueError("Provide a maintainer name and email")
    if revision < 1:
        raise ValueError("Revision must be positive")
    output.mkdir(parents=True, exist_ok=True)
    source = output / f"videodownloader-{version}"
    orig = output / f"videodownloader_{version}.orig.tar.gz"
    if source.exists() or orig.exists():
        raise ValueError("Output already contains this source version")
    source.mkdir()
    for item in SOURCE_ITEMS:
        src, dest = ROOT / item, source / item
        if src.is_dir():
            shutil.copytree(src, dest, ignore=shutil.ignore_patterns("__pycache__", "*.pyc", ".gitkeep"))
        else:
            shutil.copy2(src, dest)
    with tarfile.open(orig, "w:gz") as archive:
        archive.add(source, arcname=source.name)

    debian = source / "debian"
    templates = ROOT / "packaging/debian"
    shutil.copytree(templates, debian)
    control = (debian / "control.in").read_text(encoding="utf-8")
    (debian / "control").write_text(control.replace("@MAINTAINER_NAME@", name).replace("@MAINTAINER_EMAIL@", email), encoding="utf-8")
    (debian / "control.in").unlink()
    (debian / "rules").chmod(0o755)
    package_version = f"{version}-1~ppa{revision}~resolute1"
    date = format_datetime(datetime.now(timezone.utc))
    (debian / "changelog").write_text(
        f"videodownloader ({package_version}) resolute; urgency=medium\n\n"
        f"  * Release {version}.\n\n -- {name} <{email}>  {date}\n", encoding="utf-8")
    return source


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--tag", required=True)
    parser.add_argument("--maintainer-name", required=True)
    parser.add_argument("--maintainer-email", required=True)
    parser.add_argument("--revision", type=int, default=1)
    args = parser.parse_args()
    try:
        print(prepare(args.output, args.tag, args.maintainer_name, args.maintainer_email, args.revision))
    except (OSError, ValueError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()

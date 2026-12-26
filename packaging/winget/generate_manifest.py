"""Generate a three-file winget manifest from a built Windows installer."""

import argparse
import hashlib
import re
from pathlib import Path

SCHEMA_VERSION = "1.12.0"
PACKAGE_ID = "smizu-clang.VideoDownloader"
REPOSITORY = "https://github.com/smizu-clang/VideoDownloader"


def generate(installer: Path, version_file: Path, tag: str, output: Path) -> Path:
    version = version_file.read_text(encoding="utf-8").strip()
    if not re.fullmatch(r"\d+\.\d+\.\d+", version):
        raise ValueError("Expected a three-part application version")
    if tag != f"v{version}":
        raise ValueError(f"Release tag must be v{version}")
    expected_name = f"VideoDownloader-{version}-win-x64.exe"
    if installer.name != expected_name or not installer.is_file():
        raise ValueError(f"Expected installer {expected_name}")
    digest = hashlib.sha256()
    with installer.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)

    destination = output / "manifests" / "s" / "smizu-clang" / "VideoDownloader" / version
    destination.mkdir(parents=True, exist_ok=True)
    common = f"PackageIdentifier: {PACKAGE_ID}\nPackageVersion: {version}\n"

    def write(suffix: str, manifest_type: str, body: str) -> None:
        schema = f"https://aka.ms/winget-manifest.{manifest_type.lower()}.{SCHEMA_VERSION}.schema.json"
        text = (f"# yaml-language-server: $schema={schema}\n" + common + body +
                f"ManifestType: {manifest_type}\nManifestVersion: {SCHEMA_VERSION}\n")
        (destination / f"{PACKAGE_ID}{suffix}.yaml").write_text(text, encoding="utf-8", newline="\n")

    write("", "version", "DefaultLocale: en-US\n")
    write(".installer", "installer",
          "InstallerType: inno\nScope: user\n"
          "Installers:\n  - Architecture: x64\n"
          f"    InstallerUrl: {REPOSITORY}/releases/download/{tag}/{expected_name}\n"
          f"    InstallerSha256: {digest.hexdigest().upper()}\n")
    write(".locale.en-US", "defaultLocale",
          "PackageLocale: en-US\nPublisher: smizu-clang\n"
          f"PublisherUrl: https://github.com/smizu-clang\nPackageName: VideoDownloader\n"
          f"PackageUrl: {REPOSITORY}\nLicense: Apache-2.0\n"
          f"LicenseUrl: {REPOSITORY}/blob/{tag}/LICENSE\n"
          "ShortDescription: Desktop video and audio downloader using yt-dlp and FFmpeg.\n")
    return destination


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--installer", type=Path, required=True)
    parser.add_argument("--version-file", type=Path, required=True)
    parser.add_argument("--tag", required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    try:
        print(generate(args.installer, args.version_file, args.tag, args.output))
    except (OSError, ValueError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()

"""Validate generated manifests against the Microsoft winget JSON schemas."""

import argparse
import json
from pathlib import Path
from urllib.request import urlopen

import jsonschema
import yaml

from generate_manifest import SCHEMA_VERSION


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest_root", type=Path)
    args = parser.parse_args()
    files = sorted(args.manifest_root.rglob("*.yaml"))
    if len(files) != 3:
        parser.error("Expected exactly three manifests")
    for path in files:
        manifest = yaml.safe_load(path.read_text(encoding="utf-8"))
        if manifest["ManifestVersion"] != SCHEMA_VERSION:
            parser.error(f"Unexpected schema version in {path}")
        kind = manifest["ManifestType"]
        if kind not in ("version", "installer", "defaultLocale"):
            parser.error(f"Unexpected manifest type in {path}")
        url = ("https://raw.githubusercontent.com/microsoft/winget-cli/master/schemas/JSON/manifests/"
               f"v{SCHEMA_VERSION}/manifest.{kind}.{SCHEMA_VERSION}.json")
        with urlopen(url, timeout=30) as response:
            schema = json.load(response)
        jsonschema.Draft7Validator(schema).validate(manifest)
        print(f"Validated {path.name}")


if __name__ == "__main__":
    main()

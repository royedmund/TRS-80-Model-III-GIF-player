#!/usr/bin/env python3
"""Import George Phillips's original GIF/CMD archive locally, without modifying it."""
import argparse
import hashlib
from pathlib import Path
import zipfile

EXPECTED_SHA256 = "a5da16be840e0bc634cb871901332b7bad32bf827358b6ae39968b2e5e4e3305"

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parent.parent / "upstream"
    digest = hashlib.sha256(args.archive.read_bytes()).hexdigest()
    if digest != EXPECTED_SHA256:
        parser.error("Archive does not match the 2016 reference SHA-256: " + digest)
    if root.exists():
        parser.error("upstream/ already exists; move it aside to preserve local changes")
    with zipfile.ZipFile(args.archive) as archive:
        if archive.testzip() is not None:
            parser.error("Archive failed CRC verification")
        for entry in archive.infolist():
            target = (root / entry.filename).resolve()
            if not target.is_relative_to(root.resolve()):
                parser.error("Unsafe archive path: " + entry.filename)
        root.mkdir()
        archive.extractall(root)
    print("Imported original GIF/CMD to", root)

if __name__ == "__main__":
    main()

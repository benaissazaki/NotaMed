#!/usr/bin/env python3
"""Gathers the notices of the third-party code inside Qt, for packaging/licenses/Qt.

    tools/qt_notices.py <folder>

<folder> holds the sources of the Qt version that CI uses (QT_VERSION in ci.yml), extracted:
qtbase, qtdeclarative and qtsvg, from https://download.qt.io/archive/qt/. Run it again when
that version changes.
"""
import json
import shutil
import sys
from pathlib import Path

OUT = Path(__file__).parent.parent / "packaging/licenses/Qt"
# The Qt modules that NotaMed ships.
MODULES = {"qtcore", "qtgui", "qtnetwork", "qtqml", "qtquick", "qtquickcontrols", "qtsvg"}


def entries(folder):
    for path in sorted(folder.rglob("qt_attribution*.json")):
        found = json.loads(path.read_text(encoding="utf-8"), strict=False)
        for entry in found if isinstance(found, list) else [found]:
            # "examples" and "tools" are not in the libraries.
            if entry["QDocModule"] in MODULES and "QtParts" not in entry:
                yield path.parent, entry


def text_of(value):
    return "\n".join(value) if isinstance(value, list) else value


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    folder = Path(sys.argv[1])
    licenses = {path.name: path for path in folder.glob("*/LICENSES/*.txt")}
    notices = ["Third-party code inside the Qt libraries, as listed in Qt's own sources."]
    for where, entry in entries(folder):
        files = entry.get("LicenseFiles") or [entry.get("LicenseFile")]
        if files == [None]:  # a common licence, in Qt's LICENSES folder
            files = [licenses[name + ".txt"] for name in entry["LicenseId"].split(" OR ")]
        notices.append("=" * 80)
        notices.append("\n".join([entry["Name"] + " " + entry.get("Version", ""),
                                  entry["License"], text_of(entry.get("Copyright", ""))]))
        notices += [(where / name).read_text(encoding="utf-8", errors="replace").strip()
                    for name in files]
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "third-party.txt").write_text("\n\n".join(notices) + "\n", encoding="utf-8")
    for name in ("LGPL-3.0-only.txt", "GPL-3.0-only.txt"):
        shutil.copyfile(licenses[name], OUT / name)


if __name__ == "__main__":
    main()

# SPDX-FileCopyrightText: 2026 algo-giti
# SPDX-License-Identifier: GPL-3.0-or-later
"""Copies docs/ into a checkout of the GitHub wiki and adapts the links.

    python3 scripts/wiki.py docs <wiki folder> <owner/repo>

Links to pages lose ".md", pictures and other files point to the main repo.
"""
import pathlib
import re
import sys

quelle, ziel, repo = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2]), sys.argv[3]
seiten = {p.name for p in quelle.glob("*.md")}
ROH = f"https://raw.githubusercontent.com/{repo}/main/"
BLOB = f"https://github.com/{repo}/blob/main/"


def umsetzen(adresse, bild):
    if not adresse or adresse.startswith("#") or re.match(r"[a-z][a-z0-9+.-]*:", adresse, re.I):
        return adresse
    datei, raute, anker = adresse.partition("#")
    if datei in seiten:
        return datei[:-3] + raute + anker
    pfad = (quelle / datei).resolve().relative_to(quelle.resolve().parent)
    if not (quelle / datei).exists():
        sys.exit(f"Broken link: {adresse}")
    return (ROH if bild else BLOB) + pfad.as_posix() + raute + anker


for alt in ziel.glob("*.md"):
    alt.unlink()
for name in sorted(seiten):
    text = (quelle / name).read_text(encoding="utf-8")
    text = re.sub(r"(!\[[^\]]*\]\()([^)\s]+)", lambda m: m[1] + umsetzen(m[2], True), text)
    text = re.sub(r"(\]\()([^)\s]+)", lambda m: m[1] + umsetzen(m[2], False), text)
    text = re.sub(r'(src=")([^"]+)', lambda m: m[1] + umsetzen(m[2], True), text)
    text = re.sub(r'(href=")([^"]+)', lambda m: m[1] + umsetzen(m[2], False), text)
    (ziel / name).write_text(text, encoding="utf-8")
print(f"{len(seiten)} pages")

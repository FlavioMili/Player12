#!/usr/bin/env python3
# Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
"""Fill the website's showcase pages with facts read from the repository.

The showcase pages on the website branch mark each fact with an attribute,
for example ``<span data-repo="clubs">440</span>``. This script replaces the
text of every marked element with the current value, so the site never
states a stale count, language list or release. The text
already in the page is the fallback: a fact that cannot be read is left as
it is.

Facts read from the source checkout:

* ``countries``, ``leagues``, ``clubs``, ``confederations``: entries in the
  built-in world (``assets/world/default.fmdb``)
* ``languages``: interface languages in ``assets/lang`` ("English, Italian
  and Turkish"); ``language-count``: how many

Facts read from GitHub when ``--repo`` is given (``GITHUB_TOKEN`` is used if
set): ``release`` (the latest release's version, such as ``1.0.0``),
``release-date`` (such as ``9 October 2026``) and ``release-url``, which sets
the ``href`` of marked links instead of their text. The ``download-*`` keys
(``download-windows``, ``download-macos``, ``download-linux``,
``download-linux-tar``, ``download-checksums``) also set an ``href``: the
direct download of that package in the latest release.
"""

from __future__ import annotations

import argparse
import html
import json
import os
import re
import sys
import urllib.request
from datetime import date
from pathlib import Path

SHOWCASE_PAGES = ("index.html", "about.html", "contribute.html", "roadmap.html", "gallery.html")

# An element marked with data-repo="key" (quoted or not, as a minifier may
# leave it) and its text, which must not contain other elements.
MARKED = re.compile(
    r"(<(?P<tag>[a-z][a-z0-9]*)\b(?P<attrs>[^>]*?\bdata-repo=[\"']?(?P<key>[a-z-]+)[\"']?[^>]*)>)"
    r"(?P<body>.*?)(?P<closing></(?P=tag)>)",
    re.S,
)
# The package of each download key, by the end of its file name.
DOWNLOADS = {
    "download-windows": "-windows-x86_64.zip",
    "download-macos": "-macos-arm64.zip",
    "download-linux": "-linux-x86_64.AppImage",
    "download-linux-tar": "-linux-x86_64.tar.gz",
    "download-checksums": "SHA256SUMS.txt",
}
HREF = re.compile(r"\bhref=([\"'])[^\"']*\1|\bhref=[^\s>]+")


def spoken_list(items: list[str]) -> str:
    if len(items) <= 2:
        return " and ".join(items)
    return ", ".join(items[:-1]) + " and " + items[-1]


def world_facts(source: Path) -> dict[str, str]:
    world = json.loads((source / "assets/world/default.fmdb").read_text(encoding="utf-8"))
    return {
        key: str(len(world.get(key, [])))
        for key in ("countries", "leagues", "clubs", "confederations")
        if isinstance(world.get(key), list) and world[key]
    }


def language_facts(source: Path) -> dict[str, str]:
    names = sorted(path.stem for path in (source / "assets/lang").glob("*.json"))
    # English is the game's first language: name it first.
    if "English" in names:
        names.remove("English")
        names.insert(0, "English")
    if not names:
        return {}
    return {"languages": spoken_list(names), "language-count": str(len(names))}



def release_facts(repo: str) -> dict[str, str]:
    request = urllib.request.Request(
        f"https://api.github.com/repos/{repo}/releases/latest",
        headers={"Accept": "application/vnd.github+json", "User-Agent": "player12-website"},
    )
    if token := os.environ.get("GITHUB_TOKEN"):
        request.add_header("Authorization", f"Bearer {token}")
    try:
        with urllib.request.urlopen(request, timeout=20) as response:
            release = json.load(response)
    except OSError as error:
        print(f"Latest release unavailable, keeping the pages' text: {error}", file=sys.stderr)
        return {}
    facts = {"release-url": release.get("html_url", "")}
    for asset in release.get("assets", []):
        for key, suffix in DOWNLOADS.items():
            if asset.get("name", "").endswith(suffix):
                facts[key] = asset.get("browser_download_url", "")
    tag = release.get("tag_name", "")
    if tag:
        facts["release"] = tag.removeprefix("v")
    published = (release.get("published_at") or "")[:10]
    if published:
        day = date.fromisoformat(published)
        facts["release-date"] = f"{day.day} {day:%B %Y}"
    return {key: value for key, value in facts.items() if value}


def fill(page: str, facts: dict[str, str]) -> tuple[str, int]:
    count = 0

    def replace(match: re.Match[str]) -> str:
        nonlocal count
        key = match["key"]
        opening, closing = match.group(1), match["closing"]
        if (key == "release-url" or key in DOWNLOADS) and key in facts:
            count += 1
            url = html.escape(facts[key])
            new_opening = HREF.sub(f'href="{url}"', opening, count=1)
            return new_opening + match["body"] + closing
        if key in facts and "<" not in match["body"]:
            count += 1
            return opening + html.escape(facts[key]) + closing
        return match.group(0)

    return MARKED.sub(replace, page), count


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--source", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--site", type=Path, required=True)
    parser.add_argument("--repo", help="owner/name on GitHub, for the latest release")
    args = parser.parse_args()

    facts = world_facts(args.source) | language_facts(args.source)
    if args.repo:
        facts |= release_facts(args.repo)

    total = 0
    for name in SHOWCASE_PAGES:
        path = args.site / name
        if not path.is_file():
            continue
        text = path.read_text(encoding="utf-8")
        updated, count = fill(text, facts)
        total += count
        if updated != text:
            path.write_text(updated, encoding="utf-8")
    shown = ", ".join(f"{key}={value}" for key, value in sorted(facts.items()))
    print(f"Filled {total} marked facts ({shown})")
    return 0


if __name__ == "__main__":
    sys.exit(main())

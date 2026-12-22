#!/usr/bin/env python3
"""Link existing site images without changing the rest of the HTML.

The default mode is a dry run. Use --apply to update image src attributes in
D:\\Gbox420\\site. TEST\\site is read-only evidence for existing local links.
"""
from __future__ import annotations

import html
import posixpath
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

from bs4 import BeautifulSoup

ROOT = Path(__file__).resolve().parent
SITE = ROOT / "site"
BACKUP = ROOT / "TEST" / "site"
IMAGE_ROOT = SITE / "images"

IMG_TAG_RE = re.compile(r"<img\b[^>]*>", re.IGNORECASE | re.DOTALL)
SRC_RE = re.compile(r"\bsrc\s*=\s*([\"'])(.*?)\1", re.IGNORECASE | re.DOTALL)
NUMBER_RE = re.compile(r"(\d+)-")
FILE_LABEL_RE = re.compile(r"\d+-(.*)-[0-9a-f]{8}\.[^.]+$")


def read_utf8(path: Path) -> str:
    # Decode bytes directly so applying a migration does not normalize CRLF.
    return path.read_bytes().decode("utf-8")


def is_remote(src: str) -> bool:
    return src.startswith(("http://", "https://"))


def images(root: Path, relative_page: str):
    soup = BeautifulSoup(read_utf8(root / relative_page), "html.parser")
    return soup.find_all("img")


def normalize_label(text: str) -> str:
    label = re.sub(r"[^a-zA-Z0-9]+", "-", text).strip("-").lower()
    return label[:60].strip("-")


def expected_label(image, page_name: str) -> str:
    alt = (image.get("alt") or "").strip()
    if alt:
        text = alt
    else:
        heading = image.find_previous(["h1", "h2", "h3", "h4", "h5", "h6"])
        text = heading.get_text(" ", strip=True) if heading else ""
    return normalize_label(text) or page_name.replace("/", "-")


def file_label(path: Path):
    match = FILE_LABEL_RE.match(path.name)
    return match.group(1) if match else None


def compact(text: str) -> str:
    return re.sub(r"[^a-z0-9]", "", text.lower())


def label_matches(path: Path, expected: str, page_name: str) -> bool:
    actual = file_label(path)
    if actual is None:
        return False
    # Compact matching also covers the mirror script's heading normalization
    # differences (for example, "c-orners" and "corners").
    return compact(actual) == compact(expected) or compact(actual) == compact(
        page_name.replace("/", "-")
    )


def backup_target(relative_page: str, src: str):
    if is_remote(src):
        return None
    target = ((SITE / relative_page).parent / src).resolve()
    try:
        target.relative_to(IMAGE_ROOT.resolve())
    except ValueError:
        return None
    return target if target.is_file() else None


def build_plan():
    changes = []
    unresolved = defaultdict(list)
    conflicts = []
    counts = Counter()

    for page in sorted(SITE.rglob("*.html")):
        relative_page = page.relative_to(SITE).as_posix()
        page_name = posixpath.splitext(relative_page)[0]
        raw = read_utf8(page)
        current = BeautifulSoup(raw, "html.parser").find_all("img")
        old = images(BACKUP, relative_page)
        tags = list(IMG_TAG_RE.finditer(raw))

        if len(current) != len(old) or len(tags) != len(current):
            conflicts.append((relative_page, "image count or raw tag mismatch"))
            continue

        folder = IMAGE_ROOT / page_name
        numbered = defaultdict(list)
        if folder.exists():
            for path in folder.iterdir():
                if path.is_file():
                    match = NUMBER_RE.match(path.name)
                    if match:
                        numbered[int(match.group(1))].append(path)

        for index, (image, old_image, tag_match) in enumerate(
            zip(current, old, tags), 1
        ):
            src = image.get("src", "")
            if not is_remote(src):
                counts["already_local"] += 1
                continue
            counts["remote"] += 1

            tag = tag_match.group(0)
            src_match = SRC_RE.search(tag)
            if not src_match or html.unescape(src_match.group(2)) != src:
                conflicts.append((relative_page, index, "raw src mismatch"))
                continue

            expected = expected_label(image, page_name)
            old_target = backup_target(relative_page, old_image.get("src", ""))
            if old_target is not None and not label_matches(
                old_target, expected, page_name
            ):
                old_target = None

            candidates = numbered.get(index, [])
            numbered_target = candidates[0] if len(candidates) == 1 else None
            if numbered_target is not None and not label_matches(
                numbered_target, expected, page_name
            ):
                numbered_target = None

            if (
                old_target is not None
                and numbered_target is not None
                and old_target != numbered_target
            ):
                conflicts.append((relative_page, index, "conflicting targets"))
                continue

            chosen = numbered_target or old_target
            if chosen is None:
                counts["unresolved"] += 1
                unresolved[relative_page].append(index)
                continue

            target_relative = chosen.relative_to(SITE).as_posix()
            new_src = posixpath.relpath(
                target_relative, posixpath.dirname(relative_page) or "."
            )
            changes.append((relative_page, index, src, new_src, chosen))
            counts["mapped"] += 1

    # A file should not be assigned to multiple image positions. This is not
    # expected for the current site, but prevents an ambiguous migration.
    targets = defaultdict(list)
    for relative_page, index, _old_src, _new_src, chosen in changes:
        targets[chosen].append((relative_page, index))
    for chosen, locations in targets.items():
        if len(locations) > 1:
            conflicts.append((chosen.name, "duplicate target", locations))

    return changes, unresolved, conflicts, counts


def apply_changes(changes):
    by_page = defaultdict(dict)
    for relative_page, index, old_src, new_src, _chosen in changes:
        by_page[relative_page][index] = (old_src, new_src)

    written = 0
    for relative_page, page_changes in sorted(by_page.items()):
        page = SITE / relative_page
        raw = read_utf8(page)
        position = 0

        def replace_tag(match):
            nonlocal position
            position += 1
            change = page_changes.get(position)
            if change is None:
                return match.group(0)
            old_src, new_src = change
            tag = match.group(0)
            src_match = SRC_RE.search(tag)
            if not src_match or html.unescape(src_match.group(2)) != old_src:
                raise RuntimeError(f"Source changed while migrating {relative_page}")
            return tag[: src_match.start(2)] + new_src + tag[src_match.end(2) :]

        updated = IMG_TAG_RE.sub(replace_tag, raw)
        if updated != raw:
            page.write_bytes(updated.encode("utf-8"))
            written += 1
    return written


def main():
    apply = "--apply" in sys.argv[1:]
    changes, unresolved, conflicts, counts = build_plan()
    print("Dry run" if not apply else "Applying migration")
    print(dict(counts))
    print(f"Verified mappings: {len(changes)}")
    print(f"Unresolved remote references: {sum(len(v) for v in unresolved.values())}")
    print(f"Conflicts: {len(conflicts)}")
    for relative_page, indices in sorted(unresolved.items()):
        print(f"  {relative_page}: {indices}")
    for conflict in conflicts:
        print(f"  CONFLICT: {conflict}")
    if conflicts:
        print("No files were changed because conflicts were found.")
        return 2
    if apply:
        written = apply_changes(changes)
        print(f"Updated {written} HTML files; no image files were copied or downloaded.")
    else:
        print("Re-run with --apply to update the HTML.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

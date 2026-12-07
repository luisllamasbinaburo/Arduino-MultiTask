"""Check relative Markdown links, fragments, SVG XML and manifest versions."""
import json
import re
from pathlib import Path
from urllib.parse import unquote
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]


def anchors(path):
    result = set()
    for heading in re.findall(r"^#{1,6}\s+(.+)$", path.read_text(encoding="utf-8"), re.M):
        result.add(re.sub(r"[^\w\- ]", "", heading.lower()).replace(" ", "-"))
    return result


checked = 0
for path in ROOT.rglob("*.md"):
    if "build" in path.relative_to(ROOT).parts:
        continue
    for target in re.findall(r"\[[^\]]*\]\(([^)]+)\)", path.read_text(encoding="utf-8")):
        if re.match(r"^[a-zA-Z]+:", target):
            continue
        file, _, fragment = unquote(target).partition("#")
        resolved = (path.parent / file).resolve() if file else path
        assert resolved.exists(), f"{path}: missing {target}"
        if fragment and resolved.suffix == ".md":
            assert fragment in anchors(resolved), f"{path}: missing anchor {target}"
        checked += 1
for svg in (ROOT / "docs/images").glob("*.svg"):
    ET.parse(svg)
properties = dict(line.split("=", 1) for line in (ROOT / "library.properties").read_text().splitlines() if "=" in line)
manifest = json.loads((ROOT / "library.json").read_text())
assert properties["version"] == manifest["version"]
assert properties["name"] == manifest["name"]
assert manifest["version"] in (ROOT / "CHANGELOG.md").read_text()
print(f"Checked {checked} local links, SVG XML and manifest versions.")

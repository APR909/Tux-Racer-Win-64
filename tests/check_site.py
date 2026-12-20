#!/usr/bin/env python3
"""Dependency-free integrity checks for the static GitHub Pages recreation."""

from html.parser import HTMLParser
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
SITE = ROOT / "site"


class PageParser(HTMLParser):
    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.ids = []
        self.local_refs = []
        self.external_scripts = []
        self.has_viewport = False

    def handle_starttag(self, tag, attrs):
        attrs = dict(attrs)
        if "id" in attrs:
            self.ids.append(attrs["id"])
        if tag == "meta" and attrs.get("name", "").lower() == "viewport":
            self.has_viewport = True
        if tag == "script" and attrs.get("src", "").startswith(("http://", "https://")):
            self.external_scripts.append(attrs["src"])
        for name in ("src", "href"):
            ref = attrs.get(name, "")
            if not ref or ref.startswith(("http://", "https://", "#", "data:", "mailto:")):
                continue
            if ref == "./":
                continue
            self.local_refs.append(ref.split("?", 1)[0].split("#", 1)[0])


def fail(message):
    print(f"FAIL: {message}", file=sys.stderr)
    raise SystemExit(1)


html_path = SITE / "index.html"
script_path = SITE / "app.js"
root_index = ROOT / "index.html"
if not html_path.is_file() or not script_path.is_file():
    fail("site/index.html or site/app.js is missing")
if not root_index.is_file() or "site/" not in root_index.read_text(encoding="utf-8"):
    fail("root Pages fallback must redirect visitors into site/")

html = html_path.read_text(encoding="utf-8")
script = script_path.read_text(encoding="utf-8")
parser = PageParser()
parser.feed(html)

duplicates = sorted({element_id for element_id in parser.ids if parser.ids.count(element_id) > 1})
if duplicates:
    fail(f"duplicate HTML ids: {', '.join(duplicates)}")
if not parser.has_viewport:
    fail("responsive viewport meta tag is missing")
if parser.external_scripts:
    fail(f"unexpected remote scripts: {', '.join(parser.external_scripts)}")

missing = sorted(ref for ref in parser.local_refs if not (SITE / ref).is_file())
if missing:
    fail(f"missing local page assets: {', '.join(missing)}")

referenced_ids = set(re.findall(r"getElementById\(['\"]([^'\"]+)", script))
missing_ids = sorted(referenced_ids - set(parser.ids))
if missing_ids:
    fail(f"JavaScript references missing HTML ids: {', '.join(missing_ids)}")

if "localhost" in script or "127.0.0.1" in script:
    fail("browser code must not depend on a local-only service")

print(f"Static site check passed: {len(parser.ids)} ids, {len(parser.local_refs)} local references.")

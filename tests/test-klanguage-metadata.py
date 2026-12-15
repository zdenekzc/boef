#!/usr/bin/env python3
"""Kontrola MIME a KDevelop metadat jazykove podpory C--."""

import json
from pathlib import Path
import xml.etree.ElementTree as ET

TOP = Path(__file__).resolve().parents[1]
KLANGUAGE = TOP / "klanguage"

metadata = json.loads((KLANGUAGE / "easysupport.json").read_text(encoding="utf-8"))
assert metadata["X-KDevelop-Languages"] == ["Cmm"]
assert metadata["X-KDevelop-SupportedMimeTypes"] == ["text/x-cmm", "text/x-easy", "text/x-c++src"]

ns = {"mime": "http://www.freedesktop.org/standards/shared-mime-info"}
root = ET.parse(KLANGUAGE / "package-x-cmm.xml").getroot()
types = {item.attrib["type"]: item for item in root.findall("mime:mime-type", ns)}
assert set(types) == {"text/x-cmm", "text/x-easy"}

cmm_globs = {item.attrib["pattern"] for item in types["text/x-cmm"].findall("mime:glob", ns)}
assert cmm_globs == {"*.cmm", "*.tt"}
assert not any(pattern.endswith(".cc") for pattern in cmm_globs), ".cc se voli az podle pravidel projektu"
assert {item.attrib["pattern"] for item in types["text/x-easy"].findall("mime:glob", ns)} == {"*.easy"}

highlighting = ET.parse(KLANGUAGE / "highlighting" / "easy.xml").getroot()
assert set(highlighting.attrib["extensions"].split(";")) == {"*.easy", "*.cmm", "*.tt"}
assert set(highlighting.attrib["mimetype"].split(";")) == {"text/x-easy", "text/x-cmm"}

run_script = (TOP / "tests" / "run-klanguage.sh").read_text(encoding="utf-8")
assert 'PROJECT_DIR=${KLANGUAGE_PROJECT_DIR:-' in run_script
assert 'SOURCE=${KLANGUAGE_SOURCE:-"$PROJECT_DIR/code.cmm"}' in run_script
assert (KLANGUAGE / "__project" / "code.cmm").is_file()

print("OK: C-- metadata, pripony .cmm/.tt a zpetna kompatibilita .easy")

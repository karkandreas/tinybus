"""Packs web/page.html into tinybus/tinybus_page.h. Run this after every change to the page."""
import gzip, pathlib
root = pathlib.Path(__file__).resolve().parent.parent
data = gzip.compress((root / "web/page.html").read_bytes(), 9, mtime=0)
(root / "tinybus/tinybus_page.h").write_text(
    "// Made by tools/pack_page.py from web/page.html (gzip). Do not edit.\n#pragma once\n#include <cstdint>\n"
    "namespace tinybus {\ninline constexpr uint8_t PAGE_GZ[] = {" + ",".join(map(str, data)) + "};\n}\n")
print(len(data), "bytes")

"""Packs web/page.html into tinybus/tinybus_page.h. Run this after every change to the page.
With --check it only tells whether the packed page is up to date (the packed bytes differ between zlib versions)."""
import gzip, pathlib, re, sys
root = pathlib.Path(__file__).resolve().parent.parent
page, header = (root / "web/page.html").read_bytes(), root / "tinybus/tinybus_page.h"
if "--check" in sys.argv:
    packed = re.search(r"\{([\d,]+)\}", header.read_text()).group(1)
    if gzip.decompress(bytes(map(int, packed.split(",")))) != page:
        sys.exit("tinybus_page.h is out of date. Run tools/pack_page.py")
    sys.exit(0)
data = gzip.compress(page, 9, mtime=0)
header.write_text(
    "// Made by tools/pack_page.py from web/page.html (gzip). Do not edit.\n#pragma once\n#include <cstdint>\n"
    "namespace tinybus {\ninline constexpr uint8_t PAGE_GZ[] = {" + ",".join(map(str, data)) + "};\n}\n")
print(len(data), "bytes")

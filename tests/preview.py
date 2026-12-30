"""Draws the screens as PNG files. Usage: python tests/preview.py <ArduinoJson/src> <output folder>   (needs g++ and Pillow)"""
import pathlib, subprocess, sys
from PIL import Image, ImageDraw, ImageFont
root = pathlib.Path(__file__).resolve().parent.parent; inc, out = sys.argv[1], pathlib.Path(sys.argv[2]); out.mkdir(parents=True, exist_ok=True)
K = 3  # drawn larger than the real screen, for print
def fonts(k): return [ImageFont.truetype(str(root / f"fonts/Roboto-{w}.ttf"), s * k) for s, w in ((84, 700), (52, 700), (20, 500), (16, 500), (68, 700))]
small, big = fonts(1), fonts(K)
with open(out / "widths.txt", "w") as f:
    for i, x in enumerate(small):
        for c in [chr(n) for n in range(33, 383)] + ["…"]:
            if c.isprintable() and not c.isspace(): f.write(f"{i} {c} {x.getlength(c)}\n")
        f.write(f"{i} SP {x.getlength(' ')}\n")
subprocess.run(["g++", "-std=c++20", "-I", inc, "-o", out / "preview", root / "tests/preview.cpp"], check=True)
text = subprocess.run([out / "preview", out / "widths.txt"], capture_output=True, text=True, check=True); print(text.stderr, end="")
rgb = lambda v: ((v >> 16) & 255, (v >> 8) & 255, v & 255)
pics = []
for part in text.stdout.split("N\n")[1:]:
    im = Image.new("RGB", (240 * K, 240 * K)); d = ImageDraw.Draw(im)
    for row in part.splitlines():
        p = row.split("\t")
        if p[0] == "T": d.text((int(p[1]) * K, int(p[2]) * K), p[5], font=big[int(p[3])], fill=rgb(int(p[4])), anchor="mm")
        if p[0] == "S": x, y, r = (int(v) * K for v in p[1:4]); d.ellipse((x - r, y - r, x + r, y + r), fill=rgb(int(p[4])))
        if p[0] == "R": x, y, w, h = (int(v) * K for v in p[1:5]); d.rectangle((x, y, x + w - 1, y + h - 1), fill=rgb(int(p[5])))
    mask = Image.new("L", (1440, 1440)); ImageDraw.Draw(mask).ellipse((4, 4, 1435, 1435), fill=255); im.putalpha(mask.resize(im.size)); pics.append(im)
for i, im in enumerate(pics): im.save(out / f"{('en', 'no', 'de', 'es')[i // 10]}{i % 10}.png")
sheet = Image.new("RGB", (10 * 250, 4 * 250), "white")
for i, im in enumerate(pics): s = im.resize((240, 240), Image.LANCZOS); sheet.paste(s, (i % 10 * 250 + 5, i // 10 * 250 + 5), s)
sheet.save(out / "all.png")

"""Makes the fixed parts of the sign editor (docs/signs.html): the back of the sign and the letters.

    pip install trimesh manifold3d shapely fonttools brotli mapbox_earcut numpy
    npm pack @fontsource-variable/overpass && tar xzf fontsource-variable-overpass-*.tgz
    python3 tools/make_sign_parts.py 0.04 package/files/overpass-latin-ext-wght-normal.woff2

The first number is GRIP. The font file adds letters such as Ł and Š.
Millimetres, face down on the print bed. The editor adds the coloured face and the text itself.
GRIP is how far the pads reach past each side of the window opening. More is tighter.
The long sides of the frames stand free of the plate, so they can bend like the loose window frames do.
0.04 was the best of 0, 0.04, 0.12 and 0.20 in a test print (Bambu X2D, PLA Matte, 27 December 2026)."""
import base64, io, json, sys
from pathlib import Path
import numpy as np, trimesh
from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont
from shapely import affinity
from shapely.geometry import Polygon, box
from shapely.ops import unary_union

GRIP = float(sys.argv[1]) if len(sys.argv) > 1 else 0.04
DOCS = Path(__file__).parent.parent / "docs"
W, H, T, INK, DEPTH, OPENING = 30.7, 23.4, 1.6, 0.6, 2.2, 13.1
CHARS = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789ÆØÅÄÖÜÉÈÊËÁÀÂÃÍÌÎÏÓÒÔÕÚÙÛÑÇÝŁŚŠŽŻŹĆČĐĘĄŃŐŰŘĚŤĎŇŮĞŞİ&-–.,'’!?¡¿/+:#()°%*=@\"·"


def rounded(w, h, r, x=0):
    return box(x - w / 2 + r, -h / 2 + r, x + w / 2 - r, h / 2 - r).buffer(r, quad_segs=16)


def extrude(p, z0, z1):
    m = trimesh.creation.extrude_polygon(p, z1 - z0, engine="earcut")
    m.apply_translation([0, 0, z0])
    return m


def hull(p0, z0, p1, z1):
    v = [[*c, z0] for c in p0.exterior.coords] + [[*c, z1] for c in p1.exterior.coords]
    return trimesh.convex.convex_hull(np.array(v))


def back():
    plate, frames, top = extrude(rounded(W, H, 1.6), INK, T), [], T + DEPTH
    for x in (-7.8, 7.8):
        outer, inner = rounded(12.56, 21.46, 2, x), rounded(10.56, 19.46, 1, x)
        solids = [extrude(outer, T - .2, top - .6), hull(outer, top - .6, outer.buffer(-.35), top)]
        for s in (-1, 1):
            edge, tip = x + s * 6.28, x + s * (OPENING / 2 + GRIP)
            pad = Polygon([(x + s * 5.9, -3), (edge, -3), (tip, -1.2), (tip, 1.2), (edge, 3), (x + s * 5.9, 3)])
            slim = Polygon([(x + (a - x) * .9, b) for a, b in pad.exterior.coords])
            solids += [extrude(pad, T - .2, top - .75), hull(pad, top - .8, slim, top - .05)]
            # The gap under the long side lets it bend
            plate = trimesh.boolean.difference([plate, extrude(box(min(x + s * 4.9, x + s * 7), -8, max(x + s * 4.9, x + s * 7), 8), .8, T)], engine="manifold")
        frame = trimesh.boolean.difference([trimesh.boolean.union(solids, engine="manifold"), extrude(inner, T - 1, top + 1), extrude(box(-30, -8, 30, 8), T - 1, T)], engine="manifold")
        frames.append(frame)
    nail = trimesh.creation.box([10, 1.2, 1])  # room for a fingernail behind the lower edge
    nail.apply_translation([0, -H / 2 + .45, T - .3])
    return trimesh.boolean.difference([trimesh.boolean.union([plate, *frames], engine="manifold"), nail], engine="manifold")


def outlines(pen):
    out, cur = [], []
    for op, a in pen.value:
        if op == "moveTo": cur = [a[0]]
        elif op == "lineTo": cur.append(a[0])
        elif op == "qCurveTo":
            for i in range(len(a) - 1):
                p0, p1 = np.array(cur[-1]), np.array(a[i])
                p2 = np.array(a[-1]) if i == len(a) - 2 else (np.array(a[i]) + np.array(a[i + 1])) / 2
                cur += [tuple((1 - t) ** 2 * p0 + 2 * t * (1 - t) * p1 + t * t * p2) for t in np.linspace(0, 1, 7)[1:]]
        elif op == "curveTo":
            p0, p1, p2, p3 = (np.array(p) for p in (cur[-1], *a))
            cur += [tuple((1 - t) ** 3 * p0 + 3 * t * (1 - t) ** 2 * p1 + 3 * t * t * (1 - t) * p2 + t ** 3 * p3) for t in np.linspace(0, 1, 9)[1:]]
        elif op in ("closePath", "endPath"): out.append(cur)
    return out


def glyphs(path):
    font = TTFont(path)
    font = instantiateVariableFont(font, {"wght": 900})
    font.flavor = None
    buf = io.BytesIO(); font.save(buf); buf.seek(0); font = TTFont(buf)
    shapes, names, em, out = font.getGlyphSet(), font.getBestCmap(), font["head"].unitsPerEm, {}
    for c in dict.fromkeys(CHARS + " "):
        name = names.get(ord(c))
        if not name: continue
        pen = DecomposingRecordingPen(shapes); shapes[name].draw(pen)
        area = lambda r: sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(r, r[1:] + r[:1]))
        rings = outlines(pen); shape = Polygon()
        if rings:
            sign = np.sign(area(max(rings, key=lambda r: abs(area(r)))))
            shape = unary_union([Polygon(r).buffer(0) for r in rings if np.sign(area(r)) == sign])
            holes = [Polygon(r).buffer(0) for r in rings if np.sign(area(r)) != sign]
            if holes: shape = shape.difference(unary_union(holes))
            shape = shape.simplify(em * .0008)
        polys = [] if shape.is_empty else [shape] if shape.geom_type == "Polygon" else list(shape.geoms)
        # Neighbours must never touch, so every letter gets a little air on both sides
        width, left = font["hmtx"][name][0], 0
        if polys:
            left = max(0, em * .012 - shape.bounds[0]); width = max(width + left, shape.bounds[2] + left + em * .012)
        ring = lambda r: [int(round(v / em * 10000)) for x, y in list(r.coords)[:-1] for v in (x + left, y)]
        out[c] = [round(width / em * 10000), [[ring(p.exterior), *[ring(i) for i in p.interiors]] for p in polys]]
    return out


b = back()
assert b.is_watertight and len(b.split()) == 1
b64 = lambda a: base64.b64encode(a.tobytes()).decode()
g = {}
for path in [DOCS / "lib/overpass.woff2", *sys.argv[2:]]: g = {**glyphs(path), **g}
(DOCS / "3d/signparts.js").write_text(
    "// Made by tools/make_sign_parts.py. BACK: the back of the sign, 1/1000 mm. GLYPHS: width and outlines of each letter, 1/10000 of the text size\n"
    f"export const GRIP={GRIP};\nexport const BACK={json.dumps([b64(np.round(b.vertices * 1000).astype('<i2')), b64(b.faces.astype('<u2'))])};\n"
    f"export const GLYPHS={json.dumps(g, ensure_ascii=False, separators=(',', ':'))};\n")
print("grip", GRIP, "back", len(b.vertices), "points,", round(b.volume * 1.24e-3, 2), "g; letters", len(g), "missing", [c for c in CHARS if c not in g])

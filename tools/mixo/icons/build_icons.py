#!/usr/bin/env python3
"""Turn icons.txt into icon fonts that share the codes in iconcodes.h.

Fonts, because every icon in the program is drawn as text: one file change reaches toolbars, menus, dialogs, cursors
and painted views alike. Ink and accent are fonts of their own, so each can be given any color. Both come in two cuts:
the normal one, with lines of one pixel at a size of 16, and the one for the big keys, with lines of one pixel at 32.

    pip install fonttools skia-pathops pillow
    python3 build_icons.py <iconcodes.h> <output directory> [contact-sheet.png]
"""
import math
import re
import sys
from pathlib import Path

import pathops
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.cu2quPen import Cu2QuPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.svgLib.path import parse_path

N, UNIT = 32, 32  # grid, font units per step
DESCENT = 4  # grid steps below the baseline
CUTS = {"": (2.0, 0.0), " Key": (1.0, 0.5)}  # line width, and the shift that puts the lines on whole pixels
LAYERS = {"ink": "", "accent": " Accent"}
FAMILY = "MixoIcon"


def wheel(cx, cy, outer, inner, n):
    step, points = math.pi / n, []
    for i in range(n):
        middle = 2 * i * step - math.pi / 2
        for angle, r in ((-0.62, inner), (-0.38, outer), (0.38, outer), (0.62, inner)):
            points.append((cx + r * math.cos(middle + angle * step), cy + r * math.sin(middle + angle * step)))
    return points


def star(cx, cy, outer, inner, n):
    return [(cx + r * math.cos(a), cy + r * math.sin(a)) for i in range(2 * n)
            for r, a in [(inner if i % 2 else outer, i * math.pi / n - math.pi / 2)]]


def expand(spec):
    """Replace the shapes by SVG path commands."""
    def shape(match):
        op, v = match[1], [float(x) for x in re.split(r"[ ,]+", match[2].strip())]
        if op == "O":
            x, y, r = v
            return f"M{x - r} {y}A{r} {r} 0 1 1 {x + r} {y}A{r} {r} 0 1 1 {x - r} {y}Z"
        if op == "R":
            x0, y0, x1, y1 = v
            return f"M{x0} {y0}H{x1}V{y1}H{x0}Z"
        points = (wheel if op == "G" else star)(*v[:4], int(v[4]))
        return "M" + "L".join(f"{x:.3f} {y:.3f}" for x, y in points) + "Z"
    return re.sub(r"([OGRY])([^A-Za-z]+)", shape, spec)


def draw(spec, width, shift):
    """Return the outlines of the ink and of the accent, with y upwards and in font units."""
    out = {"ink": pathops.Path(), "accent": pathops.Path()}
    for op, body in re.findall(r"([iIaAde]):([^:]*)(?= [iIaAde]:|$)", spec):
        path = pathops.Path()
        parse_path(expand(body.strip()), path.getPen())
        if op in "iade":
            lines = {"dash_array": [3.0, 3.0], "dash_offset": 0.0} if op == "d" else {}
            path.stroke(width, pathops.LineCap.BUTT_CAP if op == "d" else pathops.LineCap.SQUARE_CAP,
                        pathops.LineJoin.MITER_JOIN, 4, **lines)
        path.simplify(fix_winding=True)
        layer = "accent" if op in "aA" else "ink"
        out[layer] = pathops.op(out[layer], path, pathops.PathOp.DIFFERENCE if op == "e" else pathops.PathOp.UNION)
    top = (N - DESCENT - shift) * UNIT
    for layer, path in out.items():
        placed = pathops.Path()
        path.draw(TransformPen(placed.getPen(), (UNIT, 0, 0, -UNIT, shift * UNIT, top)))
        placed.simplify(fix_winding=True, clockwise=True)
        placed.convertConicsToQuads(0.5)
        out[layer] = placed
    return out


def glyph(path):
    pen = TTGlyphPen(None)
    path.draw(Cu2QuPen(pen, 1.0))
    result = pen.glyph()
    if result.numberOfContours > 0:
        result.recalcBounds(None)
    return result


def build(icons, codes, layer, cut, out):
    # A blank for every code without a drawing too, or the layers would borrow its glyph from another font
    names = list(icons) + ([key for key in codes if key not in icons] if layer != "ink" else [])
    order, cmap, glyf, metrics = [".notdef"], {}, {".notdef": TTGlyphPen(None).glyph()}, {".notdef": (N * UNIT, 0)}
    for name in names:
        if codes[name] in cmap:  # several names can share one code
            continue
        order.append(name)
        cmap[codes[name]] = name
        glyf[name] = glyph(icons[name][layer]) if name in icons else TTGlyphPen(None).glyph()
        metrics[name] = (N * UNIT, getattr(glyf[name], "xMin", 0))
    fb = FontBuilder(N * UNIT, isTTF=True)
    fb.setupGlyphOrder(order)
    fb.setupCharacterMap(cmap)
    fb.setupGlyf(glyf)
    fb.setupHorizontalMetrics(metrics)
    ascent, descent = (N - DESCENT) * UNIT, -DESCENT * UNIT
    fb.setupHorizontalHeader(ascent=ascent, descent=descent)
    family = FAMILY + cut + LAYERS[layer]
    fb.setupNameTable({"familyName": family, "styleName": "Regular", "fullName": family,
                       "psName": family.replace(" ", ""), "uniqueFontIdentifier": "mixo:" + family, "version": "2.0"})
    fb.setupOS2(sTypoAscender=ascent, sTypoDescender=descent, sTypoLineGap=0, usWinAscent=ascent, usWinDescent=-descent)
    fb.setupPost()
    fb.font["head"].created = fb.font["head"].modified = 3850000000
    fb.font.recalcTimestamp = False
    fb.save(out / f"{family.replace(' ', '')}.ttf")


def sheet(names, codes, fonts, path):
    from PIL import Image, ImageDraw, ImageFont
    cols, cell = 14, 92
    image = Image.new("RGB", (cols * cell, math.ceil(len(names) / cols) * 56), "#FFFFFF")
    pen = ImageDraw.Draw(image)
    for i, name in enumerate(names):
        x, y = i % cols * cell + 8, i // cols * 56 + 8
        for cut, size, dx in (("Key", 32, 0), ("", 16, 48)):
            for layer, color in (("", "#1E1A16"), ("Accent", "#B4442C")):
                font = ImageFont.truetype(str(fonts / f"{FAMILY}{cut}{layer}.ttf"), size)
                pen.text((x + dx, y), chr(codes[name]), font=font, fill=color, anchor="la")
    image.save(path)


if __name__ == "__main__":
    header, output = Path(sys.argv[1]).read_text(), Path(sys.argv[2])
    table = {m[0]: int(m[1], 16) for m in re.findall(r"^\s+([A-Z_0-9]+)\s*=\s*(0x[0-9A-Fa-f]+)", header, re.M)}
    specs = {}
    for row in (Path(__file__).parent / "icons.txt").read_text().splitlines():
        if row.strip() and not row.startswith("#"):
            key, text = row.split(None, 1)
            if key not in table:
                sys.exit(f"{key} is not in iconcodes.h")
            specs[key] = text.strip()
    output.mkdir(parents=True, exist_ok=True)
    for cut_name, (line, offset) in CUTS.items():
        drawn = {key: draw(text, line, offset) for key, text in specs.items()}
        for layer_name in LAYERS:
            build(drawn, table, layer_name, cut_name, output)
    if len(sys.argv) > 3:
        sheet(list(specs), table, output, sys.argv[3])
    print(f"{len(specs)} icons")

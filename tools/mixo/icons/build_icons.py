#!/usr/bin/env python3
"""Turn icons.txt into three icon fonts (ink, fill, accent) that share the codes in iconcodes.h.

Fonts, rather than bitmaps, because every icon in the program is already drawn as text: one file change reaches
toolbars, menus, dialogs, cursors and painted views alike. Three of them, so the ink, the fill and the accent can
each be given any colour.

    pip install fonttools pillow
    python3 build_icons.py <iconcodes.h> <output directory> [contact-sheet.png]
"""
import math
import re
import sys
from pathlib import Path

from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen

N, PX = 16, 64  # grid, font units per pixel
DESCENT_ROWS = 2  # rows below the baseline
LAYERS = {"i": "", "f": " Fill", "a": " Accent"}
FAMILY = "MixoIcon"
LETTERS = {"B": ["##.", "#.#", "##.", "#.#", "##."], "P": ["##.", "#.#", "##.", "#..", "#.."],
           "M": ["#...#", "##.##", "#.#.#", "#...#", "#...#"]}


def points(tokens):
    return [tuple(float(v) for v in t.split(",")) for t in tokens]


def line(a, b):
    (x0, y0), (x1, y1) = a, b
    n = int(max(abs(x1 - x0), abs(y1 - y0)))
    return [(math.floor(x0 + (x1 - x0) * i / n + 0.5), math.floor(y0 + (y1 - y0) * i / n + 0.5))
            for i in range(n + 1)] if n else [(int(x0), int(y0))]


def polygon(pts):
    out = set()
    for a, b in zip(pts, pts[1:] + pts[:1]):
        out.update(line(a, b))
    for y in range(N):
        xs = []
        for (x0, y0), (x1, y1) in zip(pts, pts[1:] + pts[:1]):
            if y0 != y1 and min(y0, y1) <= y < max(y0, y1):
                xs.append(x0 + (y - y0) * (x1 - x0) / (y1 - y0))
        xs.sort()
        for lo, hi in zip(xs[::2], xs[1::2]):
            out.update((x, y) for x in range(math.ceil(lo), math.floor(hi) + 1))
    return out


def pixels(op, args):
    if op == "S":
        x, y = (int(v) for v in points(args[:1])[0])
        out = set()
        for ch in args[1]:
            for row, bits in enumerate(LETTERS[ch]):
                out.update((x + i, y + row) for i, bit in enumerate(bits) if bit == "#")
            x += len(LETTERS[ch][0]) + 1
        return out
    if op in "OD":
        (cx, cy), r = points(args[:1])[0], float(args[1])
        inside = {(x, y) for x in range(N) for y in range(N) if (x - cx) ** 2 + (y - cy) ** 2 <= (r + 0.3) ** 2}
        if op == "D":
            return inside
        return {(x, y) for x, y in inside
                if any((x + dx, y + dy) not in inside for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))}
    p = points(args)
    if op == "P":
        return {(int(x), int(y)) for x, y in p}
    if op == "L":
        return {q for a, b in zip(p, p[1:]) for q in line(a, b)}
    if op == "T":
        return polygon(p)
    (x0, y0), (x1, y1) = p
    box = {(x, y) for x in range(int(x0), int(x1) + 1) for y in range(int(y0), int(y1) + 1)}
    if op == "F":
        return box
    if op == "B":
        return {(x, y) for x, y in box if x in (x0, x1) or y in (y0, y1)}
    raise ValueError(op)


def rasterise(spec):
    grid, layer, op, args = {}, "i", None, []

    def flush():
        if op:
            for x, y in pixels(op, args):
                if 0 <= x < N and 0 <= y < N:
                    grid.pop((x, y), None)
                    if layer != "e":
                        grid[x, y] = layer
    for tok in spec.split():
        if re.fullmatch(r"[ifae]:", tok):
            flush()
            layer, op, args = tok[0], None, []
        elif re.fullmatch(r"[LBFPODTS]", tok):
            flush()
            op, args = tok, []
        else:
            args.append(tok)
    flush()
    return grid


def runs(cells):
    """Merge pixels into rectangles, so touching pixels leave no seams when antialiased."""
    rows = {}
    for x, y in cells:
        rows.setdefault(y, []).append(x)
    spans = {}
    for y, xs in rows.items():
        xs.sort()
        start = prev = xs[0]
        for x in xs[1:] + [None]:
            if x is None or x != prev + 1:
                spans.setdefault((start, prev), []).append(y)
                start = x
            prev = x
    for (x0, x1), ys in spans.items():
        ys.sort()
        start = prev = ys[0]
        for y in ys[1:] + [None]:
            if y is None or y != prev + 1:
                yield x0, start, x1, prev
                start = y
            prev = y


def glyph(cells):
    pen = TTGlyphPen(None)
    for x0, y0, x1, y1 in sorted(runs(cells)):
        top, bottom = (N - DESCENT_ROWS - y0) * PX, (N - DESCENT_ROWS - y1 - 1) * PX
        left, right = x0 * PX, (x1 + 1) * PX
        for i, p in enumerate([(left, bottom), (left, top), (right, top), (right, bottom)]):
            pen.lineTo(p) if i else pen.moveTo(p)
        pen.closePath()
    return pen.glyph()


def build(icons, codes, layer, out):
    drawn = icons
    if layer != "i":  # a blank for every undrawn code too, or the layer would borrow the glyph from another font
        icons = {**{key: {} for key in codes if key not in icons}, **icons}
    order, cmap, glyf, metrics = [".notdef"], {}, {".notdef": TTGlyphPen(None).glyph()}, {".notdef": (N * PX, 0)}
    for name, grid in icons.items():
        cells = [p for p, c in grid.items() if c == layer]
        if codes[name] in cmap and name not in drawn:  # several names can share one code
            continue
        order.append(name)
        cmap[codes[name]] = name  # an empty glyph rather than none, or the system would substitute one
        glyf[name] = glyph(cells)
        metrics[name] = (N * PX, min((x for x, _ in cells), default=0) * PX)
    fb = FontBuilder(N * PX, isTTF=True)
    fb.setupGlyphOrder(order)
    fb.setupCharacterMap(cmap)
    fb.setupGlyf(glyf)
    fb.setupHorizontalMetrics(metrics)
    asc, desc = (N - DESCENT_ROWS) * PX, -DESCENT_ROWS * PX
    fb.setupHorizontalHeader(ascent=asc, descent=desc)
    family = FAMILY + LAYERS[layer]
    fb.setupNameTable({"familyName": family, "styleName": "Regular", "fullName": family,
                       "psName": family.replace(" ", ""), "uniqueFontIdentifier": "mixo:" + family, "version": "1.0"})
    fb.setupOS2(sTypoAscender=asc, sTypoDescender=desc, sTypoLineGap=0, usWinAscent=asc, usWinDescent=-desc)
    fb.setupPost()
    fb.font["head"].created = fb.font["head"].modified = 3850000000
    fb.font.recalcTimestamp = False
    fb.save(out / f"{family.replace(' ', '')}.ttf")


def sheet(icons, path, scale=3):
    from PIL import Image
    colours = {"i": (0x1E, 0x1A, 0x16), "f": (0xC9, 0xAF, 0x8C), "a": (0xB4, 0x44, 0x2C)}
    cell, cols = N * scale + 14, 19
    im = Image.new("RGB", (cols * cell, math.ceil(len(icons) / cols) * cell), (0xDC, 0xCA, 0xB2))
    for n, grid in enumerate(icons.values()):
        ox, oy = n % cols * cell + 7, n // cols * cell + 7
        for (x, y), c in grid.items():
            im.paste(colours[c], (ox + x * scale, oy + y * scale, ox + (x + 1) * scale, oy + (y + 1) * scale))
    im.save(path)


if __name__ == "__main__":
    header, output = Path(sys.argv[1]).read_text(), Path(sys.argv[2])
    table = {m[0]: int(m[1], 16) for m in re.findall(r"^\s+([A-Z_0-9]+)\s*=\s*(0x[0-9A-Fa-f]+)", header, re.M)}
    drawn = {}
    for row in (Path(__file__).parent / "icons.txt").read_text().splitlines():
        if row.strip() and not row.startswith("#"):
            key, spec = row.split(None, 1)
            if key not in table:
                sys.exit(f"{key} is not in iconcodes.h")
            drawn[key] = rasterise(spec)
    output.mkdir(parents=True, exist_ok=True)
    for key in LAYERS:
        build(drawn, table, key, output)
    if len(sys.argv) > 3:
        sheet(drawn, sys.argv[3])
    print(f"{len(drawn)} icons")

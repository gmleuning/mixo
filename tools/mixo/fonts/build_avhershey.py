#!/usr/bin/env python3
"""Build the interface font: AVHershey Duplex, with the characters it lacks.

AVHershey Duplex (Stewart C. Russell, CC0/WTFPL, https://github.com/scruss/avhershey-otf) covers only 83
characters. It has no " # % ' < > @ [ \\ ] ^ _ ` { | } ~, no accents and no typographic punctuation, so an
interface set in it falls back to another face mid-word. This script keeps every original outline untouched and
strokes in the rest with a round pen as wide as that weight's own stems.

    pip install fonttools shapely
    python3 build_avhershey.py <avhershey-otf/otf> <output directory>
"""
import math
import sys
import unicodedata
from pathlib import Path

from fontTools.fontBuilder import FontBuilder
from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import TTFont
from shapely.affinity import translate
from shapely.geometry import LineString, MultiPolygon, Point, Polygon
from shapely.geometry.polygon import orient
from shapely.ops import unary_union

FAMILY = "AVHershey Duplex"
UPM, CAP, ASCENT, DESCENT = 1000, 600, 860, -220
UNIT = CAP / 21  # Hershey capitals are 21 units tall

# source weight -> style name, OS/2 weight, stem width, side bearing
WEIGHTS = {
    "Light": ("Light", 300, 48, 100),
    "Medium": ("Regular", 400, 82, 76),
    "Heavy": ("Bold", 700, 109, 56),
}


def arc(cx, cy, rx, ry, a0, a1, steps=24):
    return [(cx + rx * math.cos(math.radians(a0 + (a1 - a0) * i / steps)),
             cy + ry * math.sin(math.radians(a0 + (a1 - a0) * i / steps))) for i in range(steps + 1)]


def ring(cx, cy, r, steps=24):
    return arc(cx, cy, r, r, 0, 360, steps)


def dot(x, y):
    return [(x, y), (x + 0.02, y)]


BRACE = [(6, 25), (4, 24.3), (3, 22.5), (3, 13), (2, 10.5), (0, 9), (2, 7.5), (3, 5), (3, -4.5), (4, -6.3), (6, -7)]
QUOTE_R = [(1.6, 21), (1.6, 18.6), (0, 15.6)]
QUOTE_L = [(0, 15.6), (0, 18), (1.6, 21)]


def shift(strokes, dx=0, dy=0):
    return [[(x + dx, y + dy) for x, y in s] for s in strokes]


def mirror(strokes):
    w = max(x for s in strokes for x, _ in s)
    return [[(w - x, y) for x, y in s] for s in strokes]


# Strokes in Hershey units: baseline 0, capitals 21, descenders -7. "*" strokes a dot (a wider pen).
STROKES = {
    '"': [[(0, 21), (0, 14.5)], [(6, 21), (6, 14.5)]],
    "'": [[(0, 21), (0, 14.5)]],
    "#": [[(7, 21), (4, 0)], [(13, 21), (10, 0)], [(1, 14), (17, 14)], [(0, 7), (16, 7)]],
    "%": [[(17, 21), (1, 0)], ring(3.6, 17.2, 3.8), ring(14.4, 3.8, 3.8)],
    "<": [[(15, 18), (0, 9.5), (15, 1)]],
    ">": [[(0, 18), (15, 9.5), (0, 1)]],
    "@": [arc(10, 9.5, 10, 11, -50, -340, 48),
          ring(9.4, 9.5, 4.2), [(13.6, 13.7), (13.6, 7.4), (14.6, 5.4), (17, 5.6), (19.2, 8.6), (19.5, 13)]],
    "[": [[(6, 25), (0, 25), (0, -7), (6, -7)]],
    "]": [[(0, 25), (6, 25), (6, -7), (0, -7)]],
    "\\": [[(0, 25), (18, -7)]],
    "^": [[(0, 13), (6.5, 21), (13, 13)]],
    "_": [[(0, -4), (17, -4)]],
    "`": [[(0, 21), (4, 16.5)]],
    "{": [BRACE],
    "}": mirror([BRACE]),
    "|": [[(0, 25), (0, -7)]],
    "~": [[(0, 8), (1.2, 10.4), (3.4, 11.6), (6, 11), (11, 8.2), (13.6, 7.6), (15.8, 8.8), (17, 11.2)]],
    "¡": [[(0, 0), (0, 13)], "*", dot(0, 19.4)],
    "¢": [arc(7, 7, 7, 7, 45, 315), [(8, 18), (8, -4)]],
    "£": [[(14, 17), (12.4, 20), (9, 21), (6, 20), (4.6, 17), (4.6, 4), (3, 1.4), (0, 0), (15, 0)], [(1, 10.5), (11, 10.5)]],
    "¥": [[(0, 21), (8, 11), (8, 0)], [(16, 21), (8, 11)], [(2, 10), (14, 10)], [(2, 5), (14, 5)]],
    "¦": [[(0, 25), (0, 13)], [(0, 5), (0, -7)]],
    "§": [[(10, 19), (8, 21), (4, 21), (2, 19), (2, 17), (4, 15), (9, 12), (11, 9.5), (10.4, 7), (8, 5.6)],
          [(1, 2), (3, 0), (7, 0), (9, 2), (9, 4), (7, 6), (2, 9), (0, 11.5), (0.6, 14), (3, 15.4)]],
    "©": [ring(10.5, 10.5, 10.5, 36), arc(10.8, 10.5, 5, 5, 45, 315)],
    "®": [ring(10.5, 10.5, 10.5, 36), [(7, 5), (7, 16), (11.6, 16), (14, 14.6), (14, 12), (11.6, 10.6), (7, 10.6)],
          [(11, 10.6), (14, 5)]],
    "™": [[(0, 21), (8, 21)], [(4, 21), (4, 11)], [(11, 11), (11, 21), (15.5, 14), (20, 21), (20, 11)]],
    "«": [[(6, 14), (0, 8), (6, 2)], [(13, 14), (7, 8), (13, 2)]],
    "»": [[(0, 14), (6, 8), (0, 2)], [(7, 14), (13, 8), (7, 2)]],
    "‹": [[(6, 14), (0, 8), (6, 2)]],
    "›": [[(0, 14), (6, 8), (0, 2)]],
    "¬": [[(0, 11), (15, 11), (15, 5)]],
    "±": [[(8, 19), (8, 6)], [(0, 12.5), (16, 12.5)], [(0, 1), (16, 1)]],
    "²": [[(0, 19), (1.6, 21), (5, 21), (6.4, 19), (5.6, 16.6), (0, 11), (7, 11)]],
    "³": [[(0, 21), (6.4, 21), (3, 17), (5.8, 16.4), (6.6, 14), (5.2, 11.6), (2, 11), (0, 12.4)]],
    "¹": [[(0, 18.6), (3, 21), (3, 11)]],
    "ª": [ring(3.2, 16.8, 3.2), [(6.6, 20), (6.6, 13.6)], [(0, 10.4), (6.8, 10.4)]],
    "º": [ring(3.4, 16.8, 3.4), [(0, 10.4), (6.8, 10.4)]],
    "µ": [[(0, 14), (0, -7)], [(0, 4), (1, 1), (3.6, 0), (6.6, 0.6), (10, 4)], [(10, 14), (10, 0)]],
    "¶": [[(11, 21), (5, 21), (1.4, 19.4), (0, 16), (1.4, 12.6), (5, 11), (6.6, 11)], [(6.6, 21), (6.6, -7)],
          [(11, 21), (11, -7)]],
    "·": ["*", dot(0, 9)],
    "•": ["**", dot(0, 9.5)],
    "¿": mirror([[(0, 5), (1, 1.6), (4, 0), (8, 0), (11, 1.6), (12, 5), (11, 8), (7, 10.4), (6, 13)]])
    + ["*", dot(6, 19.4)],
    "×": [[(0, 2.5), (14, 16.5)], [(0, 16.5), (14, 2.5)]],
    "÷": [[(0, 9.5), (16, 9.5)], "*", dot(8, 16.4), "*", dot(8, 2.6)],
    "–": [[(0, 9), (13, 9)]],
    "—": [[(0, 9), (24, 9)]],
    "−": [[(0, 9.5), (16, 9.5)]],
    "…": ["*", dot(0, 1), "*", dot(8, 1), "*", dot(16, 1)],
    "“": [QUOTE_L] + shift([QUOTE_L], 6),
    "”": [QUOTE_R] + shift([QUOTE_R], 6),
    "‚": shift([QUOTE_R], 0, -19),
    "„": shift([QUOTE_R], 0, -19) + shift([QUOTE_R], 6, -19),
    "†": [[(6, 21), (6, -7)], [(0, 14), (12, 14)]],
    "€": [arc(10, 10.5, 8, 10.5, 50, 310), [(0, 13), (12, 13)], [(0, 8), (11, 8)]],
    "≤": [[(15, 20), (0, 12), (15, 4)], [(0, 0), (15, 0)]],
    "≥": [[(0, 20), (15, 12), (0, 4)], [(0, 0), (15, 0)]],
    "≠": [[(0, 12.5), (16, 12.5)], [(0, 6), (16, 6)], [(12, 18), (4, 0.5)]],
    "∞": [ring(4.6, 9, 4.6), ring(13.8, 9, 4.6)],
    "√": [[(0, 9), (3, 11), (7, 0), (13, 24), (22, 24)]],
    "←": [[(20, 9), (0, 9)], [(7, 15), (0, 9), (7, 3)]],
    "→": [[(0, 9), (20, 9)], [(13, 15), (20, 9), (13, 3)]],
    "↑": [[(6, 0), (6, 20)], [(0, 13), (6, 20), (12, 13)]],
    "↓": [[(6, 20), (6, 0)], [(0, 7), (6, 0), (12, 7)]],
    "ı": [[(0, 14), (0, 0)]],
    "ß": [[(0, 0), (0, 16), (1.4, 19.4), (5, 21), (8.6, 19.6), (9.8, 16.6), (8, 13.6), (5.6, 12.4), (9.4, 11), (11.4, 8),
           (11.4, 4.6), (9.4, 1.2), (6, 0), (4, 0.4)]],
    "Æ": [[(0, 0), (9.6, 21), (21, 21)], [(11, 21), (11, 0), (21, 0)], [(3.4, 7), (11, 7)], [(11, 11), (18.6, 11)]],
    "æ": [ring(5, 7, 5.4), [(10.4, 14), (10.4, 0)], [(10.4, 8), (20.4, 8), (19.4, 12), (16, 14), (12.4, 13), (10.4, 9.6)],
          [(10.4, 4.6), (12.4, 1), (16, 0), (20, 2)]],
    "Œ": [arc(9.6, 10.5, 9.6, 10.5, 75, 285), [(12, 21), (22, 21)], [(12, 21), (12, 0), (22, 0)], [(12, 11), (19.6, 11)]],
    "œ": [ring(5, 7, 5.6), [(10.4, 8), (20.4, 8), (19.4, 12), (16, 14), (12.4, 13), (10.4, 9.6), (10.4, 4.6), (12.4, 1),
                             (16, 0), (20, 2)]],
    "Þ": [[(0, 21), (0, 0)], [(0, 16), (9, 16), (12.6, 14.4), (13.6, 11), (12.6, 7.6), (9, 6), (0, 6)]],
    "þ": [[(0, 21), (0, -7)], arc(5.6, 7, 5.6, 7, 0, 360)],
    "ð": [ring(6, 6.6, 6.4), [(3, 21), (8, 18.4), (11.6, 13), (12.4, 7)], [(3, 16.6), (10, 20)]],
}

# Accents, centred on x = 0, drawn from y = 0 upwards.
MARKS = {
    "\u0300": [[(-3, 4), (1.4, 0)]], "\u0301": [[(3, 4), (-1.4, 0)]],
    "\u0302": [[(-3.6, 0), (0, 3.8), (3.6, 0)]], "\u030c": [[(-3.6, 3.8), (0, 0), (3.6, 3.8)]],
    "\u0303": [[(-4.4, 0.6), (-3, 2.6), (-1, 2.4), (1, 1), (3, 0.8), (4.4, 2.8)]],
    "\u0308": ["*", dot(-3, 1.4), "*", dot(3, 1.4)], "\u0307": ["*", dot(0, 1.4)],
    "\u0304": [[(-3.8, 1.4), (3.8, 1.4)]], "\u0306": [arc(0, 3.6, 3.6, 3.4, 180, 360)],
    "\u030a": [ring(0, 2.2, 2.3)], "\u030b": [[(-0.4, 4), (-3, 0)], [(4, 4), (1.4, 0)]],
}
BELOW = {
    "\u0327": [[(0, 0), (0, -2), (1.8, -3), (1.4, -5.4), (-1.6, -5.8)]],
    "\u0328": [[(2, 0), (0.4, -2.4), (0.8, -4.8), (3.6, -5)]],
    "\u0326": [[(0.8, -2.4), (0.8, -4), (-0.8, -6.4)]],
}
SLASHED = {"Ø": ("O", [(1, -1), (17, 22)]), "ø": ("o", [(0.4, -1.4), (11.6, 15.4)]), "Ł": ("L", [(-3, 6), (7, 12)]),
           "ł": ("l", [(-3.4, 7.4), (3.4, 13)]), "Đ": ("D", [(-3, 11), (6, 11)]), "Ð": ("D", [(-3, 11), (6, 11)]),
           "đ": ("d", [(5, 17.4), (14.6, 17.4)]), "Ħ": ("H", [(-2.6, 16), (17, 16)]), "ħ": ("h", [(-3, 17.4), (6, 17.4)])}


class Builder:
    def __init__(self, source: Path, weight: str):
        self.style, self.os2, self.stem, self.bearing = WEIGHTS[weight]
        self.src = TTFont(source)
        self.glyphs = self.src.getGlyphSet()
        self.shapes, self.widths = {}, {}
        for code, name in self.src.getBestCmap().items():
            self.shapes[chr(code)] = self.outline(name)
            self.widths[chr(code)] = self.glyphs[name].width

    def outline(self, name):
        pen = DecomposingRecordingPen(self.glyphs)
        self.glyphs[name].draw(pen)
        rings, cur = [], []
        for op, args in pen.value:
            if op == "moveTo":
                cur = [args[0]]
            elif op in ("lineTo", "curveTo", "qCurveTo"):
                cur.append(args[-1])
            elif op in ("closePath", "endPath") and len(cur) > 2:
                rings.append(cur)
        shape = Polygon()
        for r in rings:  # even-odd, so counters stay open whichever way they were wound
            shape = shape.symmetric_difference(Polygon(r).buffer(0))
        return shape

    def y(self, u):
        return self.stem / 2 + u * (CAP - self.stem) / 21

    def stroke(self, strokes, x0=0.0, y0=None):
        parts, pen = [], self.stem
        for s in strokes:
            if s == "*":
                pen = max(self.stem * 1.45, 100)
                continue
            if s == "**":
                pen = 260
                continue
            pts = [(x0 + x * UNIT, self.y(y) if y0 is None else y0 + y * UNIT) for x, y in s]
            parts.append(LineString(pts).buffer(pen / 2, quad_segs=6))
            pen = self.stem
        return unary_union(parts)

    def add(self, ch, shape):
        minx, _, maxx, _ = shape.bounds
        self.shapes[ch] = translate(shape, self.bearing - minx, 0)
        self.widths[ch] = round(maxx - minx + 2 * self.bearing)

    def compose(self, ch):
        parts = unicodedata.normalize("NFD", ch)
        base, marks = parts[0], parts[1:]
        if base == "i" and any(m in MARKS for m in marks):
            base = "ı"
        if base not in self.shapes or not marks:
            return
        shape = self.shapes[base]
        minx, miny, maxx, maxy = shape.bounds
        mid, top = (minx + maxx) / 2, max(maxy, 440)
        for m in marks:
            if m in MARKS:
                # Lower-case d, l, t with a caron take an apostrophe, as in Czech
                if m == "\u030c" and ch in "ďľť":
                    shape = unary_union([shape, self.stroke([[(0, 21), (0, 16)]], maxx + self.stem)])
                else:
                    shape = unary_union([shape, self.stroke(MARKS[m], mid, top + self.stem / 2 + 34)])
            elif m in BELOW:
                x = maxx - self.stem - 2 * UNIT if m == "\u0328" else mid
                shape = unary_union([shape, self.stroke(BELOW[m], x, max(miny, 0))])
            else:
                return
        self.shapes[ch] = shape
        self.widths[ch] = max(self.widths[base], round(shape.bounds[2] + self.bearing / 2))

    def build(self, out: Path):
        for ch, strokes in STROKES.items():
            if ch not in self.shapes:
                self.add(ch, self.stroke(strokes))
        for ch, (base, line) in SLASHED.items():
            left = self.shapes[base].bounds[0] + self.stem / 2
            self.shapes[ch] = unary_union([self.shapes[base], self.stroke([line], left)])
            self.widths[ch] = self.widths[base]
        for code in [*range(0xC0, 0x180), 0x218, 0x219, 0x21A, 0x21B]:
            if chr(code) not in self.shapes:
                self.compose(chr(code))
        for a, b in {"\u00a0": " ", "\u2009": " ", "\u202f": " ", "\u2011": "-", "\u00ad": "-", "\u2010": "-",
                     "\u03bc": "µ"}.items():
            self.shapes[a], self.widths[a] = self.shapes[b], self.widths[b]
        self.widths["\u2009"] = self.widths["\u202f"] = self.widths[" "] // 2

        order, cmap, glyf, metrics = [".notdef"], {}, {".notdef": self.pen_box()}, {".notdef": (500, 60)}
        for ch in sorted(self.shapes):
            name = f"uni{ord(ch):04X}"
            order.append(name)
            cmap[ord(ch)] = name
            glyf[name], xmin = self.glyph(self.shapes[ch])
            metrics[name] = (self.widths[ch], xmin)

        fb = FontBuilder(UPM, isTTF=True)
        fb.setupGlyphOrder(order)
        fb.setupCharacterMap(cmap)
        fb.setupGlyf(glyf)
        fb.setupHorizontalMetrics(metrics)
        fb.setupHorizontalHeader(ascent=ASCENT, descent=DESCENT)
        bold = self.style == "Bold"
        names = {
            "copyright": "AVHershey Duplex by Stewart C. Russell, 2016, from Allen V. Hershey's 1967 stroke data. "
                         "Punctuation, symbols and accents added for mixo, 2026.",
            "familyName": FAMILY if self.style != "Light" else FAMILY + " Light",
            "styleName": "Bold" if bold else "Regular",
            "uniqueFontIdentifier": f"mixo:AVHersheyDuplex-{self.style}",
            "fullName": f"{FAMILY} {self.style}", "psName": f"AVHersheyDuplex-{self.style}", "version": "Version 2.000",
            "licenseDescription": "Dual-licensed CC0/WTFPL",
        }
        if self.style == "Light":
            names.update(typographicFamily=FAMILY, typographicSubfamily="Light")
        fb.setupNameTable(names)
        fb.setupOS2(sTypoAscender=ASCENT, sTypoDescender=DESCENT, sTypoLineGap=0, usWinAscent=ASCENT, usWinDescent=-DESCENT,
                    usWeightClass=self.os2, sCapHeight=CAP, sxHeight=419, fsSelection=0x20 if bold else 0x40)
        fb.setupPost(underlinePosition=-120, underlineThickness=50)
        fb.font["head"].macStyle = 1 if bold else 0
        fb.font["head"].created = fb.font["head"].modified = 3850000000  # fixed, so rebuilds are identical
        fb.font.recalcTimestamp = False
        path = out / f"AVHersheyDuplex-{self.style}.ttf"
        fb.save(path)
        print(f"{path.name}: {len(cmap)} characters")

    @staticmethod
    def glyph(shape):
        pen = TTGlyphPen(None)
        polys = shape.geoms if isinstance(shape, MultiPolygon) else [shape] if not shape.is_empty else []
        xmin = 0
        for p in polys:
            if not isinstance(p, Polygon):
                continue
            p = orient(p.simplify(0.6), sign=-1.0)
            for r in [p.exterior, *p.interiors]:
                pts = [(round(x), round(y)) for x, y in r.coords[:-1]]
                pen.moveTo(pts[0])
                for q in pts[1:]:
                    pen.lineTo(q)
                pen.closePath()
        g = pen.glyph()
        if polys:
            xmin = round(shape.bounds[0])
        return g, xmin

    def pen_box(self):
        return self.glyph(Polygon([(60, 0), (440, 0), (440, CAP), (60, CAP)]).difference(
            Polygon([(110, 50), (390, 50), (390, CAP - 50), (110, CAP - 50)])))[0]


if __name__ == "__main__":
    source, output = Path(sys.argv[1]), Path(sys.argv[2])
    output.mkdir(parents=True, exist_ok=True)
    for w in WEIGHTS:
        Builder(source / f"AVHersheyDuplex{w}.otf", w).build(output)

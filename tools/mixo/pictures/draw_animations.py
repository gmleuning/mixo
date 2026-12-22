#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Draw the four example animations of the "Audio editing" settings. Run from the root of the repository."""
import math

from PIL import Image, ImageDraw, ImageFont

W, H = 384, 216
TOP, BOTTOM, HEADER = 36, 180, 24          # the track, and the height of a clip's title
INK, PAPER, BARE = "#1E1A16", "#FBF8F1", "#EFE6D7"
GRID, LINE, SELECTION = "#E9DFCF", "#9E8664", "#F3DFA6"
OCHRE = ("#D6B45C", "#E0C277", "#3D3421")   # title, body, wave
CLAY = ("#CF8F79", "#DBA997", "#3B2A24")
CLAY_LIGHT = ("#F2CDBF", "#F8E3DA", "#3B2A24")
FONT = ImageFont.truetype("share/fonts/mixo/AVHersheyDuplex-Regular.ttf", 15)
OUT = "src/trackedit/resources/LightMode_%s.gif"


def level(t):
    """height of the example sound at t = 0…1"""
    if t < 0.24:
        return 0.13 + 0.04 * math.sin(t * 90) if (t * 100) % 12 < 9 else 0.02
    beat = abs(math.sin(t * 21)) ** 0.4
    return (0.28 + 0.3 * t) * (0.55 + 0.45 * beat) + 0.05 * math.sin(t * 260)


def scene():
    im = Image.new("RGB", (W, H), BARE)
    d = ImageDraw.Draw(im)
    d.rectangle([0, TOP, W, BOTTOM], fill=PAPER)
    for x in range(20, W, 18):
        d.line([x, 0, x, H], fill=GRID)
    d.line([0, TOP, W, TOP], fill=LINE)
    d.line([0, BOTTOM, W, BOTTOM], fill=LINE)
    return im, d


def clip(d, x0, x1, name, colors, t0=0.0, t1=1.0, selected=None):
    """a clip from x0 to x1 that shows the part t0…t1 of the sound"""
    title, body, wave = colors
    y0, y1 = TOP + 2, BOTTOM - 2
    mid, half = (y0 + HEADER + y1) // 2, (y1 - y0 - HEADER) // 2
    d.rectangle([x0, y0, x1, y1], fill=body, outline=INK)
    if selected:
        d.rectangle([max(selected[0], x0 + 1), y0 + 1, min(selected[1], x1 - 1), y1 - 1], fill=SELECTION)
    else:
        d.rectangle([x0 + 1, y0 + 1, x1 - 1, y0 + HEADER], fill=title)
    for x in range(x0 + 1, x1):
        h = max(0, int(half * level(t0 + (t1 - t0) * (x - x0) / (x1 - x0))))
        d.line([x, mid - h, x, mid + h], fill=wave)
    room = x1 - x0 - 30
    text = name
    while text and FONT.getlength(text + ("" if text == name else "..")) > room:
        text = text[:-1]
    d.text((x0 + 5, y0 + HEADER // 2 + 1), text if text == name else text + "..", font=FONT, fill=INK, anchor="lm")
    for i in range(3):
        d.rectangle([x1 - 19 + 5 * i, y0 + 12, x1 - 18 + 5 * i, y0 + 13], fill=INK)


def cursor_line(d, x):
    d.line([x, 0, x, H], fill=INK)


def beam(d, x, y=108):
    for color, w in (("#FFFFFF", 5), (INK, 1)):
        d.line([x, y - 9, x, y + 9], fill=color, width=w)
        d.line([x - 4, y - 9, x + 4, y - 9], fill=color, width=w)
        d.line([x - 4, y + 9, x + 4, y + 9], fill=color, width=w)


def save(name, frames, durations):
    frames = [f.quantize(64, dither=Image.Dither.NONE) for f in frames]
    frames[0].save(OUT % name, save_all=True, append_images=frames[1:], duration=durations, loop=0, optimize=True)


def deletion(name, ripple):
    x0, x1, a, b = 52, 332, 139, 200
    part = lambda x: (x - x0) / (x1 - x0)
    frames, durations = [], []

    steps = 18
    for i in range(steps + 1):
        x = a + (b - a) * i // steps
        im, d = scene()
        if x > a:
            d.rectangle([a, 0, x, H], fill="#F6EBC8")
        clip(d, x0, x1, "Clip", OCHRE, selected=(a, x) if x > a else None)
        if x > a:
            d.rectangle([x0 + 1, TOP + 3, a - 1, TOP + 2 + HEADER], fill=OCHRE[0])
            d.rectangle([x + 1, TOP + 3, x1 - 1, TOP + 2 + HEADER], fill=OCHRE[0])
            d.text((x0 + 5, TOP + 15), "Clip", font=FONT, fill=INK, anchor="lm")
            for k in range(3):
                d.rectangle([x1 - 19 + 5 * k, TOP + 14, x1 - 18 + 5 * k, TOP + 15], fill=INK)
        cursor_line(d, a)
        beam(d, x)
        frames.append(im)
        durations.append(700 if i in (0, steps) else 40)

    im, d = scene()
    clip(d, x0, a, "Clip", OCHRE, 0, part(a))
    shift = b - a if ripple else 0
    clip(d, b - shift, x1 - shift, "Clip", OCHRE, part(b), 1)
    cursor_line(d, a)
    beam(d, b)
    frames.append(im)
    durations.append(1800)
    save(name, frames, durations)


def paste(name, push):
    before, d = scene()
    clip(d, 34, 227, "Clip 1", CLAY)
    clip(d, 244, 349, "Clip 2", CLAY, 0.2, 0.75)
    cursor_line(d, 86)

    after, d = scene()
    cut = (86 - 34) / (227 - 34)
    clip(d, 34, 86, "Clip 1", CLAY, 0, cut)
    if push:
        clip(d, 174, 315, "Clip 1", CLAY, cut, 1)
        clip(d, 332, 437, "Clip 2", CLAY, 0.2, 0.75)
    else:
        clip(d, 174, 227, "Clip 1", CLAY, (174 - 34) / (227 - 34), 1)
        clip(d, 244, 349, "Clip 2", CLAY, 0.2, 0.75)
    clip(d, 86, 174, "Pasted", CLAY_LIGHT, 0.3, 0.7)
    cursor_line(d, 86)
    save(name, [before, after], [1200, 1800])


deletion("RippleDelete", True)
deletion("DeleteAndLeaveGap", False)
paste("PasteOverlap", False)
paste("PasteInsert", True)

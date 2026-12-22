#!/usr/bin/env python3
"""Draw the program icon, the project file icon and the Windows installer pictures.

The art is rectangles on a 16 x 16 grid, so every size stays sharp. Change MARK or the colours, then run from the
repository root:

    pip install pillow
    python3 tools/mixo/icons/build_app_icon.py
"""
import json
from pathlib import Path

from PIL import Image, ImageDraw

INK, PAPER, SAND, SEAL, CREAM = "#1E1A16", "#FFFFFF", "#C9AF8C", "#B4442C", "#EDE6DB"

# x, y, width, height, colour. A waveform on paper, crossed by a red drafting cursor, in an ink frame.
WAVE = [(2, 7, 1, 2, INK), (3, 5, 1, 6, INK), (4, 6, 1, 4, INK), (5, 3, 1, 10, INK), (6, 5, 1, 6, INK),
        (7, 7, 1, 2, INK), (9, 4, 1, 8, INK), (10, 6, 1, 4, INK), (11, 3, 1, 10, INK), (12, 5, 1, 6, INK),
        (13, 7, 1, 2, INK)]
CURSOR = [(8, 1, 1, 14, SEAL)]
MARK = [(0, 0, 16, 16, INK), (1, 1, 14, 14, PAPER), (1, 14, 14, 1, SAND), (14, 1, 1, 14, SAND)] + WAVE + CURSOR

# A sheet with a turned corner, and the same waveform.
PAGE = [(2, 0, 9, 1, INK), (2, 0, 1, 16, INK), (2, 15, 12, 1, INK), (13, 3, 1, 13, INK), (3, 1, 8, 14, PAPER),
        (11, 4, 2, 11, PAPER), (10, 0, 1, 4, INK), (10, 3, 4, 1, INK), (11, 1, 1, 1, INK), (12, 2, 1, 1, INK),
        (11, 2, 1, 1, SAND)] + [
        (4, 9, 1, 2, INK), (5, 7, 1, 6, INK), (6, 8, 1, 4, INK), (7, 6, 1, 8, INK), (9, 7, 1, 6, INK),
        (10, 8, 1, 4, INK), (11, 9, 1, 2, INK), (8, 5, 1, 10, SEAL)]


def draw(rects, size, box=None):
    """Return a size x size picture, or draw into box = (image, x, y)."""
    image, x0, y0 = box or (Image.new("RGBA", (size, size)), 0, 0)
    pen, k = ImageDraw.Draw(image), size / 16
    for x, y, w, h, colour in rects:
        pen.rectangle([x0 + round(x * k), y0 + round(y * k), x0 + round((x + w) * k) - 1, y0 + round((y + h) * k) - 1],
                      fill=colour)
    return image


def svg(rects, size=512):
    body = "".join(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{c}"/>\n' for x, y, w, h, c in rects)
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{size}" height="{size}" viewBox="0 0 16 16" '
            f'shape-rendering="crispEdges">\n{body}</svg>\n')


def save_all(rects, folder, name, sizes):
    for s in sizes:
        draw(rects, s).save(folder / f"{name}_{s}x{s}.png")
    ico = [16, 24, 32, 48, 64, 128, 256]
    draw(rects, 256).save(folder / f"{name}.ico", sizes=[(s, s) for s in ico],
                          append_images=[draw(rects, s) for s in ico[:-1]])
    draw(rects, 1024).save(folder / f"{name}.icns", append_images=[draw(rects, s) for s in (16, 32, 64, 128, 256, 512)])


def installer(path, size, mark, at):
    image = Image.new("RGB", size, PAPER)
    draw(MARK, mark, (image, *at))
    image.save(path)


def main():
    icons = Path("share/icons")
    save_all(MARK, icons / "AppIcon", "AU4_AppIcon", [16, 24, 32, 48, 64, 96, 128, 256, 512])
    save_all(PAGE, icons / "AupIcon", "AU4_AupIcon", [512])
    (icons / "AupIcon/AU4_AupIcon.svg").write_text(svg(PAGE))
    linux = Path("buildscripts/packaging/Linux+BSD")
    (linux / "mixo.svg").write_text(svg(MARK))
    (linux / "aup4.svg").write_text(svg(PAGE))

    # macOS draws the frame of the icon itself, so its picture holds the waveform and the cursor only.
    mac = icons / "AppIcon/AppIcon.icon"
    (mac / "Assets/mixo.svg").write_text(svg(WAVE + CURSOR, 1024))
    layer = {"image-name": "mixo.svg", "name": "mixo", "position": {"scale": 1, "translation-in-points": [0, 0]}}
    (mac / "icon.json").write_text(json.dumps(
        {"fill": {"solid": "srgb:1.00000,1.00000,1.00000,1.00000"},
         "groups": [{"layers": [layer], "shadow": {"kind": "none", "opacity": 0},
                     "translucency": {"enabled": False, "value": 0}}],
         "supported-platforms": {"circles": ["watchOS"], "squares": "shared"}}, indent=2) + "\n")

    wix = Path("buildscripts/packaging/Windows/Installer")
    installer(wix / "installer_banner_wix.png", (986, 116), 80, (888, 18))
    installer(wix / "installer_background_wix.png", (986, 624), 192, (64, 64))


if __name__ == "__main__":
    main()

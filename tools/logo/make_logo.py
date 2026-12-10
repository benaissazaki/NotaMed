#!/usr/bin/env python3
"""Draws a starter logo: the app's initial inside the brass 8-point zellige star, on a
Casbah-blue tile, with a bolder version for 16–32 px, and the wordmark.

    tools/logo/make_logo.py

Writes resources/images/app-mark*.svg, the window icons resources/icons/app-*.png and the
Windows icon resources/icons/app.ico (with Pillow) and the
wordmarks docs/brand/wordmark-{light,dark}.svg, all text turned into outlines with the
bundled fonts. Needs rsvg-convert (librsvg) and Inkscape. Replace the drawing in mark()
with the app's own once it has one.
"""
import argparse
import math
import os
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BLUE, BRASS, INK, LIME, PAPER = "#1D4E89", "#C9A25A", "#1B2433", "#F4F1EA", "#FFFDF8"
LATIN = ("font-variant-ligatures:none;font-feature-settings:'calt' 0, 'liga' 0;"
         "font-variation-settings:'WONK' 0, 'SOFT' 0, 'opsz' 144")


def star(cx, cy, radius):
    """8-point zellige star (two overlapping squares) of outer radius `radius`."""
    inner = radius * math.cos(math.pi / 4) / math.cos(math.pi / 8)
    points = []
    for i in range(16):
        angle = math.radians(-90 + i * 22.5)
        r = radius if i % 2 == 0 else inner
        points.append(f"{cx + r * math.cos(angle):.2f},{cy + r * math.sin(angle):.2f}")
    return "M" + " L".join(points) + " Z"


def mark(letter, small=False):
    tile = f'<rect x="16" y="16" width="480" height="480" rx="112" fill="{BLUE}"/>'
    text = (f'<text x="256" y="{338 if small else 326}" text-anchor="middle" font-family="Fraunces" '
            f'font-weight="600" font-size="{250 if small else 210}" style="{LATIN}" '
            f'fill="{BLUE if small else PAPER}">{letter}</text>')
    if small:
        # 16–32 px: a solid brass star, the letter cut out in blue.
        return tile + f'<path d="{star(256, 256, 214)}" fill="{BRASS}"/>' + text
    return (tile + f'<path d="{star(256, 256, 196)}" fill="{BRASS}"/>'
            f'<path d="{star(256, 256, 166)}" fill="{BLUE}"/>' + text)


def svg(body, width=512, height=512):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" '
            f'viewBox="0 0 {width} {height}">{body}</svg>\n')


def outlined(source: str, target: Path, env):
    """Writes `source` to `target` with its text turned into paths."""
    target.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile("w", suffix=".svg", delete=False) as draft:
        draft.write(source)
    subprocess.run(["inkscape", draft.name, "--export-text-to-path", "--export-plain-svg",
                    f"--export-filename={target}"], check=True, env=env,
                   stderr=subprocess.DEVNULL)
    os.unlink(draft.name)
    print("wrote", target.relative_to(ROOT))


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--letter", default="C")
    parser.add_argument("--name", default="Cabinet")
    parser.add_argument("--second-name", default="")
    args = parser.parse_args()

    images, icons, brand = ROOT / "resources/images", ROOT / "resources/icons", ROOT / "docs/brand"
    with tempfile.TemporaryDirectory() as tmp:
        conf = Path(tmp) / "fonts.conf"
        conf.write_text(f"""<?xml version="1.0"?><!DOCTYPE fontconfig SYSTEM "fonts.dtd">
<fontconfig><include ignore_missing="yes">/etc/fonts/fonts.conf</include>
<dir>{ROOT / 'resources/fonts'}</dir><cachedir>{tmp}/cache</cachedir></fontconfig>""")
        env = dict(os.environ, FONTCONFIG_FILE=str(conf))

        outlined(svg(mark(args.letter)), images / "app-mark.svg", env)
        outlined(svg(mark(args.letter, small=True)), images / "app-mark-small.svg", env)

        icons.mkdir(parents=True, exist_ok=True)
        for size in (16, 24, 32, 48, 64, 128, 256, 512):
            source = images / ("app-mark-small.svg" if size <= 32 else "app-mark.svg")
            target = icons / f"app-{size}.png"
            subprocess.run(["rsvg-convert", "-w", str(size), "-h", str(size), "-o", str(target),
                            str(source)], check=True)
            print("wrote", target.relative_to(ROOT))
        try:
            from PIL import Image
            ico = icons / "app.ico"
            Image.open(icons / "app-256.png").save(
                ico, sizes=[(s, s) for s in (16, 24, 32, 48, 64, 128, 256)])
            print("wrote", ico.relative_to(ROOT))
        except ImportError:
            print("Pillow not installed: resources/icons/app.ico (Windows) not written")

        for theme, background, ink in (("light", LIME, INK), ("dark", INK, PAPER)):
            second = (f'<text x="{340 + 92 * len(args.name)}" y="190" font-family="Amiri" '
                      f'font-weight="bold" font-size="120" fill="{BRASS}">{args.second_name}</text>'
                      if args.second_name else "")
            body = (f'<rect width="{460 + 92 * len(args.name) + 300}" height="320" fill="{background}"/>'
                    f'<g transform="translate(48,48) scale(0.4375)">{mark(args.letter)}</g>'
                    f'<text x="316" y="208" font-family="Fraunces" font-weight="600" '
                    f'font-size="150" style="{LATIN}" fill="{ink}">{args.name}</text>{second}')
            outlined(svg(body, 460 + 92 * len(args.name) + 300, 320),
                     brand / f"wordmark-{theme}.svg", env)


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Draws the logo: a heartbeat line that forms the N of NotaMed, on a blue tile, with a
bolder version for 16-32 px, and the wordmark.

    tools/logo/make_logo.py

Writes resources/images/app-mark*.svg, the window icons resources/icons/app-*.png, the
Windows icon resources/icons/app.ico (with Pillow) and the wordmarks
docs/brand/wordmark-{light,dark}.svg, their text turned into outlines with the bundled
fonts. Needs rsvg-convert (librsvg) and Inkscape.
"""
import argparse
import os
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BLUE, BRASS, INK, LIME, PAPER = "#1D4E89", "#C9A25A", "#1B2433", "#F4F1EA", "#FFFDF8"
LATIN = ("font-variant-ligatures:none;font-feature-settings:'calt' 0, 'liga' 0;"
         "font-variation-settings:'WONK' 0, 'SOFT' 0, 'opsz' 144")


def line(points, width, color):
    return (f'<polyline points="{points}" fill="none" stroke="{color}" stroke-width="{width}" '
            f'stroke-linecap="round" stroke-linejoin="round"/>')


def mark(small=False):
    ends, letter = (48, 60) if small else (38, 48)
    return (f'<rect x="16" y="16" width="480" height="480" rx="112" fill="{BLUE}"/>'
            + line("72,300 168,300", ends, BRASS) + line("344,212 440,212", ends, BRASS)
            + line("168,300 168,132 344,380 344,212", letter, PAPER))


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
    parser.add_argument("--name", default="NotaMed")
    parser.add_argument("--second-name", default="")
    args = parser.parse_args()

    images, icons, brand = ROOT / "resources/images", ROOT / "resources/icons", ROOT / "docs/brand"
    with tempfile.TemporaryDirectory() as tmp:
        conf = Path(tmp) / "fonts.conf"
        conf.write_text(f"""<?xml version="1.0"?><!DOCTYPE fontconfig SYSTEM "fonts.dtd">
<fontconfig><include ignore_missing="yes">/etc/fonts/fonts.conf</include>
<dir>{ROOT / 'resources/fonts'}</dir><cachedir>{tmp}/cache</cachedir></fontconfig>""")
        env = dict(os.environ, FONTCONFIG_FILE=str(conf))

        (images / "app-mark.svg").write_text(svg(mark()))
        (images / "app-mark-small.svg").write_text(svg(mark(small=True)))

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
                    f'<g transform="translate(48,48) scale(0.4375)">{mark()}</g>'
                    f'<text x="316" y="208" font-family="Fraunces" font-weight="600" '
                    f'font-size="150" style="{LATIN}" fill="{ink}">{args.name}</text>{second}')
            outlined(svg(body, 460 + 92 * len(args.name) + 300, 320),
                     brand / f"wordmark-{theme}.svg", env)


if __name__ == "__main__":
    main()

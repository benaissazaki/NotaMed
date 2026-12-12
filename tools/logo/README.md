# Logo

`make_logo.py` draws the logo in the colours of `Theme.qml`: a heartbeat line that forms the
N of NotaMed, on a blue tile.

- `resources/images/app-mark.svg` is used from 48 px up, `app-mark-small.svg` (bolder lines)
  below. `BrandMark` picks the right one.
- `resources/icons/app-{16…512}.png` and `app.ico` are the window icons, embedded in the
  executable.
- `docs/brand/wordmark-{light,dark}.svg`: the mark with the name in Fraunces, turned into
  outlines, so the files need no fonts.

It needs `rsvg-convert` (librsvg), Inkscape and Pillow:

    tools/logo/make_logo.py

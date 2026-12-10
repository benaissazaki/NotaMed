# Logo

`make_logo.py` draws a starter logo in the Casbah colours of `Theme.qml`: the app's initial
inside the brass 8-point zellige star, on a Casbah-blue tile.

- `resources/images/app-mark.svg` is used from 48 px up, `app-mark-small.svg` (solid star,
  letter cut out) below, where the detail would blur. `BrandMark` picks the right one.
- `resources/icons/app-{16…512}.png` are the window icons, embedded in the executable.
- `docs/brand/wordmark-{light,dark}.svg`: the mark with the name in Fraunces and the second
  name in brass Amiri.

All text is turned into outlines, so the files need no fonts.

    tools/logo/make_logo.py --letter N --name "Notes" --second-name "ملاحظات"

It needs `rsvg-convert` (librsvg) and Inkscape. Once the app has a real logo, replace the
drawing in `mark()` and run it again.

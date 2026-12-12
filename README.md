# Cabinet

Made from qt-desktop-template. Read ARCHITECTURE.md, then add a section with docs/adding-a-section.md.

## Requirements

Qt ≥ 6.9 (Quick, QuickControls2, Pdf, LinguistTools), CMake ≥ 3.25, Ninja, a C++20
compiler. For the logo tool: `rsvg-convert` and Inkscape. SQLiteCpp is downloaded at
configure time (pinned by hash).

## Build and test

    cmake --preset debug
    cmake --build --preset debug
    ctest --preset debug            # also: --preset debug-asan

    cmake --build --preset debug --target all_qmllint      # QML lint
    cmake --build --preset debug --target Cabinet_lupdate     # update translations/app_fr.ts

`CABINET_SCREENSHOT_DIR=/some/dir build/debug/tests/app/tst_app` saves a screenshot of every
screen.

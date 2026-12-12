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

## Windows installer

CI builds `Cabinet-Setup-<version>.exe` on every push (the `Cabinet-Setup` file of the run on
GitHub), then installs, updates and uninstalls it. On a Windows PC with Qt, MSVC and Inno Setup 6:

    cmake --preset release
    cmake --build --preset release
    cmake --install build/release --component app --prefix C:/full/path/to/cabinet/dist
    ISCC packaging/windows/installer.iss

## Releasing a version

    make version V=1.2.0        # changes CMakeLists.txt: commit it, merge into master
    git tag v1.2.0
    git push origin master v1.2.0

Once every test has passed, CI creates the GitHub release with its installer.

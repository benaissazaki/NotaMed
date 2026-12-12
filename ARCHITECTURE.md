# Architecture

A fully local desktop application (mobile possible later) in C++20 and Qt 6, storing its
data in SQLite. Nothing leaves the user's computer.

## Project structure

```
├── CMakeLists.txt  CMakePresets.json     # C++20, Qt ≥ 6.9; debug / release / debug-asan
├── cmake/                                # warnings, sanitizers, pinned dependencies
├── .github/workflows/ci.yml              # build, tests (debug, ASan), qmllint, clang-format
├── packaging/                            # linux .desktop, windows .rc (icon, version) and installer
├── resources/                            # fonts (OFL), images (star, app mark), window icons
├── src/
│   ├── app/          # executable: main.cpp only (names, icon, one copy, log, database, style, engine)
│   ├── core/         # static lib, QtCore only: domain model and business rules
│   │   ├── licensing/  # licence keys: format, signature check, machine code
│   │   ├── money/    #   typed amounts ↔ scaled integers
│   │   └── text/     #   search normalization (accents, Arabic letter variants)
│   ├── data/         # static lib, the only layer that knows SQL (SQLiteCpp)
│   │   ├── Database.* Migrator.* FileStore.* DataError.h SqlConversions.h
│   │   ├── migrations/       # NNNN_name.sql, embedded, append-only
│   │   └── repositories/     # one per entity; RepositorySupport.h helpers
│   ├── print/        # static lib, QtGui: A4 documents (PageLayout) and PDF export
│   └── Cabinet/         # QML modules, directory path == URI
│       ├── Theme/    #   Cabinet.Theme: Theme.qml singleton of design tokens
│       ├── Style/    #   Cabinet.Style: Qt Quick Controls style built on Templates
│       ├── Components/  # Cabinet.Components: generic building blocks, no C++
│       └── App/      #   Cabinet.App: AppServices, controllers, models, pages
├── tests/            # mirrors src/: core, data, print, qml (Quick Test), app (whole UI)
├── translations/     # app_fr.ts: the interface is in French only
├── tools/            # fill_translations.py, logo/, license/
└── docs/             # adding-a-section.md, brand/ wordmarks
```

## Layering

```
core  <──  data  <──  Cabinet.App (C++ models/controllers + QML)  <──  app
core  <──  print <──┘
```

- **core**: domain model and rules, QtCore only, fully unit-testable.
- **data**: persistence; SQLite types and exceptions never leave it.
- **print**: documents drawn with QPainter; knows core types, not the database or the UI.
- **Cabinet.\***: UI. QML renders and forwards intent; logic lives in the C++ controllers and
  models of `Cabinet.App`, testable without the UI.
- **app**: the thin executable.

Dependencies only point left.

## UI

- A custom Controls style on Qt Quick Templates, driven by the `Theme` singleton: colour,
  spacing, radius, type, motion, assets, brand names, currency. No hard-coded values in
  pages. Light and dark come from tokens. Style controls are added when first needed;
  unstyled ones fall back to Basic.
- The default look is **Casbah**: lime-wash surfaces, Casbah-door blue, brass accents,
  Fraunces + Amiri for display, Inter + IBM Plex Sans Arabic for text, pill buttons,
  24 px cards, one blue hero surface per screen with a faint zellige star.
- `Cabinet.Components` holds generic blocks (no C++): `MasterDetailPage` (list beside a form,
  one at a time when narrow, unsaved-changes guard), `ModalPopup`, `ConfirmDialog`,
  `FormField` with `TextInputField`/`TextAreaField`/`DateField`/`AmountField`,
  `SearchField`, `AmountText`/`CurrencyLabel`, `EmptyState`, `Card`, `StatCard`,
  `HeroSurface`, `SegmentedControl`, `NavButton`, `LinkButton`, `Icon`, `BrandMark`…
- Controllers write, list models only read. Controllers expose typed properties, an
  `errors` map (field → translated message), `modified`, and `load`/`save`/`discard`.
- Sections with a form expose `hasUnsavedChanges` and `guarded(action)`; navigate with
  `AppShell.navigate()`, which goes through the guard (so does closing the window).
- Dates are typed part by part (DD/MM/YYYY) in `DateField`; controllers convert with
  `FormDates.h`. Amounts are typed as text and parsed with `core::parseDecimal`.
- Never name a QML property `on` + capital letter: QML reads it as a signal handler.
- C++ QML singletons that need the engine are created through `create(QQmlEngine*, …)`.

## Language

- The interface is in **French only**. Strings are written in English in the code (the
  source language) and translated in `translations/app_fr.ts`: every user-visible string
  goes through `qsTr()`/`tr()`, and the `.ts` file may not keep unfinished entries
  (`tools/fill_translations.py` fills them from a JSON map). There is no language switch.
- `LanguageManager` installs the French translator and the fr_FR locale at startup. Its
  table can take more languages later; the right-to-left support below stays dormant
  until one needs it.
  The window root sets `LayoutMirroring` for the whole UI; popups live in the overlay and
  set it themselves.
- Numbers, dates and codes inside translated text are wrapped in U+2066/U+2069 isolates
  so Arabic does not reorder them.
- Printed documents choose their own language, independent of the UI's.

## Data

- SQLite through SQLiteCpp with its bundled amalgamation (same SQLite everywhere); Qt Sql
  is not used.
- Connection: `foreign_keys = ON` (checked), WAL, `synchronous = NORMAL`, busy timeout.
  One connection per thread. Statements always bind parameters.
- Primary keys are UUIDv7 text; rows carry created/updated timestamps.
- Migrations are numbered SQL files embedded in the binary, applied at startup in one
  transaction each, tracked with `PRAGMA user_version`. A database newer than the app is
  refused. Never edit a committed migration.
- Money is integer minor units (`qint64`), never floating point. Dates are ISO text,
  enforced with `CHECK (col IS date(col))`.
- Repositories normalize, validate (`ValidationError<Problem>`) and store domain types;
  SQLite errors become `DataError` (`detail::guarded`).
- User files (attachments, images) are copied into a `FileStore` next to the database,
  readable by the user only.
- Data and settings live under the technical name (`cabinet`); the display name can change
  without moving data.

## Support

- `LogFile` keeps starts, closes and every `qWarning` in `cabinet.log`, in the data folder.
- `SupportReport` (Settings → Support, and the window shown when the database cannot be
  opened) writes a text file on the desktop for the doctor to send: versions, licence,
  database, backups, printers and the end of the log. Never log what a patient's file holds,
  nor the name of a file the user chose: it would end up there.

## Licensing (optional)

- With `CABINET_ENABLE_LICENSING=ON` the app requires a licence key, checked offline: an
  Ed25519 signature (Monocypher) over a small JSON record (product, licensee, edition,
  features, dates, optional machine code), verified with the public key embedded at build
  time from `packaging/license-public.key`. `tools/license` makes keys; the private key
  never enters the repository.
- Without a valid licence the app is read-only, enforced in the database with
  `PRAGMA query_only`: no feature can forget the check, and users never lose access to
  their data. QML greys out actions with `AppServices.license.readOnly`.
- A licence about to end is announced on the home page, then on every screen in its last 7
  days. How many days before is a setting of the computer (Settings → Licence, 30 at first).
- The key is stored in the data folder (`license.key`); Settings → Licence shows the status,
  takes a key and shows the machine code (a hash of the system's machine id and the app's
  technical name).

## Printing

- `PageLayout` lays a document out once on pages of one size (A4 unless told; prescriptions
  are A5) in the device's units, so it paints the same on a printer, a PDF writer or an
  image; positions are logical and mirror for right to left.
- Text must stay copyable: Inter first in every language (Arabic falls back to Plex
  Sans Arabic), no alternate glyphs, no Amiri, no Arabic diacritics.
- `paintDocument()`, `writePdf()` and `renderPages()` take a factory that builds the
  document for a device. The app prints with `QPrinter` (Qt PrintSupport) through
  `paintDocument()`: a preview in the app, then straight to the printer chosen last, with
  no system dialog.
- The practice's letterhead lives in the database (`practice`, one row); its logo is a copy
  in the `images` file store next to it, named in that row (a backup must take both). The
  printer chosen is per computer, in `QSettings`.

## Tests

- `tests/app/tst_app` loads the real UI offscreen and fails on any QML warning; with
  `CABINET_SCREENSHOT_DIR` it saves every screen.
- `TestEnvironment` gives each app test an in-memory database with all migrations and
  isolated settings and files.
- PDFs are tested by reading their text back (`QPdfDocument`).

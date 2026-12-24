# Emmeth – Functional Stabilization (Phase 1.1 and 1.2)

Phase 1.1 is documented in sections 1–4, Phase 1.2 in sections 5–15
(section 15: completion of the bible window).

# Phase 1.1: Functional Stabilization

## 1. Inventory

### 1.1 Current State

Branch `feature/qt6-migration`, 9 commits ahead of `development`.

Build environment:
- Qt 6.10.1 (`~/Qt/6.10.1/macos`)
- CMake 4.5.2, Ninja 1.13.2
- Apple Clang 17, Xcode 26.3
- C++17, macOS ARM64

The application compiles with zero errors and zero warnings, launches natively, and correctly parses Tanach-XML (Hebrew, 270,747 chars) and SBLGNT-XML (Greek, 1,314,108 chars).

### 1.2 Source Files

| File | Lines | Status |
|------|------:|--------|
| mainwindow.cpp | 1218 | Main application: MDI architecture, navigation, save, menus |
| mainwindow.h | 331 | Header |
| texteditor.cpp | 708 | Rich text editor widget with button toolbar |
| texteditor.h | 129 | Header |
| xmlreader.cpp | 340 | Tanach-XML and SBLGNT-XML parser |
| xmlreader.h | 65 | Header |
| settingsdialog.cpp | 241 | Settings UI; only persists language selection |
| settingsdialog.h | 71 | Header |
| logindialog.cpp | 132 | Login dialog; stores MD5-hashed password in QSettings |
| logindialog.h | 57 | Header |
| aboutDialog.cpp | 129 | About dialog with Hebrew/Greek Unicode characters |
| aboutDialog.h | 31 | Header |
| jsonparser.cpp | 65 | Stub: load() reads file but does not process; write() empty |
| jsonparser.h | 39 | Header |
| bookstore.cpp | 55 | UI scaffold only; all functionality is TODO |
| bookstore.h | 35 | Header |
| library.cpp | 28 | Empty stub; class named `Libary` (typo) |
| library.h | 24 | Header |
| reference.cpp | 63 | Design spec in comments; constructor stores values in locals, not members |
| reference.h | 16 | Header |
| search.cpp | 38 | Empty constructors |
| search.h | 16 | Header |
| searchresultitem.cpp | 9 | Constructor stores values in locals, not members |
| searchresultitem.h | 14 | Header |
| sqldatabase.cpp | 8 | Empty constructor |
| sqldatabase.h | 19 | Header |
| htmlreader.cpp | 127 | NOT IN BUILD — uses `QApplication::desktop()` (removed in Qt 6) and ActiveX (Windows-only) |
| htmlreader.h | 62 | NOT IN BUILD |
| pdfreader.cpp | 56 | NOT IN BUILD — gated behind `EMMETH_ENABLE_PDF` |
| pdfreader.h | 47 | NOT IN BUILD |
| thememanager.cpp | 93 | NEW: Light/Dark/System theme support via QPalette |
| thememanager.h | 40 | Header |
| main.cpp | 30 | Application entry point, ThemeManager initialization |
| CMakeLists.txt | 140 | Qt 6 / CMake build configuration |

**Total: ~4,336 lines** across 32 source files (26 in the active build).

### 1.3 UI Menu Actions (mainwindow.ui)

#### File Menu
| Action | Shortcut | Handler | Status |
|--------|----------|---------|--------|
| Open | Ctrl+O | `on_actionOpen_triggered()` → `openFile()` | Working |
| New | Ctrl+N | `on_actionNew_triggered()` → `fileNew()` | Working |
| Save | Ctrl+S | `on_actionSave_triggered()` → `save()` | Fixed (STAB-01) |
| Save As | Ctrl+Shift+S | `on_actionSave_As_triggered()` → `saveAs()` | Fixed (STAB-01) |
| Print | Ctrl+P | `on_actionPrint_triggered()` | Empty stub |
| Quit | — | `on_actionQuit_triggered()` | Working |

#### Edit Menu
| Action | Shortcut | Handler | Status |
|--------|----------|---------|--------|
| Undo | Ctrl+Z | — | No slot connected |
| Redo | Ctrl+Y | — | No slot connected |
| Copy | Ctrl+C | `copy()` via `createMdiArea()` | Connected |
| Cut | Ctrl+X | `cut()` via `createMdiArea()` | Connected |
| Paste | Ctrl+V | `paste()` via `createMdiArea()` | Connected (stub body) |

#### Windows Menu
| Action | Shortcut | Handler | Status |
|--------|----------|---------|--------|
| Fullscreen | F11 | `on_action_Fullscreen_triggered()` | Working |
| Cascade | — | `on_action_Cascade_triggered()` | Working |
| Tile | — | `on_action_Tile_triggered()` | Working |
| Symbols | — | — | No handler |
| Scripts | — | `on_actionScripts_triggered()` | Basic UI |

#### Tools Menu
| Action | Handler | Status |
|--------|---------|--------|
| Advanced Search | — | No handler |
| Word Statistics | — | No handler |
| Word Analysis | — | No handler |
| Syntactical Analysis | — | No handler |
| Style Analysis | — | No handler |
| Semantical Analysis | — | No handler |
| Hebrew Calendar | — | No handler |
| Gematria calculator | — | No handler |
| Timelines | — | No handler |
| Maps | — | No handler |
| 3D Models | — | No handler |
| Videos | — | No handler |
| Graphics | — | No handler |

#### Extras Menu
| Action | Handler | Status |
|--------|---------|--------|
| Login | `on_actionLogin_triggered()` → `loginDialogShow()` | Fixed (was crash from uninitialized pointers) |
| About Book | `on_actionAbout_Book_triggered()` → `bookInfo()` | Partially working |
| Library | — | No handler |
| Bookshop | — | No handler |
| Plugins | — | No handler |
| Settings | `on_action_Settings_triggered()` → `settings()` | Opens but limited |

#### Help Menu
| Action | Handler | Status |
|--------|---------|--------|
| Content | — | No handler |
| Index | — | No handler |
| Contextual Help (F1) | — | No handler |
| About | `on_actionAbout_triggered()` → `about()` | Working |

#### Toolbar
Open, New, Save, Print, Copy, Cut, Paste, Undo, Redo, ZoomIn, ZoomOut, ZoomOriginal — all connected to corresponding actions above.

### 1.4 Programmatically Added Menus

| Menu | Actions | Status |
|------|---------|--------|
| Library > Bibles | WLC, SBLGNT | Connected via lambdas to `defaultBook()` |
| Library > Bibles > Language submenus | English, Hebrew, German, Greek, French, Spanish, Arabic | Empty submenus |
| Theme | Light, Dark, System | Connected to `ThemeManager` |

### 1.5 Signal-Slot Connections

#### MainWindow
| Signal | Slot | Syntax | Status |
|--------|------|--------|--------|
| `cmbBook::currentIndexChanged` | `bookNameChanged()` | Pointer-to-member | Working |
| `cmbChapter::currentIndexChanged` | `on_action_cmbChapter_triggered()` | Pointer-to-member | Working |
| `cmbVerse::currentIndexChanged` | `on_action_cmbVerse_triggered()` | Pointer-to-member | Working |
| `textEdit::customContextMenuRequested` | `showContextMenu()` | Pointer-to-member | Fixed |
| `ui->actionCut::triggered` | `cut()` | Pointer-to-member | Fixed |
| `ui->actionCopy::triggered` | `copy()` | Pointer-to-member | Fixed |
| `ui->actionPaste::triggered` | `paste()` | Pointer-to-member | Fixed |
| `wlc::triggered` | `defaultBook("wlc")` | Lambda | Working |
| `sblgnt::triggered` | `defaultBook("sblgnt")` | Lambda | Working |
| `shortcutCopy (Ctrl+Ü)` | `copy()` | String-based SIGNAL/SLOT | Removed (non-standard shortcut) |

#### TextEditor
| Signal | Slot | Status |
|--------|------|--------|
| `textEdit::currentCharFormatChanged` | `currentCharFormatChanged()` | Working |
| `textEdit::cursorPositionChanged` | `cursorPositionChanged()` | Working |
| `textEdit::document()::modificationChanged` | `setWindowModified()` | Working |
| `btnNewFile::clicked` | `newFile()` | Working |
| `btnOpenFile::clicked` | `openFile()` | Working |
| `btnSaveFile::clicked` | `saveFile()` | Working |
| `btnSaveAsFile::clicked` | `saveAs()` | Fixed |
| `btnUndo::clicked` | `undo()` | Working |
| `btnRedo::clicked` | `redo()` | Working |
| `btnCopy::clicked` | `copy()` | Working |
| `btnCut::clicked` | `cut()` | Working |
| `btnPaste::clicked` | `paste()` | Working |
| `btnBold::clicked` | `textBold()` | Working |
| `btnItalic::clicked` | `textItalic()` | Fixed |
| `btnUnderline::clicked` | `textUnderline()` | Fixed |
| `btnStrikethrough::clicked` | `textStrikethrough()` | Fixed |
| `btnAlignLeft::clicked` | `textAlignLeft()` | Fixed |
| `btnAlignCenter::clicked` | `textAlignCenter()` | Fixed |
| `btnAlignJustify::clicked` | `textAlignFill()` | Fixed |
| `btnAlignRight::clicked` | `textAlignRight()` | Fixed |
| `btnLTR::clicked` | `textLTR()` | Fixed |
| `btnRTL::clicked` | `textRTL()` | Fixed |
| `comboFont` | `textFamily()` | Fixed |
| `comboSize` | `textSize()` | Fixed |
| `comboStyle` | `textStyle()` | **NOT CONNECTED** (not yet implemented) |

#### SettingsDialog
| Signal | Slot | Syntax | Status |
|--------|------|--------|--------|
| `btnOk::clicked` | `okButton()` | Pointer-to-member | Working |
| `btnCancel::clicked` | `cancelButton()` | Pointer-to-member | Working |
| `btnSave::clicked` | `saveButton()` | Pointer-to-member | Working |
| `fontDialogButton::clicked` | `openFontDialog()` | String-based SIGNAL/SLOT | Working |

#### loginDialog
| Signal | Slot | Syntax | Status |
|--------|------|--------|--------|
| `btnOk::clicked` | `okButton()` | Pointer-to-member | Fixed |
| `btnClose::clicked` | `closeButton()` | Pointer-to-member | Fixed |

### 1.6 Issue Classification

#### Historical Bugs (pre-Qt 6)

| ID | Location | Description | Status |
|----|----------|-------------|--------|
| H-01 | mainwindow.cpp `save()` | QDataStream created but no data written | Fixed |
| H-02 | mainwindow.cpp `saveAs()` | Local variable shadows member `fileSaveName` | Fixed |
| H-03 | mainwindow.cpp `openFileDialog()` | Error dialog shown when user cancels | Fixed |
| H-04 | mainwindow.cpp `changeBook()` | Windows backslash paths on macOS | Fixed |
| H-05 | xmlreader.cpp `load()` | `currentChapter` re-initialized to 0 on every XML element | Fixed |
| H-06 | mainwindow.cpp `on_actionZoomIn_triggered()` | Post-increment `size++` instead of `size+1` | Fixed |
| H-07 | texteditor.cpp `saveAs()` | Used `getOpenFileName` instead of `getSaveFileName` | Fixed |
| H-08 | texteditor.cpp | 10 of 12 formatting slots were empty stubs | Fixed |
| H-09 | texteditor.cpp constructor | Only Bold button was connected to its slot | Fixed |
| H-10 | mainwindow.cpp `createMdiArea()` | Context menu signal typo: `customContextMenuRequest` → `customContextMenuRequested` | Fixed |
| H-11 | mainwindow.cpp `createMdiArea()` | SIGNAL/SLOT syntax with missing parentheses: `SIGNAL(triggered)` | Fixed |
| H-12 | logindialog.cpp constructor | Dereferences uninitialized `lDialog`, `editUsername`, `editPassword` — **crashes** | Fixed |
| H-13 | searchresultitem.cpp | Stores values in local variables instead of member variables | Open |
| H-14 | reference.cpp | Constructor stores values in local variables instead of members | Open |
| H-15 | library.h/cpp | Class named `Libary` (typo) | Open (cosmetic) |
| H-16 | mainwindow.cpp `loadFile()` | Combo boxes not cleared before repopulation | Fixed |
| H-17 | settingsdialog.cpp | Only persists language; ignores fonts, theme, window state | Fixed (theme + window geometry) |
| H-18 | mainwindow.cpp `createMdiArea()` | Hardcoded background color `rgb(236,240,241)` | Fixed |
| H-19 | mainwindow.cpp `getBookNames()` | "Song of Solomon" does not match filename `Song_of_Songs.xml` | Fixed |
| H-20 | logindialog.cpp `saveSettings()` | Logs password in plaintext to debug output | Fixed (credential storage removed) |
| H-21 | mainwindow.cpp `defaultBook()` | Incorrect relative path depth from app bundle | Fixed |

#### Qt 6 Regressions (fixed during migration)

| ID | Location | Description |
|----|----------|-------------|
| Q-01 | jsonparser.cpp | `#include <QJsonValuePtr>` / `<QJsonValueRefPtr>` removed |
| Q-02 | aboutDialog.cpp | Implicit `int` → `QChar` construction |
| Q-03 | xmlreader.cpp | Integer pointer arithmetic on string literal (`currentChapter + "_v"`) |
| Q-04 | xmlreader.cpp | Most-vexing parse: `std::multiset<QString> bookChapterVerses()` |
| Q-05 | texteditor.cpp | `setFontFamily()` deprecated → `setFontFamilies()` |
| Q-06 | Multiple files | `QFile::open()` `[[nodiscard]]` warnings |
| Q-07 | mainwindow.cpp | Angled includes for local headers (`<jsonparser.h>` etc.) |
| Q-08 | mainwindow.cpp | `bookName.at(1) == ("1" || "2")` — boolean logic on pointer |

#### Not Implemented (stubs/TODOs)

| Category | Items |
|----------|-------|
| Printing | `printFile()`, `filePrintPreview()`, `printPreview()`, `filePrintPdf()`, `on_actionPrint_triggered()` |
| Navigation | `openBookMenu()`, `textScrolled()` |
| Scripting | `createScriptingBox()` — basic UI scaffold, no interpreter |
| PDF | `pdfreader` — excluded from build |
| HTML | `htmlreader` — excluded from build, uses removed Qt APIs |
| Database | `sqldatabase` — empty |
| Search | `Search` class — empty constructors |
| Library | `Libary` class — empty |
| Bookstore | `bookstore` — UI scaffold only |
| JSON | `jsonParser::write()` — empty |
| Reference | `Reference` — design spec in comments, no implementation |
| Menu handlers | All Tools > Analytics items, all Tools > Features items, Symbols, Help Content/Index, Plugins, Library, Bookshop |

### 1.7 Already Fixed (Phase 1.1 commits)

| Commit | Description |
|--------|-------------|
| `071fb2c` | Fix chapter counter scope in XML parser |
| `40ad24e` | Fix text editor formatting slots and save functions |
| `bc6dfc6` | Fix document saving, navigation, and UI regressions |
| `5e1765a` | Add ThemeManager with Light, Dark, and System modes |

### 1.8 Phase 1.1 Completion Status

| STAB | Scope | Status | Summary |
|------|-------|--------|---------|
| STAB-01 | Document saving | Done | QSaveFile, UTF-8, format loss warning, Bible resource protection, modified-state tracking |
| STAB-02–04 | Navigation | Done | Dynamic book list from filesystem, path fixes, verse combo updates on chapter change, signal blocking |
| STAB-05 | Text editor | Done | All formatting slots, font/size combos connected, closeFile, disabled unimplemented buttons |
| STAB-06 | Theme manager | Done | System theme tracking via colorSchemeChanged, Settings dialog integration |
| STAB-07 | Settings | Done | Theme persistence, window geometry/state, insecure credential storage removed |
| STAB-08 | Error handling | Done | loginDialog crash fixed, null guards for textEdit/mdiArea, Bible resource protection |
| STAB-09 | Tests | Done | Qt Test/CTest, 6 suites (33 test functions), synthetic XML fixtures with Hebrew/Greek |

## 2. Build and Test Report

### 2.1 Build

```
cmake -S . -B build/qt6-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_PREFIX_PATH="$HOME/Qt/6.10.1/macos" \
      -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build/qt6-debug --parallel 4
```

Result: **0 errors, 0 warnings**

### 2.2 Tests

```
ctest --test-dir build/qt6-debug --output-on-failure
```

| Suite | Tests | Result |
|-------|------:|--------|
| XMLReaderTest | 15 | Passed |
| ThemeManagerTest | 7 | Passed |
| DocumentSaveTest | 6 | Passed |
| SettingsTest | 5 | Passed |
| NavigationTest | (stub) | Passed |
| TextEditorTest | (stub) | Passed |

**6/6 suites passed** in 0.73s.

### 2.3 Smoke Test

Application launches without crashes, Bible navigation loads Tanach-XML and SBLGNT-XML correctly, theme switching works, window geometry is restored on relaunch.

## 3. Remaining Technical Debt

| ID | Location | Description | Priority |
|----|----------|-------------|----------|
| H-13 | searchresultitem.cpp | Constructor stores values in locals, not members | Low |
| H-14 | reference.cpp | Constructor stores values in locals, not members | Low |
| H-15 | library.h/cpp | Class named `Libary` (typo) | Low |
| — | texteditor.cpp | comboStyle not connected (paragraph style not yet implemented) | Medium |
| — | mainwindow.cpp | Undo/Redo menu actions not connected to textEdit | Medium |
| — | mainwindow.cpp | Print actions are empty stubs | Low |
| — | Tools menu | 13 analysis/feature items have no handlers | Phase 2+ |
| — | Help menu | Content/Index/Contextual Help have no handlers | Low |
| — | htmlreader.cpp | Excluded from build; uses removed Qt 5 APIs | Phase 2+ |
| — | pdfreader.cpp | Excluded from build; gated behind EMMETH_ENABLE_PDF | Phase 2+ |

## 4. Commits (Phase 1.1)

| Hash | Message |
|------|---------|
| `071fb2c` | Fix chapter counter scope in XML parser |
| `40ad24e` | Fix text editor formatting slots and save functions |
| `bc6dfc6` | Fix document saving, navigation, and UI regressions |
| `5e1765a` | Add ThemeManager with Light, Dark, and System modes |
| `2d25209` | fix: restore document saving, navigation, and error handling |
| `8086062` | fix: stabilize text editor formatting and file operations |
| `b1fd1a6` | fix: resolve login dialog crash and disable insecure credential storage |
| `0ab9671` | feat: add theme selection in settings and system theme tracking |
| `d549fb3` | test: add Qt Test framework with six regression test suites |

---

# Phase 1.2: Functional Stabilization and Usability

Branch `feature/phase-1.2-stabilization` (based on `feature/qt6-migration`,
commit e761d3f). Qt 6.10.1, CMake, Ninja, Apple Clang 17, macOS ARM64.

## 5. Overview

| Work package | Result | Commit |
|---|---|---|
| AP 4 PathManager | central QStandardPaths access, per-role last directories, library discovery | `feat: add PathManager …` |
| AP 1 HTML editor | HTML via `setHtml()`, TXT via `setPlainText()`, UTF-8, protected resources | `fix: load HTML with setHtml …` |
| AP 2 Default bibles | ResourceRegistry, DefaultBibleSettings, BibleWindow, settings page, chooser | `feat: add resource registry …` |
| AP 3 Bible toolbar | QToolButton (MenuButtonPopup) + Library menu entries | `feat: add bible toolbar button …` |
| AP 5 ThemeManager | reliable Light/Dark/System via `QStyleHints::setColorScheme()` | `fix: make switching between …` |
| AP 6 IconManager | palette-tinted Lucide SVG icons | `feat: add IconManager …` |
| AP 7 Zoom | independent zoom per bible/document window | `feat: add independent zoom …` |
| AP 8 Tests | Qt Test + CTest, 11 suites, 119 test functions | `test: integrate Qt Test and CTest …` |
| Bible window (section 15) | local toolbar, in-place resource switch, SBLGNT default; 12 suites, 134 functions | `feat: give every bible window …` |

## 6. AP 1 – HTML Editor

### Causes
- `MainWindow::loadFile()` passed the **file name** of a `.txt` file to
  `createMdiArea()`, which displayed it as content. The `.html` branch was
  empty (and compared `"html"` twice instead of `"htm"`).
- `completeSuffix()` was used for the file type, so `notes.v2.html` was
  not recognised.
- Save/Save As/Cut/Copy/Paste/Zoom used the member `textEdit`, an
  **uninitialised pointer** until a bible had been opened (crash risk), and
  always the last bible view instead of the active window.
- `TextEditor::openFile()` always used `setPlainText()` (HTML shown as source).
- `TextEditor::saveFile()` silently did nothing for untitled documents.
- Moving the cursor re-applied the font family/size through the combo box
  signals (`currentFontChanged`/`currentTextChanged`) and marked the
  document modified.
- The editor buttons' shortcuts (Ctrl+C/V/X/Z/Y/B/I/U) were window wide and
  became ambiguous as soon as two editors (or the main window actions) existed.
- Protection against overwriting resources was a string test for
  `/library/bibles/`.

### Implementation
- `DocumentIO` (GUI free): `formatForPath()`, `decode()` (BOM first, then
  `<meta charset>` for HTML, default UTF-8, Latin-1 fallback for undeclared
  invalid UTF-8 without data loss), `load()` (`setHtml()` / `setPlainText()`,
  base URL for relative images, unmodified afterwards), `save()` (UTF-8 via
  `QSaveFile`, HTML keeps `<meta charset="utf-8">`), `hasRichFormatting()`.
- Resource protection: `DocumentIO::isProtectedPath()` refuses `.xml`, `.osis`,
  `.emt`, everything inside the library root and every registered resource.
  `TextEditor::save()` redirects to Save As for such files.
- TXT/HTML files open in `TextEditor` MDI windows (an already open file is
  activated). All edit actions act on the active MDI window.
- Saving as TXT with formatting asks whether to save as HTML instead.
- Closing the main window asks every modified editor (`TextEditor::closeEvent`).

## 7. AP 2 – Default Bibles and Resource Selection

### Inventory of local resources (`library/bibles`)

| Resource | Format | Status |
|---|---|---|
| `tanach-xml/` (WLC, 39 books + `.DH` variants, index files) | Tanach.us XML | supported → `tanach:wlc` |
| `SBLGNTxml/sblgnt.xml` | SBLGNT XML | supported → `sblgnt:sblgnt` |
| `SBLGNTxml/sblgntapp.xml` | apparatus (`<sblgntapp>`) | not a bible text, ignored |
| `sbl.xml` (SBLGNT with morphology) | `<bible>` XML | supported → `bible:sblgnt` |
| `wlc.xml` | `<bible>` XML | supported → `bible:wlc` |
| `kjv.xml` | `<bible>` XML | supported → `bible:kjv` (English) |
| `rva.xml`, `rvr.xml`, `se.xml` | `<bible>` XML | supported (Spanish) |
| `por.xml` | `<bible>` XML | supported (Portuguese) |
| `SBLGNT.osis.xml`, `SBLGNTapp.osis.xml`, `eng-kjv_osis.xml` | OSIS | not yet supported |
| `LEB.xml` | `<leb>` | not yet supported |
| `*.db`, `BHS_SBL.pdf`, `bdb`/`HebrewStrong` lexicons, `ct005` (Mechon Mamre HTML, all rights reserved) | other | not bible XML, ignored |

There is **no German bible** and **no Septuagint** in the local library; the
settings page states this ("no suitable bible available").

SBLGNT findings: `sblgnt.xml` uses `<verse-number id="Matthew 1:2">2</verse-number>`;
the old parser emitted `<a>` elements without ids, so chapter/verse
navigation never worked for SBLGNT, and the whole NT (1.3 M characters)
was rendered at once. Books are now rendered individually with
`ch_N`/`cN_vM` anchors parsed from the `id` attribute.
License: SBLGNT/LEB may be distributed freely but not sold and require
attribution – they are only read from the local library, never bundled.

### Implementation
- `xmlReader` format-aware static API: `detectFormat()` (root element),
  `readBooks()` (canonical order; Tanach index/`.DH` files skipped),
  `renderBook()` with uniform anchors, HTML escaping, italics, maqaf spacing
  and right-to-left detection. No message boxes in the parser any more.
- `ResourceRegistry` (seed of the later library engine, no copying, no DRM):
  scans the library, probes title/abbreviation/language/testaments and
  assigns **stable identifiers** `<format>:<abbreviation>` (`tanach:wlc`,
  `sblgnt:sblgnt`, `bible:kjv`). Collisions get `~<sha1(path)[0..8]>`.
  User-added files are stored in QSettings (`resources/userBibles`) with
  id, title and path; unavailable ones are reported as *missing*.
  Language: declared attribute → script (Hebrew/Greek) → known
  abbreviations → stop word heuristics → `und`.
- `DefaultBibleSettings`: roles General, Hebrew OT, Greek NT, Greek OT /
  Septuagint, German, English (`bibles/default/<role>`), status
  *Ok / NotConfigured / Missing*, optional *open at startup* and *restore last
  passage* (`bibles/lastPassage/*`).
- `BibleWindow`: one MDI widget per bible with its own book/chapter/verse
  navigation and search (replaces the combo boxes shared by all windows).
- Settings page *Bibles*: only available and suitable resources are offered;
  a configured but missing resource stays visible as "Missing: <id>" with an
  explanation; *Add Local Bible…*. The left page list now switches the tabs.
- `BibleChooserDialog`: resource selection, *Add Local Bible…*, option
  *Use as general default bible*.
- Library menu: all registered bibles grouped by language (replaces the
  hard coded WLC/SBLGNT entries and empty language menus).
- *About Book* shows the metadata of the active bible resource (the old
  implementation read `teiHeader` with an `isStartDocument()` check and
  always returned an empty string).

## 8. AP 3 – Bible Toolbar

`QToolButton` with `QToolButton::MenuButtonPopup` as first toolbar item.
Main action *Open Default Bible* (Ctrl+Shift+B, Lucide `book-open`) opens the
general default bible. The drop-down lists all six roles (resource name,
"not configured…" or "missing (id)…"), followed by *Choose Bible…*,
*Add Local Bible…*, *Configure Default Bibles…*. Every action opens a new
bible window; without a usable configuration the resource selection is
offered. The menu is rebuilt on `aboutToShow` and is also part of the
Library menu.

## 9. AP 4 – PathManager

- Locations: Documents, AppData, AppLocalData, AppConfig, Cache, Download,
  Temp (`QStandardPaths::writableLocation`, home directory as last resort).
- Initial directory for documents: DocumentsLocation.
- Separate last directories (`paths/last…Directory`) for document open,
  document save, bible open, resource import, export. Stored directories
  are validated; fallbacks: Save → last open directory → Documents;
  Bible/Import → library `bibles` → Documents; finally home.
- Updated only after a successful selection; empty results (cancelled
  dialogs) do not change settings.
- Library root: setting `library/rootPath` → `EMMETH_LIBRARY_PATH` →
  `<AppData>/library` → upward search from the application directory
  (development checkouts). The hard coded
  `applicationDirPath() + "/../../../../../../library/…"` (macOS bundle
  layout) and `"../../"` dialog paths were removed from all active code.

## 10. AP 5 – ThemeManager

### Cause
`applyLight()` called `qApp->setPalette(QPalette())`. A default constructed
palette resolves to the **platform palette**, which is dark while macOS uses
the dark appearance – so *Light* stayed dark after *System* or *Dark*. Every
switch additionally forced the Fusion style, and *Dark* was only a custom
palette on top of a possibly light native appearance.

### Implementation
- Light/Dark: `QStyleHints::setColorScheme()`; System: `unsetColorScheme()`.
  The platform then delivers a native palette and the native style is kept.
- Only if the platform does not honour the override (checked via
  `styleHints()->colorScheme()`), an explicit Fusion palette is applied as
  fallback; it is removed again on the next switch.
- No stylesheets are involved (none are set in the code base).
- System mode follows `QStyleHints::colorSchemeChanged`; explicit themes ignore it.
- Persistent as `appearance/theme = light|dark|system` (legacy integers are
  read). Default is now *System*. Changes apply without restart.
- Verified manually on Cocoa with dark OS appearance: System 50 → Light 236 →
  Dark 50 → System 50 → Light 236 (window lightness), style `macos`, no fallback.

### Platform notes
| Platform | Behaviour |
|---|---|
| macOS (Cocoa) | override supported (NSApp appearance); native style and palette |
| Windows 11 (`windows11` style) | override supported since Qt 6.8 |
| Windows 10 / `windowsvista` style | the native style does not paint dark palettes; the fallback switches to Fusion |
| Linux | depends on the platform theme (xdg-desktop-portal, GTK/KDE); otherwise Fusion fallback |
| offscreen (tests) | override not supported → fallback palette (covered by ThemeManagerTest) |

## 11. AP 6 – IconManager

- `IconManager` with a custom `QIconEngine`: SVG rendered at the requested
  size and device pixel ratio; `currentColor` replaced by the palette color
  of the icon mode (Normal/Active: WindowText, Disabled: disabled WindowText,
  Selected: HighlightedText); cached per size and color.
- Icons follow theme changes automatically; bound actions/buttons are
  additionally re-set on `ApplicationPaletteChange`, `colorSchemeChanged`
  and `ThemeManager::colorSchemeApplied`.
- Uniform 20 px toolbar size; all Lucide icons use a 24 px grid and stroke 2.
- Replaced toolbar icons: open, new, save, print, copy, cut, paste, undo,
  redo, zoom in/out/reset, settings, default bible (+ book-plus in menus).
- License check: Lucide 1.94.0, ISC; icons derived from Feather (e.g.
  zoom-in, zoom-out, search) additionally MIT. Both permissive; notices
  shipped unchanged in `assets/icons/lucide/LICENSE` (+ README with version).
- QtSvg is a new build dependency.

## 12. AP 7 – Window Specific Zoom

### Cause
The zoom slots changed `QFont::pointSize` of the shared `textEdit` member:
wrong window, crash without an open bible, and `QTextEdit` writes the widget
font into saved HTML (`<body style="font-size:…">`). Qt's own
`QTextEdit::zoomIn()` has the same problem and ignores explicit sizes; after
an HTML round trip **all** text has explicit sizes, so it would have no effect.

### Implementation
`ZoomController` per `BibleWindow` and `TextEditor`: the document layout is
given a paint device with logical DPI × zoom factor
(`QAbstractTextDocumentLayout::setPaintDevice`). All point sizes scale, the
text re-wraps to the window width, and the document, undo stack, modified
flag and saved HTML stay untouched.

- 50–300 %, default 100 %, steps 50/67/75/80/90/100/110/125/150/175/200/250/300
- Zoom In Ctrl++ / Ctrl+=, Zoom Out Ctrl+-, Reset Ctrl+0 (Cmd on macOS)
- Ctrl/Cmd + mouse wheel (small trackpad deltas are accumulated)
- relative scroll position kept
- actions act on the active MDI window; the status bar shows "Zoom: N%"

## 13. AP 8 – Automated Tests

### Cause of "No tests were found"
At the start of Phase 1.2 the existing build directory (`e761d3f`) did
register six tests, so the reported message could not be reproduced. It
most likely came from a build directory configured before the tests were
added to `CMakeLists.txt` (stale cache; `enable_testing()` without
`include(CTest)`). Four of those six tests were placeholders
(`QVERIFY(true)`) or tested Qt itself rather than Emmeth code. The final
command now uses `--no-tests=error`, so a build without registered tests
fails instead of passing silently.

### Implementation
- `include(CTest)` (provides `BUILD_TESTING`), `find_package(Qt6 … Test)`,
  `add_test()` per suite, `QT_QPA_PLATFORM=offscreen` and
  `EMMETH_NO_LIBRARY_AUTODETECT=1` per test.
- `emmeth_core` static library (all sources except `main.cpp`) shared by the
  app and the tests; Lucide icons via `qt_add_resources`.
- `tests/testsupport.h`: isolated INI QSettings in a temporary directory,
  `QStandardPaths::setTestModeEnabled(true)`, synthetic libraries (invented
  placeholder text in all three formats, no protected texts).

| Suite | Functions | Covers |
|---|---:|---|
| XMLReaderTest | 26 | legacy loader, format detection, books, rendering, escaping, errors, OSIS ids |
| BibleWindowTest | 13 | local toolbar, resource switch (Hebrew/Greek/modern), passage and zoom kept, errors, MDI isolation |
| NavigationTest | 9 | BibleWindow navigation, anchors, scrolling, independent windows, last passage |
| DocumentSaveTest | 11 | UTF-8/atomic saving, protected resources, failed writes, editor save |
| HtmlRoundtripTest | 10 | setHtml/setPlainText, formatting, RTL/LTR, BOM/charset, Unicode |
| PathManagerTest | 10 | locations, roles, cancelled dialogs, fallbacks, library root |
| ThemeManagerTest | 11 | Light/Dark/System, System→Light regression, OS changes, persistence |
| ZoomTest | 9 | range/steps, two bible windows (150 % / 75 %), wheel, saved HTML, MDI actions |
| DefaultBibleSettingsTest | 13 | registry ids/metadata, candidates, persistence, missing resources, SBLGNT default, toolbar |
| IconManagerTest | 8 | icons, stroke, license, tinting, theme refresh, HiDPI |
| TextEditorTest | 7 | cursor movement regression, local shortcuts, loading |
| SettingsTest | 7 | QSettings persistence (now isolated) |

(Function counts include `initTestCase`/`cleanupTestCase`.)

### Build and test report

```
cmake --build build/qt6-debug --parallel 4
ctest --test-dir build/qt6-debug --output-on-failure --no-tests=error
```

Result: build without errors or warnings; **12/12 tests passed (134 test
functions)** (after section 15; 11/11 with 119 functions before). Smoke
test: the application starts (offscreen) without warnings or crashes.

## 14. Remaining Limitations

- OSIS, LEB (`<leb>`), Zefania and SWORD formats are not supported yet;
  such files are reported as unsupported when added.
- No German bible and no Septuagint are available locally; the roles stay
  unconfigured until a suitable file is added.
- Language detection for unknown Latin-script bibles is heuristic; an
  explicit `lang` attribute is recommended for own files.
- The registry probes files at startup (≈ 90 ms for the current library);
  a metadata cache will be part of the library engine.
- Resource switching maps passages by number (OSIS book, chapter number,
  verse number) without versification tables: where Hebrew and English
  numbering differ (e.g. Malachi 4 / 3:19–24, psalm superscriptions,
  Joel, Numbers 16/17) the same numbers can denote different text or the
  passage falls back to the chapter/book start.
- Zoom scales point-based font sizes; pixel-based sizes, images and
  margins given in pixels are not scaled.
- Theme override on Windows 10 and some Linux desktops uses the Fusion
  fallback instead of the native style.
- Only the main toolbar icons were replaced; the text editor and PDF
  placeholders still use Faenza PNG icons.
- PDF opening shows a "not supported in this build" notice; printing is
  still a stub (unchanged from Phase 1.1).
- Not included by design: SQLCipher, DRM, OPDS, full library engine.

## 15. Completion of the Bible Window

`BibleWindow` is the bible reader widget of every bible MDI window
(also called *BibleReaderWidget* in the task description).

### Local toolbar
Each instance creates its own `QToolBar` (object name `bibleToolBar`),
independent of the main window and of the way the window was opened
(toolbar button, Library menu, chooser, file dialog, startup):

| Item | Object name |
|---|---|
| Bible / resource selection | `resourceCombo` |
| Book, chapter, verse | `bookCombo`, `chapterCombo`, `verseCombo` |
| Previous / next chapter (crosses book boundaries) | `actionPreviousChapter`, `actionNextChapter` |
| Zoom Out, zoom in percent, Zoom In, Reset Zoom | `actionBibleZoomOut`, `zoomPercentLabel`, `actionBibleZoomIn`, `actionBibleZoomReset` |
| Search in the current book | `searchCombo` |

The zoom items control the window's own `ZoomController`; limits disable
the buttons. Keyboard shortcuts stay with the main window actions (they
act on the active window) to avoid ambiguous shortcuts. The toolbar keeps
left-to-right layout for Hebrew texts; the text view switches direction.
An inline message line (`bibleMessage`) shows notices and errors without
modal dialogs.

### Resource switch
- The resource selection lists all registered, supported bibles and is
  refreshed on `ResourceRegistry::resourcesChanged`.
- `setResource()` replaces the content of the **same** window; no MDI
  window is created and other windows are not touched.
- The target resource is read and the target book rendered **before**
  anything in the window changes. Missing files, unknown ids, files
  without books and unsupported formats leave resource, passage, text,
  title and zoom unchanged and show an error line; the selection returns
  to the current resource.
- Passage: book by canonical OSIS id (`xmlReader::osisIdForBook()` maps
  Tanach.us file names such as `Samuel_1.xml` → `1Sam` and SBLGNT ids such
  as `Lu` → `Luke`), chapter by its number, verse by its number.
  Result (`lastReferenceMatch()`): *Exact*; *Chapter* (verse missing →
  verse 1); *Book* (chapter missing → chapter 1); *Fallback* (book missing,
  e.g. Genesis in an NT-only resource → first book). Every non-exact case
  is reported in the message line.
- Book, chapter and verse lists, window title (also the MDI title),
  language font (SBL Hebrew/Greek if installed) and text direction follow
  the new resource; the zoom factor of the window is kept.
- The view is positioned explicitly after a switch and starts a new book
  at the top (`setHtml()` keeps the previous scroll offset – found while
  checking the real library).

Checked with the local library: KJV Psalm 23:1 → WLC (exact), → SBLGNT
(fallback Matthew 1:1); SBLGNT Luke 2:14 → KJV → `bible:sblgnt` (exact);
KJV Malachi 4:5 → WLC (Malachi has 3 chapters in Hebrew numbering →
Malachi 1:1 with notice). Switching takes 120–660 ms (`wlc.xml` is the
largest file).

### SBLGNT as initial Greek NT
`DefaultBibleSettings::builtInDefault(GreekNT)` is `sblgnt:sblgnt`. It
applies while the user has not stored a choice; an explicit choice,
including *not configured*, is stored and wins. Without SBLGNT in the
library the role counts as *not configured*, not *missing*.

### Additional fix
Tanach.us words contain note markers (`<w>…<x>c</x><x>p</x></w>`); they
were rendered as Latin letters/digits inside the Hebrew text. They are
skipped now (the notes are not displayed).

### Tests
`BibleWindowTest` (13 functions): toolbar and zoom buttons in every
window (direct, `openBible`, `openBibleFile`); resource list and live
updates; Hebrew ↔ modern ↔ Greek switches with exact, chapter, book and
fallback matches; zoom kept; local zoom buttons and limits; chapter
stepping; unknown id, vanished file, broken file and unsupported format;
switch inside the MDI area without new windows and without changes to
other windows. `XMLReaderTest` checks OSIS ids and the note markers,
`DefaultBibleSettingsTest` the SBLGNT default.

Not included by design: full library engine, versification engine.

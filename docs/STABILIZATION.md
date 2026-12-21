# Emmeth – Phase 1.1: Functional Stabilization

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

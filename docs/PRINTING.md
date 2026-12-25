# Emmeth – Printing and Export

*File › Print / Export…* (Ctrl/Cmd+P) opens the print dialog for the active
window: a bible window or a note/document editor.

## Dialog

| Area | Options |
|---|---|
| Content (bible) | Bible, book (all books of the resource), **whole book**, **chapters from–to**, **verses** (chapter : from–to), **selected verses**; verse numbers, chapter headings, reference as title |
| Content (notes) | Whole document or selection; document title as first line |
| Bibliography | Printed **in the footer of every page**; prefilled from the metadata of the work, editable, remembered per resource, *Default* restores it |
| Page | Paper size (A3–A6, B5, Letter, Legal, Executive, Tabloid), portrait/landscape, **margins top/bottom/left (inside)/right (outside)**, **gutter** (left/inside or top), **facing pages** (mirrored margins), text size 50–200 %, title in the header, page numbers, **colour mode: colour / greyscale / black and white** |
| Printer | Installed printers (default preselected), *Properties…* (system dialog with all driver options; its changes are taken over), copies, collate, **two-sided** (off / long edge / short edge), page range |
| Preview | Live preview (single or facing pages), page count |
| Actions | **Print**, **Save As…** (PDF, Word .docx, OpenDocument .odt, RTF, HTML, text), **Copy** (clipboard), **Send to Word** |

Preselection for bibles: the book and chapter of the window position; if
text is selected in the bible window, *Selected verses* (the selection is
widened to whole verses). Choosing *long edge* two-sided printing switches
on facing pages.

The colour mode applies to every output – print, preview, PDF, DOCX, RTF,
ODT, HTML and clipboard: *greyscale* converts every colour (verse numbers,
headings, highlights, footer) to the grey of equal luminance, *black and
white* prints all text black and drops background highlights. For printers,
greyscale and black and white also select the printer's greyscale mode.
A greyscale setting of earlier versions is taken over. Settings are stored under `print/` (copies and page range
are per job).

## Implementation

| Component | Task |
|---|---|
| `PrintSettings` | page/printer settings, content rectangle per page (mirrored margins, gutter), persistence |
| `DocumentPrinter` | pagination and painting for printers, preview, PDF and images: margins, gutter, scale, header (title), footer (bibliography + "n / N" on the outside edge), black text independent of the UI theme |
| `BiblePassage` | extracts book/chapters/verses/selection from the rendered book via the `ch_N` / `cN_vM` anchors; optional removal of verse numbers and headings; writing direction per resource |
| `xmlReader::bibliography()` | citation from the resource metadata (Tanach.us TEI header, SBLGNT `<title>`, `<bible name abbrev>`) |
| `DocumentExporter` | PDF (same layout as printing), DOCX and RTF (own writers incl. page size, margins, gutter, mirrored margins, footer with bibliography and page field, RTL paragraphs), ODT (Qt), HTML, text, clipboard (HTML + text; RTF on Windows/Linux, derived by macOS) |
| `WordBridge` | *Send to Word* |
| `PrintDialog` | UI |

Bibliographies of the local library, for example:

- WLC: *Unicode/XML Westminster Leningrad Codex, version 4.18 (13 Jun 2013). J. Alan Groves Center for Advanced Biblical Research. http://www.tanach.us/Tanach.xml.*
- SBLGNT: *The Greek New Testament: SBL Edition. Michael W. Holmes, General Editor. Copyright 2010 Logos Bible Software and the Society of Biblical Literature. SBLGNT.com.*
- `<bible>` files only contain name and abbreviation (*King James Bible (KJV).*) – complete the text in the dialog; it is remembered.

## Send to Word

No plugin is required.

- **macOS:** the DOCX is written to the Office group container
  (`~/Library/Group Containers/UBF8T346G9.Office/Emmeth`, readable by the
  sandboxed Word) and inserted with AppleScript at the cursor of the active
  Word document (`insert file`); without an open document it is opened as a
  new document. macOS asks once for the *Automation* permission
  (`NSAppleEventsUsageDescription` in `Info.plist`). If it is refused, the
  file is opened as a new document and the dialog explains where to allow it
  (System Settings › Privacy & Security › Automation).
- **Windows:** Word COM automation through PowerShell (`Selection.InsertFile`
  or `Documents.Open`).
- **Other systems / Word not installed:** the DOCX is opened with the default
  application (e.g. LibreOffice).

## Tests

`PrintExportTest` (31 functions): DOCX schema conformance (well-formed parts, allowed core properties, Transitional attributes, element order as checked by Word), colour modes (colour mapping, document
conversion, rendered pages without colour pixels, RTF/HTML/DOCX/clipboard
colours, migration of the old setting), page geometry (mirrored margins, gutter,
landscape, invalid margins), persistence, passage ranges and selection
widening, verse numbers/headings, RTL, bibliographies, pagination, page range,
PDF, ink position for mirrored margins, black text in dark mode, footer
bibliography, all export formats, DOCX package (`unzip -t`), reading DOCX/RTF/ODT
with macOS `textutil`, protected resources, clipboard, ZIP writer, Word
command, dialog preselection, ranges, selection, bibliography override,
settings, saving, invalid margins, notes, print action. The tests never
print and never start Word.

## Verified manually

- Real library: Psalm 23 (WLC) and Genesis (KJV, 76 pages) – preview and PDF
  have the same page count; all formats are written; DOCX/RTF/ODT are read by
  macOS `textutil` with the complete Hebrew text.
- Printer list shows the installed printer.

## Limitations

- *Send to Word* and printing on a physical printer were not executed
  automatically (they would change the open Word document / print paper);
  the AppleScript was compiled against Word 16.99.
- Word `.doc` (binary) is not written; `.docx` is the Word format.
- Images in notes are not written to RTF/DOCX (text and formatting only).
- The bibliography of `<bible>` XML files is limited to name and abbreviation.
- Mirrored margins in the preview assume page 1 is a right-hand page.

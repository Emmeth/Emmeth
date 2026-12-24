/*********************************
 *
 * biblepassage.h
 *
 * Builds a printable/exportable document from a rendered bible book
 * (xmlReader::renderBook): the whole book, a chapter range, a verse
 * range or the verses touched by a text selection. Uses the
 * ch_N / cN_vM anchors of the rendered HTML.
 *
 **********************************/
#ifndef BIBLEPASSAGE_H
#define BIBLEPASSAGE_H

#include <QString>
#include <QStringList>

#include <memory>

class QTextDocument;

namespace BiblePassage {

struct Range
{
    enum class Kind { Book, Chapters, Verses, Selection };
    Kind kind = Kind::Chapters;
    int chapterFrom = 1;        ///< 1-based chapter index (Chapters)
    int chapterTo = 1;
    int chapter = 1;            ///< chapter index for Verses
    int verseFrom = 1;
    int verseTo = 1;
    int selectionStart = -1;    ///< document positions for Selection
    int selectionEnd = -1;
};

struct Options
{
    bool verseNumbers = true;
    bool chapterHeadings = true;
    bool title = true;          ///< reference ("Genesis 1:3-5") as first line
};

struct Source
{
    QString resourceName;       ///< e.g. "WLC" (appended to the title)
    QString bookName;
    QStringList chapterLabels;  ///< chapter numbers in document order
    bool rightToLeft = false;
};

/** Verse anchor of a position (1-based chapter index and verse; 0 if none). */
struct VerseRef { int chapter = 0; int verse = 0; };

/**
 * Document positions [start, end) of the range in the rendered book.
 * Selections are widened to whole verses.
 */
bool span(const QTextDocument *book, const Range &range, int *start, int *end,
          QString *error = nullptr);

/** First and last verse inside a span. */
VerseRef verseAt(const QTextDocument *book, int position);

/** Human readable reference, e.g. "Genesis 1–2", "Genesis 2:3–5". */
QString reference(const QTextDocument *book, const Source &source, const Range &range);

/** Extracts the range into a new document (default font of the book). */
std::unique_ptr<QTextDocument> extract(const QTextDocument *book, const Source &source,
                                       const Range &range, const Options &options,
                                       QString *error = nullptr);

} // namespace BiblePassage

#endif // BIBLEPASSAGE_H

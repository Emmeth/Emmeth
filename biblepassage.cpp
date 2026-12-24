/*********************************
 *
 * biblepassage.cpp
 *
 **********************************/
#include "biblepassage.h"

#include <QObject>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextDocumentFragment>

#include <algorithm>

namespace BiblePassage {

namespace {

struct Anchor
{
    int position = 0;
    int blockPosition = 0;
    int chapter = 0;    ///< chapter index (1-based)
    int verse = 0;      ///< 0 for chapter headings
};

const QRegularExpression &verseName()
{
    static const QRegularExpression re(QStringLiteral("^c(\\d+)_v(\\d+)$"));
    return re;
}

const QRegularExpression &chapterName()
{
    static const QRegularExpression re(QStringLiteral("^ch_(\\d+)$"));
    return re;
}

/** All chapter and verse anchors in document order. */
QList<Anchor> anchors(const QTextDocument *document)
{
    QList<Anchor> result;
    for(QTextBlock block = document->begin(); block.isValid(); block = block.next()){
        for(auto it = block.begin(); !it.atEnd(); ++it){
            const QTextCharFormat format = it.fragment().charFormat();
            if(!format.isAnchor())
                continue;
            for(const QString &name : format.anchorNames()){
                Anchor anchor;
                anchor.position = it.fragment().position();
                anchor.blockPosition = block.position();
                QRegularExpressionMatch match = verseName().match(name);
                if(match.hasMatch()){
                    anchor.chapter = match.captured(1).toInt();
                    anchor.verse = match.captured(2).toInt();
                } else if((match = chapterName().match(name)).hasMatch()){
                    anchor.chapter = match.captured(1).toInt();
                } else {
                    continue;
                }
                // Fragments of one anchor may be split; keep the first.
                if(!result.isEmpty() && result.last().chapter == anchor.chapter
                   && result.last().verse == anchor.verse)
                    continue;
                result << anchor;
            }
        }
    }
    return result;
}

int documentEnd(const QTextDocument *document)
{
    return document->characterCount() - 1;
}

/** Smallest boundary (verse start, chapter heading block, end) after position. */
int nextBoundary(const QList<Anchor> &list, const QTextDocument *document, int position)
{
    int best = documentEnd(document);
    for(const Anchor &anchor : list){
        const int boundary = anchor.verse > 0 ? anchor.position : anchor.blockPosition;
        if(boundary > position && boundary < best)
            best = boundary;
    }
    return best;
}

const Anchor *find(const QList<Anchor> &list, int chapter, int verse)
{
    for(const Anchor &anchor : list)
        if(anchor.chapter == chapter && anchor.verse == verse)
            return &anchor;
    return nullptr;
}

QString chapterLabel(const Source &source, int chapter)
{
    return source.chapterLabels.value(chapter - 1, QString::number(chapter));
}

void setError(QString *error, const QString &text)
{
    if(error)
        *error = text;
}

} // namespace

bool span(const QTextDocument *book, const Range &range, int *start, int *end, QString *error)
{
    const QList<Anchor> list = anchors(book);
    const int last = documentEnd(book);

    switch(range.kind){
    case Range::Kind::Book:
        *start = 0;
        *end = last;
        return last > 0;

    case Range::Kind::Chapters: {
        const int from = qMin(range.chapterFrom, range.chapterTo);
        const int to = qMax(range.chapterFrom, range.chapterTo);
        const Anchor *first = find(list, from, 0);
        if(!first){
            setError(error, QObject::tr("Chapter %1 does not exist.").arg(from));
            return false;
        }
        if(!find(list, to, 0)){
            setError(error, QObject::tr("Chapter %1 does not exist.").arg(to));
            return false;
        }
        const Anchor *after = find(list, to + 1, 0);
        *start = first->blockPosition;
        *end = after ? after->blockPosition : last;
        return true;
    }

    case Range::Kind::Verses: {
        const int from = qMin(range.verseFrom, range.verseTo);
        const int to = qMax(range.verseFrom, range.verseTo);
        const Anchor *first = find(list, range.chapter, from);
        const Anchor *lastVerse = find(list, range.chapter, to);
        if(!first || !lastVerse){
            setError(error, QObject::tr("Verse %1 does not exist in this chapter.").arg(first ? to : from));
            return false;
        }
        *start = first->position;
        *end = nextBoundary(list, book, lastVerse->position);
        return true;
    }

    case Range::Kind::Selection: {
        if(range.selectionStart < 0 || range.selectionEnd <= range.selectionStart){
            setError(error, QObject::tr("No text is selected."));
            return false;
        }
        // Widen to whole verses: start at the verse containing the
        // selection start, end before the verse following the selection.
        int startPosition = -1;
        for(const Anchor &anchor : list)
            if(anchor.verse > 0 && anchor.position <= range.selectionStart)
                startPosition = anchor.position;
        if(startPosition < 0){
            // Selection starts before the first verse (heading): first verse after it.
            for(const Anchor &anchor : list)
                if(anchor.verse > 0 && anchor.position >= range.selectionStart){
                    startPosition = anchor.position;
                    break;
                }
        }
        if(startPosition < 0 || startPosition >= range.selectionEnd){
            setError(error, QObject::tr("The selection contains no verse."));
            return false;
        }
        *start = startPosition;
        *end = nextBoundary(list, book, qMax(startPosition, range.selectionEnd - 1));
        return true;
    }
    }
    return false;
}

VerseRef verseAt(const QTextDocument *book, int position)
{
    VerseRef ref;
    for(const Anchor &anchor : anchors(book)){
        if(anchor.position > position)
            break;
        if(anchor.verse > 0){
            ref.chapter = anchor.chapter;
            ref.verse = anchor.verse;
        }
    }
    return ref;
}

QString reference(const QTextDocument *book, const Source &source, const Range &range)
{
    const QString dash = QStringLiteral("\u2013");
    switch(range.kind){
    case Range::Kind::Book:
        return source.bookName;
    case Range::Kind::Chapters: {
        const int from = qMin(range.chapterFrom, range.chapterTo);
        const int to = qMax(range.chapterFrom, range.chapterTo);
        if(from == to)
            return QStringLiteral("%1 %2").arg(source.bookName, chapterLabel(source, from));
        return QStringLiteral("%1 %2%3%4").arg(source.bookName, chapterLabel(source, from), dash,
                                               chapterLabel(source, to));
    }
    case Range::Kind::Verses: {
        const int from = qMin(range.verseFrom, range.verseTo);
        const int to = qMax(range.verseFrom, range.verseTo);
        const QString chapter = chapterLabel(source, range.chapter);
        if(from == to)
            return QStringLiteral("%1 %2:%3").arg(source.bookName, chapter).arg(from);
        return QStringLiteral("%1 %2:%3%4%5").arg(source.bookName, chapter).arg(from).arg(dash).arg(to);
    }
    case Range::Kind::Selection: {
        int start = 0, end = 0;
        if(!span(book, range, &start, &end))
            return source.bookName;
        const VerseRef first = verseAt(book, start);
        const VerseRef last = verseAt(book, qMax(start, end - 1));
        const QString a = QStringLiteral("%1:%2").arg(chapterLabel(source, first.chapter)).arg(first.verse);
        if(first.chapter == last.chapter && first.verse == last.verse)
            return QStringLiteral("%1 %2").arg(source.bookName, a);
        if(first.chapter == last.chapter)
            return QStringLiteral("%1 %2%3%4").arg(source.bookName, a, dash).arg(last.verse);
        return QStringLiteral("%1 %2%3%4:%5").arg(source.bookName, a, dash,
                                                  chapterLabel(source, last.chapter)).arg(last.verse);
    }
    }
    return QString();
}

std::unique_ptr<QTextDocument> extract(const QTextDocument *book, const Source &source,
                                       const Range &range, const Options &options, QString *error)
{
    int start = 0, end = 0;
    if(!span(book, range, &start, &end, error))
        return nullptr;

    QTextCursor selection(const_cast<QTextDocument *>(book));
    selection.setPosition(start);
    selection.setPosition(end, QTextCursor::KeepAnchor);
    const QTextDocumentFragment fragment = selection.selection();

    auto document = std::make_unique<QTextDocument>();
    document->setDefaultFont(book->defaultFont());
    document->setDocumentMargin(book->documentMargin());
    QTextCursor cursor(document.get());

    int contentStart = 0;
    if(options.title){
        QTextBlockFormat titleBlock;
        titleBlock.setBottomMargin(8);
        titleBlock.setLayoutDirection(Qt::LeftToRight);
        QTextCharFormat titleFormat;
        titleFormat.setFontWeight(QFont::Bold);
        const qreal base = book->defaultFont().pointSizeF() > 0 ? book->defaultFont().pointSizeF() : 12.0;
        titleFormat.setFontPointSize(qMax(12.0, base * 0.9));
        cursor.setBlockFormat(titleBlock);
        QString title = reference(book, source, range);
        if(!source.resourceName.isEmpty())
            title += QStringLiteral(" (%1)").arg(source.resourceName);
        cursor.insertText(title, titleFormat);
        cursor.insertBlock(QTextBlockFormat(), QTextCharFormat());
        contentStart = cursor.position();
    }
    cursor.insertFragment(fragment);

    // Remove verse numbers and/or chapter headings (from the back).
    struct Cut { int position; int length; };
    QList<Cut> cuts;
    for(QTextBlock block = document->findBlock(contentStart); block.isValid(); block = block.next()){
        bool heading = false;
        for(auto it = block.begin(); !it.atEnd(); ++it){
            const QTextCharFormat format = it.fragment().charFormat();
            if(!format.isAnchor())
                continue;
            for(const QString &name : format.anchorNames()){
                if(!options.verseNumbers && verseName().match(name).hasMatch()){
                    int length = it.fragment().length();
                    if(document->characterAt(it.fragment().position() + length) == QLatin1Char(' '))
                        ++length;
                    cuts << Cut{it.fragment().position(), length};
                } else if(!options.chapterHeadings && chapterName().match(name).hasMatch()){
                    heading = true;
                }
            }
        }
        if(heading){
            // Whole block including its paragraph separator.
            cuts << Cut{block.position(), block.length()};
        }
    }
    std::sort(cuts.begin(), cuts.end(), [](const Cut &a, const Cut &b){ return a.position > b.position; });
    int lastCut = INT_MAX;
    for(const Cut &cut : std::as_const(cuts)){
        if(cut.position + cut.length > lastCut)
            continue;       // overlapping (verse number inside a removed heading)
        QTextCursor remove(document.get());
        remove.setPosition(cut.position);
        remove.setPosition(qMin(cut.position + cut.length, documentEnd(document.get())),
                           QTextCursor::KeepAnchor);
        remove.removeSelectedText();
        lastCut = cut.position;
    }

    // Writing direction of the text (partial first blocks lose their format).
    for(QTextBlock block = document->findBlock(contentStart); block.isValid(); block = block.next()){
        QTextCursor blockCursor(block);
        QTextBlockFormat format = block.blockFormat();
        if(source.rightToLeft){
            format.setLayoutDirection(Qt::RightToLeft);
            if(!(format.alignment() & Qt::AlignHCenter))
                format.setAlignment(Qt::AlignRight | Qt::AlignAbsolute);
        } else if(format.layoutDirection() == Qt::LayoutDirectionAuto){
            format.setLayoutDirection(Qt::LeftToRight);
        }
        blockCursor.setBlockFormat(format);
    }

    // Trailing empty blocks.
    while(document->blockCount() > 1 && document->lastBlock().text().trimmed().isEmpty()){
        QTextCursor trim(document.get());
        trim.movePosition(QTextCursor::End);
        trim.movePosition(QTextCursor::PreviousBlock, QTextCursor::KeepAnchor);
        trim.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
        if(!trim.hasSelection())
            break;
        trim.removeSelectedText();
    }

    document->setModified(false);
    return document;
}

} // namespace BiblePassage

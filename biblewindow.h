/*********************************
 *
 * biblewindow.h
 *
 * A read-only bible view with its own navigation (book, chapter,
 * verse) and search. Every bible MDI window owns one instance, so
 * navigation state is independent per window.
 *
 **********************************/
#ifndef BIBLEWINDOW_H
#define BIBLEWINDOW_H

#include "defaultbiblesettings.h"
#include "resourceregistry.h"
#include "xmlreader.h"

#include <QWidget>

class QComboBox;
class QPushButton;
class QTextEdit;
class ZoomController;

class BibleWindow : public QWidget
{
    Q_OBJECT

public:
    explicit BibleWindow(QWidget *parent = nullptr);

    /** Opens a resource; bookKey empty = first book. */
    bool openResource(const BibleResource &resource, const QString &bookKey = QString(),
                      QString *error = nullptr);

    BibleResource resource() const;
    QList<BibleBook> books() const;
    QString currentBookKey() const;
    QString currentBookName() const;

    /** 1-based chapter index, 0 if none. */
    int currentChapter() const;
    /** 1-based verse number, 0 if none. */
    int currentVerse() const;
    int chapterCount() const;
    int verseCount(int chapter) const;

    bool showBook(const QString &bookKey, QString *error = nullptr);
    bool goToChapter(int chapter);
    bool goToVerse(int verse);
    bool goTo(const QString &bookKey, int chapter, int verse);

    DefaultBibleSettings::Passage passage() const;

    QTextEdit *textView() const;
    /** Independent zoom state of this window. */
    ZoomController *zoom() const;
    QComboBox *bookCombo() const;
    QComboBox *chapterCombo() const;
    QComboBox *verseCombo() const;

    /** Anchor names of the rendered document (for navigation and tests). */
    static QString chapterAnchor(int chapter);
    static QString verseAnchor(int chapter, int verse);

signals:
    void passageChanged();

private slots:
    void bookSelected(int index);
    void chapterSelected(int index);
    void verseSelected(int index);
    void search();

private:
    void populateChapters();
    void populateVerses();
    void applyLanguageFont();

    QTextEdit *m_view = nullptr;
    ZoomController *m_zoom = nullptr;
    QComboBox *m_search = nullptr;
    QPushButton *m_searchButton = nullptr;
    QComboBox *m_book = nullptr;
    QComboBox *m_chapter = nullptr;
    QComboBox *m_verse = nullptr;

    BibleResource m_resource;
    xmlReader::Format m_format = xmlReader::Format::Unknown;
    QList<BibleBook> m_books;
    QString m_bookKey;
    RenderedBook m_rendered;
};

#endif // BIBLEWINDOW_H

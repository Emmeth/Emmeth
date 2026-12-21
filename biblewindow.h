/*********************************
 *
 * biblewindow.h
 *
 * A read-only bible view with its own toolbar: resource, book,
 * chapter and verse selection, chapter stepping, zoom and search.
 * Every bible MDI window owns one instance, so resource, navigation
 * and zoom state are independent per window.
 *
 **********************************/
#ifndef BIBLEWINDOW_H
#define BIBLEWINDOW_H

#include "defaultbiblesettings.h"
#include "resourceregistry.h"
#include "xmlreader.h"

#include <QWidget>

class QAction;
class QComboBox;
class QLabel;
class QPushButton;
class QTextEdit;
class QToolBar;
class ZoomController;

class BibleWindow : public QWidget
{
    Q_OBJECT

public:
    /** How the passage was carried over by the last resource switch. */
    enum class ReferenceMatch {
        None,       ///< no switch yet
        Exact,      ///< same book, chapter and verse
        Chapter,    ///< verse not present: start of the same chapter
        Book,       ///< chapter not present: start of the same book
        Fallback    ///< book not present (or no passage): first book of the resource
    };
    Q_ENUM(ReferenceMatch)

    explicit BibleWindow(QWidget *parent = nullptr);

    /** Opens a resource; bookKey empty = first book. */
    bool openResource(const BibleResource &resource, const QString &bookKey = QString(),
                      QString *error = nullptr);

    /**
     * Replaces the resource shown in this window and keeps the current
     * passage if the target resource contains it (OSIS book id, chapter
     * number and verse number). Otherwise a valid passage of the target
     * is shown. Zoom is kept. On failure the window stays unchanged.
     */
    bool setResource(const BibleResource &resource, QString *error = nullptr);
    /** Same, looked up in the resource registry. */
    bool setResourceId(const QString &resourceId, QString *error = nullptr);
    ReferenceMatch lastReferenceMatch() const;

    BibleResource resource() const;
    QList<BibleBook> books() const;
    QString currentBookKey() const;
    QString currentBookName() const;
    /** OSIS id of the current book (empty if unknown). */
    QString currentOsisId() const;

    /** 1-based chapter index, 0 if none. */
    int currentChapter() const;
    /** Label (number) of the current chapter as printed in the resource. */
    QString currentChapterLabel() const;
    /** 1-based verse number, 0 if none. */
    int currentVerse() const;
    int chapterCount() const;
    int verseCount(int chapter) const;

    bool showBook(const QString &bookKey, QString *error = nullptr);
    bool goToChapter(int chapter);
    bool goToVerse(int verse);
    bool goTo(const QString &bookKey, int chapter, int verse);
    bool previousChapter();
    bool nextChapter();

    DefaultBibleSettings::Passage passage() const;

    QTextEdit *textView() const;
    /** Independent zoom state of this window. */
    ZoomController *zoom() const;
    QToolBar *toolBar() const;
    QComboBox *resourceCombo() const;
    QComboBox *bookCombo() const;
    QComboBox *chapterCombo() const;
    QComboBox *verseCombo() const;
    /** Inline information/error line (hidden when empty). */
    QLabel *messageLabel() const;

    /** Anchor names of the rendered document (for navigation and tests). */
    static QString chapterAnchor(int chapter);
    static QString verseAnchor(int chapter, int verse);

signals:
    void passageChanged();
    /** The window shows another resource (after setResource/openResource). */
    void resourceChanged(const QString &resourceId);

private slots:
    void resourceActivated(int index);
    void bookSelected(int index);
    void chapterSelected(int index);
    void verseSelected(int index);
    void search();
    void populateResources();
    void updateZoomControls();

private:
    struct Loaded
    {
        BibleResource resource;
        xmlReader::Format format = xmlReader::Format::Unknown;
        QList<BibleBook> books;
        QString bookKey;
        RenderedBook rendered;
    };

    bool loadResource(const BibleResource &resource, Loaded *loaded, QString *error) const;
    bool renderInto(Loaded *loaded, const QString &bookKey, QString *error) const;
    void commit(const Loaded &loaded);
    void applyRendered(const QString &bookKey, const RenderedBook &rendered);
    int bookIndex() const;
    void populateChapters();
    void populateVerses();
    void updateNavigationActions();
    void applyLanguageFont();
    void showMessage(const QString &text, bool error);

    QToolBar *m_toolBar = nullptr;
    QTextEdit *m_view = nullptr;
    ZoomController *m_zoom = nullptr;
    QComboBox *m_resourceCombo = nullptr;
    QComboBox *m_search = nullptr;
    QPushButton *m_searchButton = nullptr;
    QComboBox *m_book = nullptr;
    QComboBox *m_chapter = nullptr;
    QComboBox *m_verse = nullptr;
    QAction *m_previousChapter = nullptr;
    QAction *m_nextChapter = nullptr;
    QAction *m_zoomOut = nullptr;
    QAction *m_zoomIn = nullptr;
    QAction *m_zoomReset = nullptr;
    QLabel *m_zoomLabel = nullptr;
    QLabel *m_message = nullptr;

    BibleResource m_resource;
    xmlReader::Format m_format = xmlReader::Format::Unknown;
    QList<BibleBook> m_books;
    QString m_bookKey;
    RenderedBook m_rendered;
    ReferenceMatch m_lastMatch = ReferenceMatch::None;
};

#endif // BIBLEWINDOW_H

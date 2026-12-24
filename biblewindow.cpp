/*********************************
 *
 * biblewindow.cpp
 *
 * A read-only bible view with its own toolbar and navigation.
 *
 **********************************/
#include "biblewindow.h"
#include "iconmanager.h"
#include "zoomcontroller.h"

#include <QAction>
#include <QComboBox>
#include <QFontDatabase>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QTextEdit>
#include <QToolBar>
#include <QVBoxLayout>

namespace {

QComboBox *createCombo(QWidget *parent, const QString &name, const QString &toolTip)
{
    auto *combo = new QComboBox(parent);
    combo->setObjectName(name);
    combo->setToolTip(toolTip);
    combo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    return combo;
}

QString shortcutHint(const QString &text, QKeySequence::StandardKey key)
{
    const QList<QKeySequence> keys = QKeySequence::keyBindings(key);
    return keys.isEmpty() ? text
                          : QStringLiteral("%1 (%2)").arg(text, keys.first().toString(QKeySequence::NativeText));
}

} // namespace

BibleWindow::BibleWindow(QWidget *parent)
    : QWidget(parent)
{
    m_view = new QTextEdit(this);
    m_view->setReadOnly(true);
    m_view->setUndoRedoEnabled(false);
    m_zoom = new ZoomController(m_view);

    m_toolBar = new QToolBar(tr("Bible"), this);
    m_toolBar->setObjectName(QStringLiteral("bibleToolBar"));
    m_toolBar->setIconSize(QSize(IconManager::toolbarIconSize(), IconManager::toolbarIconSize()));
    m_toolBar->setLayoutDirection(Qt::LeftToRight);     // also for Hebrew texts

    // Resource
    m_resourceCombo = createCombo(this, QStringLiteral("resourceCombo"), tr("Bible"));
    m_resourceCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_resourceCombo->setMinimumContentsLength(14);
    m_toolBar->addWidget(m_resourceCombo);
    m_toolBar->addSeparator();

    // Passage
    m_book = createCombo(this, QStringLiteral("bookCombo"), tr("Book"));
    m_chapter = createCombo(this, QStringLiteral("chapterCombo"), tr("Chapter"));
    m_verse = createCombo(this, QStringLiteral("verseCombo"), tr("Verse"));
    m_toolBar->addWidget(m_book);
    m_toolBar->addWidget(m_chapter);
    m_toolBar->addWidget(m_verse);

    m_previousChapter = m_toolBar->addAction(tr("Previous Chapter"), this, &BibleWindow::previousChapter);
    m_previousChapter->setObjectName(QStringLiteral("actionPreviousChapter"));
    IconManager::instance()->bind(m_previousChapter, QStringLiteral("chevron-left"));
    m_nextChapter = m_toolBar->addAction(tr("Next Chapter"), this, &BibleWindow::nextChapter);
    m_nextChapter->setObjectName(QStringLiteral("actionNextChapter"));
    IconManager::instance()->bind(m_nextChapter, QStringLiteral("chevron-right"));
    m_toolBar->addSeparator();

    // Zoom of this window
    m_zoomOut = m_toolBar->addAction(tr("Zoom Out"), m_zoom, &ZoomController::zoomOut);
    m_zoomOut->setObjectName(QStringLiteral("actionBibleZoomOut"));
    m_zoomOut->setToolTip(shortcutHint(tr("Zoom Out"), QKeySequence::ZoomOut));
    IconManager::instance()->bind(m_zoomOut, QStringLiteral("zoom-out"));

    m_zoomLabel = new QLabel(this);
    m_zoomLabel->setObjectName(QStringLiteral("zoomPercentLabel"));
    m_zoomLabel->setToolTip(tr("Zoom of this window"));
    m_zoomLabel->setAlignment(Qt::AlignCenter);
    m_zoomLabel->setMinimumWidth(m_zoomLabel->fontMetrics().horizontalAdvance(QStringLiteral("3000%")));
    m_toolBar->addWidget(m_zoomLabel);

    m_zoomIn = m_toolBar->addAction(tr("Zoom In"), m_zoom, &ZoomController::zoomIn);
    m_zoomIn->setObjectName(QStringLiteral("actionBibleZoomIn"));
    m_zoomIn->setToolTip(shortcutHint(tr("Zoom In"), QKeySequence::ZoomIn));
    IconManager::instance()->bind(m_zoomIn, QStringLiteral("zoom-in"));

    m_zoomReset = m_toolBar->addAction(tr("100%"), m_zoom, &ZoomController::resetZoom);
    m_zoomReset->setObjectName(QStringLiteral("actionBibleZoomReset"));
    m_zoomReset->setToolTip(tr("Reset Zoom (%1)").arg(QKeySequence(Qt::CTRL | Qt::Key_0)
                                                          .toString(QKeySequence::NativeText)));
    m_toolBar->addSeparator();

    // Search in the current book
    m_search = new QComboBox(this);
    m_search->setObjectName(QStringLiteral("searchCombo"));
    m_search->setEditable(true);
    m_search->setMinimumContentsLength(12);
    m_search->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_search->lineEdit()->setPlaceholderText(tr("Search in this book"));
    m_toolBar->addWidget(m_search);
    m_searchButton = new QPushButton(tr("&Search"), this);
    IconManager::instance()->bind(m_searchButton, QStringLiteral("search"));
    m_toolBar->addWidget(m_searchButton);

    m_message = new QLabel(this);
    m_message->setObjectName(QStringLiteral("bibleMessage"));
    m_message->setWordWrap(true);
    m_message->setFrameShape(QFrame::StyledPanel);
    m_message->setContentsMargins(6, 3, 6, 3);
    m_message->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_message->hide();

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_toolBar);
    layout->addWidget(m_message);
    layout->addWidget(m_view);

    connect(m_resourceCombo, &QComboBox::activated, this, &BibleWindow::resourceActivated);
    connect(m_book, &QComboBox::currentIndexChanged, this, &BibleWindow::bookSelected);
    connect(m_chapter, &QComboBox::currentIndexChanged, this, &BibleWindow::chapterSelected);
    connect(m_verse, &QComboBox::currentIndexChanged, this, &BibleWindow::verseSelected);
    connect(m_searchButton, &QPushButton::clicked, this, &BibleWindow::search);
    connect(m_search->lineEdit(), &QLineEdit::returnPressed, this, &BibleWindow::search);
    connect(m_zoom, &ZoomController::zoomChanged, this, &BibleWindow::updateZoomControls);
    connect(ResourceRegistry::instance(), &ResourceRegistry::resourcesChanged,
            this, &BibleWindow::populateResources);

    populateResources();
    updateZoomControls();
    updateNavigationActions();
    setMinimumSize(300, 300);
}

QString BibleWindow::chapterAnchor(int chapter)
{
    return QStringLiteral("ch_%1").arg(chapter);
}

QString BibleWindow::verseAnchor(int chapter, int verse)
{
    return QStringLiteral("c%1_v%2").arg(chapter).arg(verse);
}

// ---------------------------------------------------------------- loading

bool BibleWindow::loadResource(const BibleResource &resource, Loaded *loaded, QString *error) const
{
    if(!resource.isValid() || !resource.isAvailable()){
        if(error){
            *error = resource.isValid()
                ? tr("%1 is not available (%2).").arg(resource.displayName(), resource.path)
                : tr("The bible resource is not available.");
        }
        return false;
    }
    const xmlReader::Format format = xmlReader::formatFromName(resource.format);
    if(format == xmlReader::Format::Unknown){
        if(error)
            *error = tr("The format of %1 is not supported.").arg(resource.displayName());
        return false;
    }
    const QList<BibleBook> books = xmlReader::readBooks(resource.path, format);
    if(books.isEmpty()){
        if(error)
            *error = tr("No books found in %1.").arg(resource.displayName());
        return false;
    }
    loaded->resource = resource;
    loaded->format = format;
    loaded->books = books;
    return true;
}

bool BibleWindow::renderInto(Loaded *loaded, const QString &bookKey, QString *error) const
{
    RenderedBook rendered = xmlReader::renderBook(loaded->resource.path, loaded->format, bookKey);
    if(!rendered.isValid()){
        if(error)
            *error = rendered.error.isEmpty() ? tr("The book is empty.") : rendered.error;
        return false;
    }
    loaded->bookKey = bookKey;
    loaded->rendered = rendered;
    return true;
}

void BibleWindow::commit(const Loaded &loaded)
{
    m_resource = loaded.resource;
    m_format = loaded.format;
    m_books = loaded.books;
    m_bookKey.clear();
    {
        const QSignalBlocker blocker(m_book);
        m_book->clear();
        for(const BibleBook &book : std::as_const(m_books))
            m_book->addItem(book.name, book.key);
    }
    populateResources();
    applyLanguageFont();
    applyRendered(loaded.bookKey, loaded.rendered);
    emit resourceChanged(m_resource.id);
}

bool BibleWindow::openResource(const BibleResource &resource, const QString &bookKey, QString *error)
{
    Loaded loaded;
    if(!loadResource(resource, &loaded, error))
        return false;

    QString key = loaded.books.first().key;
    for(const BibleBook &book : std::as_const(loaded.books))
        if(book.key == bookKey)
            key = bookKey;
    if(!renderInto(&loaded, key, error))
        return false;

    commit(loaded);
    showMessage(QString(), false);
    emit passageChanged();
    return true;
}

bool BibleWindow::setResourceId(const QString &resourceId, QString *error)
{
    const BibleResource resource = ResourceRegistry::instance()->resource(resourceId);
    if(!resource.isValid()){
        const QString message = tr("The bible \u201c%1\u201d is not available.").arg(resourceId);
        if(error)
            *error = message;
        showMessage(message, true);
        populateResources();
        return false;
    }
    return setResource(resource, error);
}

bool BibleWindow::setResource(const BibleResource &resource, QString *error)
{
    QString message;
    Loaded loaded;
    if(!loadResource(resource, &loaded, &message)){
        if(error)
            *error = message;
        showMessage(tr("Cannot switch the bible: %1").arg(message), true);
        populateResources();        // restore the selection of the current resource
        return false;
    }

    // Passage to carry over (no versification mapping: book, chapter
    // number and verse number must exist in the target).
    const QString osisId = currentOsisId();
    const QString chapterLabel = currentChapterLabel();
    const int verse = currentVerse();
    const QString previous = m_resource.isValid()
        ? QStringLiteral("%1 %2:%3").arg(currentBookName(), chapterLabel).arg(verse) : QString();

    QString targetKey;
    if(!osisId.isEmpty()){
        for(const BibleBook &book : std::as_const(loaded.books))
            if(book.osisId == osisId)
                targetKey = book.key;
    }
    ReferenceMatch match = targetKey.isEmpty() ? ReferenceMatch::Fallback : ReferenceMatch::Book;
    if(targetKey.isEmpty())
        targetKey = loaded.books.first().key;

    if(!renderInto(&loaded, targetKey, &message)){
        // The matching book cannot be rendered: try the first book.
        if(targetKey == loaded.books.first().key
           || !renderInto(&loaded, loaded.books.first().key, &message)){
            if(error)
                *error = message;
            showMessage(tr("Cannot switch the bible: %1").arg(message), true);
            populateResources();
            return false;
        }
        match = ReferenceMatch::Fallback;
    }

    int targetChapter = 1;
    int targetVerse = 1;
    if(match == ReferenceMatch::Book){
        const int chapterIndex = loaded.rendered.chapters.indexOf(chapterLabel);
        if(chapterIndex >= 0){
            targetChapter = chapterIndex + 1;
            match = ReferenceMatch::Chapter;
            if(verse >= 1 && verse <= loaded.rendered.verseCounts.value(chapterIndex)){
                targetVerse = verse;
                match = ReferenceMatch::Exact;
            }
        }
    }

    commit(loaded);
    m_lastMatch = match;
    // Always position explicitly: setHtml() keeps the old scroll offset.
    goToChapter(targetChapter);
    goToVerse(targetVerse);

    if(match == ReferenceMatch::Exact || previous.isEmpty()){
        showMessage(QString(), false);
    } else {
        const QString now = QStringLiteral("%1 %2:%3").arg(currentBookName(), currentChapterLabel())
                                .arg(currentVerse());
        showMessage(tr("%1 is not available in %2. Showing %3.")
                        .arg(previous, m_resource.abbreviation.isEmpty() ? m_resource.title
                                                                          : m_resource.abbreviation,
                             now), false);
    }
    emit passageChanged();
    return true;
}

BibleWindow::ReferenceMatch BibleWindow::lastReferenceMatch() const
{
    return m_lastMatch;
}

void BibleWindow::populateResources()
{
    const QSignalBlocker blocker(m_resourceCombo);
    m_resourceCombo->clear();
    const QList<BibleResource> resources = ResourceRegistry::instance()->resources();
    for(const BibleResource &resource : resources){
        m_resourceCombo->addItem(resource.displayName(), resource.id);
        m_resourceCombo->setItemData(m_resourceCombo->count() - 1, resource.path, Qt::ToolTipRole);
    }
    if(m_resource.isValid()){
        int index = m_resourceCombo->findData(m_resource.id);
        if(index < 0){
            // Opened directly from a file, not (or no longer) registered.
            m_resourceCombo->addItem(m_resource.displayName(), m_resource.id);
            index = m_resourceCombo->count() - 1;
        }
        m_resourceCombo->setCurrentIndex(index);
    } else {
        m_resourceCombo->setCurrentIndex(-1);
    }
    m_resourceCombo->setEnabled(m_resourceCombo->count() > 0);
}

void BibleWindow::resourceActivated(int index)
{
    const QString id = m_resourceCombo->itemData(index).toString();
    if(id.isEmpty() || id == m_resource.id)
        return;
    setResourceId(id);
}

void BibleWindow::applyLanguageFont()
{
    QFont font = m_view->font();
    const QStringList families = QFontDatabase::families();
    if(m_resource.language == QLatin1String("he") && families.contains(QStringLiteral("SBL Hebrew")))
        font.setFamily(QStringLiteral("SBL Hebrew"));
    else if(m_resource.language == QLatin1String("grc") && families.contains(QStringLiteral("SBL Greek")))
        font.setFamily(QStringLiteral("SBL Greek"));
    else
        font.setFamily(QFont().family());
    font.setPointSize(16);
    m_view->setFont(font);
    m_zoom->reapply();
}

void BibleWindow::showMessage(const QString &text, bool error)
{
    if(text.isEmpty()){
        m_message->clear();
        m_message->hide();
        return;
    }
    QPalette palette = m_message->palette();
    palette.setColor(QPalette::WindowText, error ? QColor(0xC0, 0x39, 0x2B)
                                                 : QWidget::palette().color(QPalette::WindowText));
    m_message->setPalette(palette);
    m_message->setProperty("error", error);
    m_message->setText(text);
    m_message->show();
}

// ------------------------------------------------------------- navigation

bool BibleWindow::showBook(const QString &bookKey, QString *error)
{
    if(!m_resource.isValid()){
        if(error)
            *error = tr("No bible is open.");
        return false;
    }
    Loaded loaded;
    loaded.resource = m_resource;
    loaded.format = m_format;
    if(!renderInto(&loaded, bookKey, error))
        return false;
    applyRendered(bookKey, loaded.rendered);
    emit passageChanged();
    return true;
}

void BibleWindow::applyRendered(const QString &bookKey, const RenderedBook &rendered)
{
    m_rendered = rendered;
    m_bookKey = bookKey;

    // Hebrew is laid out right to left; this also moves the scroll bar
    // to the left side. The toolbar keeps its own direction.
    m_view->setLayoutDirection(m_rendered.rightToLeft ? Qt::RightToLeft : Qt::LeftToRight);
    m_view->setHtml(m_rendered.html);
    m_view->document()->setModified(false);
    // A new book starts at its beginning (setHtml() keeps the scroll offset,
    // and the zoom controller would restore the old relative position).
    m_view->verticalScrollBar()->setValue(0);
    m_zoom->reapply();
    m_view->verticalScrollBar()->setValue(0);

    {
        const QSignalBlocker blocker(m_book);
        m_book->setCurrentIndex(m_book->findData(bookKey));
    }
    populateChapters();
    setWindowTitle(QStringLiteral("%1 \u2013 %2").arg(m_resource.displayName(), currentBookName()));
}

void BibleWindow::populateChapters()
{
    {
        const QSignalBlocker blocker(m_chapter);
        m_chapter->clear();
        for(const QString &chapter : std::as_const(m_rendered.chapters))
            m_chapter->addItem(chapter);
        m_chapter->setCurrentIndex(m_rendered.chapters.isEmpty() ? -1 : 0);
    }
    populateVerses();
}

void BibleWindow::populateVerses()
{
    {
        const QSignalBlocker blocker(m_verse);
        m_verse->clear();
        const int count = verseCount(currentChapter());
        for(int verse = 1; verse <= count; ++verse)
            m_verse->addItem(QString::number(verse));
        m_verse->setCurrentIndex(count > 0 ? 0 : -1);
    }
    updateNavigationActions();
}

void BibleWindow::updateNavigationActions()
{
    const int book = bookIndex();
    m_previousChapter->setEnabled(book >= 0 && (currentChapter() > 1 || book > 0));
    m_nextChapter->setEnabled(book >= 0 && (currentChapter() < chapterCount() || book < m_books.size() - 1));
}

void BibleWindow::updateZoomControls()
{
    const int percent = m_zoom->zoom();
    m_zoomLabel->setText(QStringLiteral("%1%").arg(percent));
    m_zoomOut->setEnabled(percent > ZoomController::MinimumZoom);
    m_zoomIn->setEnabled(percent < ZoomController::MaximumZoom);
    m_zoomReset->setEnabled(percent != ZoomController::DefaultZoom);
}

int BibleWindow::bookIndex() const
{
    for(int i = 0; i < m_books.size(); ++i)
        if(m_books.at(i).key == m_bookKey)
            return i;
    return -1;
}

BibleResource BibleWindow::resource() const          { return m_resource; }
QList<BibleBook> BibleWindow::books() const          { return m_books; }
QString BibleWindow::currentBookKey() const          { return m_bookKey; }
QTextEdit *BibleWindow::textView() const             { return m_view; }
ZoomController *BibleWindow::zoom() const            { return m_zoom; }
QToolBar *BibleWindow::toolBar() const               { return m_toolBar; }
QComboBox *BibleWindow::resourceCombo() const        { return m_resourceCombo; }
QComboBox *BibleWindow::bookCombo() const            { return m_book; }
QComboBox *BibleWindow::chapterCombo() const         { return m_chapter; }
QComboBox *BibleWindow::verseCombo() const           { return m_verse; }
QLabel *BibleWindow::messageLabel() const            { return m_message; }
int BibleWindow::chapterCount() const                { return m_rendered.chapters.size(); }

QString BibleWindow::currentBookName() const
{
    const int index = bookIndex();
    return index >= 0 ? m_books.at(index).name : QString();
}

QString BibleWindow::currentOsisId() const
{
    const int index = bookIndex();
    return index >= 0 ? m_books.at(index).osisId : QString();
}

int BibleWindow::currentChapter() const
{
    return m_chapter->currentIndex() + 1;
}

QString BibleWindow::currentChapterLabel() const
{
    return m_rendered.chapters.value(currentChapter() - 1);
}

int BibleWindow::currentVerse() const
{
    return m_verse->currentIndex() + 1;
}

int BibleWindow::verseCount(int chapter) const
{
    return m_rendered.verseCounts.value(chapter - 1, 0);
}

bool BibleWindow::goToChapter(int chapter)
{
    if(chapter < 1 || chapter > chapterCount())
        return false;
    {
        const QSignalBlocker blocker(m_chapter);
        m_chapter->setCurrentIndex(chapter - 1);
    }
    populateVerses();
    m_view->scrollToAnchor(chapterAnchor(chapter));
    emit passageChanged();
    return true;
}

bool BibleWindow::goToVerse(int verse)
{
    const int chapter = currentChapter();
    if(verse < 1 || verse > verseCount(chapter))
        return false;
    {
        const QSignalBlocker blocker(m_verse);
        m_verse->setCurrentIndex(verse - 1);
    }
    m_view->scrollToAnchor(verseAnchor(chapter, verse));
    emit passageChanged();
    return true;
}

bool BibleWindow::goTo(const QString &bookKey, int chapter, int verse)
{
    if(!bookKey.isEmpty() && bookKey != m_bookKey && !showBook(bookKey))
        return false;
    if(chapter > 0 && !goToChapter(chapter))
        return false;
    if(verse > 0 && !goToVerse(verse))
        return false;
    return true;
}

bool BibleWindow::previousChapter()
{
    const int chapter = currentChapter();
    if(chapter > 1)
        return goToChapter(chapter - 1);
    const int book = bookIndex();
    if(book <= 0 || !showBook(m_books.at(book - 1).key))
        return false;
    return goToChapter(chapterCount());
}

bool BibleWindow::nextChapter()
{
    const int chapter = currentChapter();
    if(chapter < chapterCount())
        return goToChapter(chapter + 1);
    const int book = bookIndex();
    if(book < 0 || book + 1 >= m_books.size())
        return false;
    return showBook(m_books.at(book + 1).key);
}

DefaultBibleSettings::Passage BibleWindow::passage() const
{
    DefaultBibleSettings::Passage passage;
    passage.resourceId = m_resource.id;
    passage.bookKey = m_bookKey;
    passage.chapter = currentChapter();
    passage.verse = currentVerse();
    return passage;
}

void BibleWindow::bookSelected(int index)
{
    const QString key = m_book->itemData(index).toString();
    if(!key.isEmpty() && key != m_bookKey)
        showBook(key);
}

void BibleWindow::chapterSelected(int index)
{
    goToChapter(index + 1);
}

void BibleWindow::verseSelected(int index)
{
    goToVerse(index + 1);
}

void BibleWindow::search()
{
    const QString text = m_search->currentText();
    if(text.isEmpty())
        return;
    if(!m_view->find(text)){
        // Wrap around once.
        m_view->moveCursor(QTextCursor::Start);
        m_view->find(text);
    }
}

/*********************************
 *
 * biblewindow.cpp
 *
 * A read-only bible view with its own navigation.
 *
 **********************************/
#include "biblewindow.h"
#include "zoomcontroller.h"

#include <QComboBox>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTextEdit>
#include <QVBoxLayout>

BibleWindow::BibleWindow(QWidget *parent)
    : QWidget(parent)
{
    m_search = new QComboBox(this);
    m_search->setEditable(true);
    m_search->setMinimumContentsLength(20);
    m_search->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_search->lineEdit()->setPlaceholderText(tr("Search in this book"));

    m_searchButton = new QPushButton(tr("&Search"), this);

    m_book = new QComboBox(this);
    m_book->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    m_book->setToolTip(tr("Book"));
    m_chapter = new QComboBox(this);
    m_chapter->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    m_chapter->setToolTip(tr("Chapter"));
    m_verse = new QComboBox(this);
    m_verse->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    m_verse->setToolTip(tr("Verse"));

    auto *navigation = new QHBoxLayout;
    navigation->addWidget(m_search);
    navigation->addWidget(m_searchButton);
    navigation->addWidget(m_book);
    navigation->addWidget(m_chapter);
    navigation->addWidget(m_verse);
    navigation->addStretch();

    m_view = new QTextEdit(this);
    m_view->setReadOnly(true);
    m_view->setUndoRedoEnabled(false);
    m_zoom = new ZoomController(m_view);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(navigation);
    layout->addWidget(m_view);

    connect(m_book, &QComboBox::currentIndexChanged, this, &BibleWindow::bookSelected);
    connect(m_chapter, &QComboBox::currentIndexChanged, this, &BibleWindow::chapterSelected);
    connect(m_verse, &QComboBox::currentIndexChanged, this, &BibleWindow::verseSelected);
    connect(m_searchButton, &QPushButton::clicked, this, &BibleWindow::search);
    connect(m_search->lineEdit(), &QLineEdit::returnPressed, this, &BibleWindow::search);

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

bool BibleWindow::openResource(const BibleResource &resource, const QString &bookKey, QString *error)
{
    if(!resource.isValid() || !resource.isAvailable()){
        if(error)
            *error = tr("The bible resource is not available.");
        return false;
    }

    const xmlReader::Format format = xmlReader::formatFromName(resource.format);
    const QList<BibleBook> books = xmlReader::readBooks(resource.path, format);
    if(books.isEmpty()){
        if(error)
            *error = tr("No books found in %1.").arg(resource.displayName());
        return false;
    }

    m_resource = resource;
    m_format = format;
    m_books = books;
    m_bookKey.clear();

    {
        const QSignalBlocker blocker(m_book);
        m_book->clear();
        for(const BibleBook &book : std::as_const(m_books))
            m_book->addItem(book.name, book.key);
    }

    applyLanguageFont();
    setWindowTitle(resource.displayName());

    QString key = bookKey;
    bool known = false;
    for(const BibleBook &book : std::as_const(m_books))
        known |= (book.key == key);
    if(!known)
        key = m_books.first().key;
    return showBook(key, error);
}

void BibleWindow::applyLanguageFont()
{
    QFont font = m_view->font();
    const QStringList families = QFontDatabase::families();
    if(m_resource.language == QLatin1String("he") && families.contains(QStringLiteral("SBL Hebrew")))
        font.setFamily(QStringLiteral("SBL Hebrew"));
    else if(m_resource.language == QLatin1String("grc") && families.contains(QStringLiteral("SBL Greek")))
        font.setFamily(QStringLiteral("SBL Greek"));
    font.setPointSize(16);
    m_view->setFont(font);
    m_zoom->reapply();
}

bool BibleWindow::showBook(const QString &bookKey, QString *error)
{
    RenderedBook rendered = xmlReader::renderBook(m_resource.path, m_format, bookKey);
    if(!rendered.isValid()){
        if(error)
            *error = rendered.error;
        return false;
    }

    m_rendered = rendered;
    m_bookKey = bookKey;

    // Hebrew is laid out right to left; this also moves the scroll bar
    // to the left side.
    m_view->setLayoutDirection(m_rendered.rightToLeft ? Qt::RightToLeft : Qt::LeftToRight);
    m_view->setHtml(m_rendered.html);
    m_view->document()->setModified(false);
    m_zoom->reapply();

    {
        const QSignalBlocker blocker(m_book);
        m_book->setCurrentIndex(m_book->findData(bookKey));
    }
    populateChapters();
    setWindowTitle(QStringLiteral("%1 \u2013 %2").arg(m_resource.displayName(), currentBookName()));
    emit passageChanged();
    return true;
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
    const QSignalBlocker blocker(m_verse);
    m_verse->clear();
    const int count = verseCount(currentChapter());
    for(int verse = 1; verse <= count; ++verse)
        m_verse->addItem(QString::number(verse));
    m_verse->setCurrentIndex(count > 0 ? 0 : -1);
}

BibleResource BibleWindow::resource() const          { return m_resource; }
QList<BibleBook> BibleWindow::books() const          { return m_books; }
QString BibleWindow::currentBookKey() const          { return m_bookKey; }
QTextEdit *BibleWindow::textView() const             { return m_view; }
ZoomController *BibleWindow::zoom() const            { return m_zoom; }
QComboBox *BibleWindow::bookCombo() const            { return m_book; }
QComboBox *BibleWindow::chapterCombo() const         { return m_chapter; }
QComboBox *BibleWindow::verseCombo() const           { return m_verse; }
int BibleWindow::chapterCount() const                { return m_rendered.chapters.size(); }

QString BibleWindow::currentBookName() const
{
    for(const BibleBook &book : m_books)
        if(book.key == m_bookKey)
            return book.name;
    return QString();
}

int BibleWindow::currentChapter() const
{
    return m_chapter->currentIndex() + 1;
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

#ifndef XMLREADER_H
#define XMLREADER_H
#include <QFile>
#include <QXmlStreamReader>
#include <QString>
#include <QStringList>
#include <QList>

/** One book of a bible resource. */
struct BibleBook
{
    QString key;        ///< stable key inside the resource (file name or book id)
    QString name;       ///< display name
    QString file;       ///< file containing the book
    QString osisId;     ///< canonical OSIS book id ("Gen", "Matt"); empty if unknown
    bool oldTestament = false;
    bool newTestament = false;
};

/** A rendered book: HTML with ch_N / cN_vM anchors plus navigation data. */
struct RenderedBook
{
    QString html;
    QStringList chapters;       ///< chapter labels in document order
    QList<int> verseCounts;     ///< number of verses per chapter (same order)
    bool rightToLeft = false;
    QString error;
    bool isValid() const { return error.isEmpty() && !html.isEmpty(); }
};


/**
 * @brief
 *
 */
class xmlReader
{
public:
    /**
     * @brief
     *
     */
    xmlReader();
    /**
     * @brief
     *
     */
    ~xmlReader();
    /**
     * @brief
     *
     * @param fileName
     * @return QString
     */
    QString load(QString fileName);
    /**
     * @brief
     *
     * @param fileName
     * @return QString
     */
    QString loadInfo(QString fileName);
    /**
     * @brief
     *
     * @param fileName
     * @return bool
     */
    bool validate(QString fileName);
    /**
     * @brief
     *
     * @param fileName
     * @return QStringList
     */
    QStringList readChapterVerses(QString fileName);
    /**
     * @brief
     *
     * @param fileName
     * @return QString
     */
    QString readBookTitle(QString fileName);

    /* ---- Format aware API (no GUI dependencies) ------------------ */

    enum class Format {
        Unknown,
        TanachXml,      ///< Tanach.us XML, one file per book (file or directory)
        SblgntXml,      ///< SBLGNT native XML (<sblgnt><book id>)
        SimpleBibleXml, ///< <bible abbrev name><book num><chapter num><verse num>
        ZefaniaXml      ///< Zefania XML 2005/2009 (<XMLBIBLE><BIBLEBOOK><CHAPTER><VERS>)
    };

    static QString formatName(Format format);
    static Format formatFromName(const QString &name);

    /** Detects the format of a file or a Tanach-XML directory. */
    static Format detectFormat(const QString &path);

    /** Name of the root element of an XML file (empty on error). */
    static QString rootElement(const QString &fileName);

    /** Books of a resource in canonical order. */
    static QList<BibleBook> readBooks(const QString &path, Format format);

    /** Renders one book (bookKey from readBooks, empty = first book). */
    static RenderedBook renderBook(const QString &path, Format format, const QString &bookKey = QString());

    /** OSIS book id classification and English names. */
    static bool isOldTestamentBook(const QString &osisId);
    static bool isNewTestamentBook(const QString &osisId);
    static QString osisBookName(const QString &osisId);

    /**
     * Canonical OSIS id of a book key of the given format ("Genesis.xml",
     * SBLGNT "Mt", "<bible>" "Gen"); empty if the book is not known.
     * Used to keep the passage when switching between resources.
     */
    static QString osisIdForBook(Format format, const QString &bookKey);

    /**
     * Bibliographic reference of a resource for citations and printed
     * footers, built from the metadata of the file (TEI header of
     * Tanach.us, <title> of SBLGNT, name/abbrev of <bible>). Single line.
     */
    static QString bibliography(const QString &path, Format format);

private:
    static QList<BibleBook> readBookList(const QString &path, Format format);
    static RenderedBook renderTanachBook(const QString &fileName);
    static RenderedBook renderSblgntBook(const QString &fileName, const QString &bookKey);
    static RenderedBook renderSimpleBibleBook(const QString &fileName, const QString &bookKey);
    static RenderedBook renderZefaniaBook(const QString &fileName, const QString &bookKey);

    QXmlStreamReader xml; /**< TODO: describe */
};

#endif // XMLREADER_H

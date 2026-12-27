/*********************
 * xmlReader Library *
 * Benjamin Schnabel *
 * (c) 2015          *
 * The xmlReader is  *
 * based on QXMLStreamReader   *
 *********************/

#include "xmlreader.h"
#include <QFile>
#include <QXmlStreamReader>
#include <QDebug>
#include <QFileInfo>
#include <QIcon>
#include <QTextDocument>
#include <QVector>
#include "set"
#include <QDir>
#include <QHash>
#include <QRegularExpression>
//#include <QtXmlPatterns/QXmlSchema>
//#include <QtXmlPatterns/QXmlSchemaValidator>

#include "jsonparser.h"



xmlReader::xmlReader()
{

}

xmlReader::~xmlReader()
{

}

QString xmlReader::load(QString fileName){
    /******************
     * loads a xml file
     ******************
     *
     * Returns the parsed content or an error if the loading fails.
     */

    //try to load the file
    try {
        qDebug() << "Reading xml file: " << fileName;
        QFile xmlFile(fileName);
        if(!xmlFile.open(QIODevice::ReadOnly|QIODevice::Text)) {
            qDebug() << "Error opening file:" << fileName;
            return QString();
        }

        QXmlStreamReader xml;
        xml.setDevice(&xmlFile);

        if(xml.hasError() == true) {
            xml.raiseError("Error handling xml document");
            return QString();
        }

        //XXX qDebug() << "Encoding: " + xml.documentEncoding().toString();

        //TODO: read through the json parser.
        //XXX qDebug() << "jsonParser started...";
        //XXX jsonParser *jsonParse = new jsonParser();
        //XXX jsonParse->load(":/assets/xmlschemas/assets/xmlschemas/tanach-xml.json");

        QString result;
        QString chapterColor  = "#68C3A3";
        QString verseColor    = "#66CC99";
        QString parashahColor = "#6C7A89";
        int currentChapter = 0;

        xml.readNext();
        while(!xml.atEnd()){
            xml.readNextStartElement();
            if(xml.isStartElement()){

                if(xml.name()== "w"){
                    QString w = xml.readElementText(QXmlStreamReader::SkipChildElements);
                    result += w.remove("/");
                    if(!w.endsWith("־")){
                        result += " ";
                    }
                }

                //for tanach xml
                if(xml.name() == "c"){ //if chapter found, display it
                    QXmlStreamAttributes attr = xml.attributes();
                    result += "<a id=\"ch_";
                    result += attr.first().value().toString();
                    result += "\"><h1 dir=\"rtl\" style=\"color:";
                    result += chapterColor;
                    result += ";\">";
                    result += attr.first().value().toString();
                    result += "</h1></a>";
                    result += "\n";
                    currentChapter++;
                }

                //for tanach xml
                if(xml.name() == "v"){
                    QXmlStreamAttributes attr = xml.attributes();
                    result += "<a id=\"c";
                    result += QString::number(currentChapter) + "_v";
                    result += attr.first().value().toString();
                    result += "\"><b style=\"color:";
                    result += verseColor;
                    result += ";\">";
                    result += attr.first().value().toString();
                    result += "</b></a>";
                    result += " ";
                }

                //for tanach xml
                if(xml.name() == "pe"){
                    result += " <b style=\"color:";
                    result += parashahColor;
                    result += ";\">פ</b><br />";
                }
                if(xml.name() == "samekh"){
                    result += "<b style=\"color:";
                    result += parashahColor;
                    result += ";\">ס</b> ";
                }

                //for sblgnt
                if(xml.name()== "title"){
                    result += "<h1 style=\"color:"+chapterColor+"; \">" + xml.readElementText(QXmlStreamReader::SkipChildElements) + "</h1>";
                }
                if(xml.name()== "verse-number"){
                    result += "<a><b style=\"color:"+ verseColor +";\">"+ xml.readElementText(QXmlStreamReader::SkipChildElements)+"</b></a> ";
                }
                if(xml.name()== "w"){ //read without new line
                    result += xml.readElementText(QXmlStreamReader::SkipChildElements);
                }
                if(xml.name()== "suffix"){
                    result += xml.readElementText(QXmlStreamReader::SkipChildElements);
                }

            } else { xml.readNext();}
        }

        if (xml.hasError()) {
            // The parser has no GUI dependency; callers report errors.
            qDebug() << "Error string: " << xml.errorString();
            qDebug() << "Error: " << xml.error();
            return QString();
        }

        //qDebug() << "Result: " + result;
        xmlFile.close();
        qDebug() << "Reading done.";
        return result;


    } catch (...) { //FIXME: find right exception handler.
        qDebug() << "Error reading file: ";

        return QString();
    }

}

QString xmlReader::loadInfo(QString fileName){
    //book info, displays the additional content & information for a book
    qDebug() << "Load Info";

    //QFileInfo fi(fileName);
    qDebug() << fileName;
    QFile xmlFile(fileName);
    if(!xmlFile.open(QIODevice::ReadOnly|QIODevice::Text)) {
        qDebug() << "Error opening file:" << fileName;
        return QString();
    }

    QXmlStreamReader xml;
    xml.setDevice(&xmlFile);

    QString result;
    qDebug() << "Encoding: " + xml.documentEncoding().toString();

    while( !xml.atEnd() && !xml.hasError()){
        xml.readNext();

        //qDebug() << xml.name();
        //qDebug() << xml.tokenString().toUtf8();
        //qDebug() << xml.text().toString();
        //qDebug() << xml.tokenString();
        if(xml.isStartDocument()){
            if(xml.name() == "teiHeader"){
                //result += xml.name().toString();
                result += xml.readElementText();
                //qDebug() << xml.tokenString();

                //qDebug() << "teiHeader found.";
                //Debug() << xml.tokenString().toUtf8();
            }
        }
    }
    if(xml.hasError()){
        xml.raiseError();
        qDebug() << "Error in xml file";
    }
    return result;

}

bool xmlReader::validate(QString fileName){
    //validates a xml file
    bool result = false;
    //QXmlSchema schema;
    //schema.load(QUrl(fileName));

    //if ( schema.isValid() ) {
    //    QXmlSchemaValidator validator( schema );
    //    if ( validator.validate( QUrl(fileName) ) ) {
    //        qDebug() << "instance is valid";
    //        result = true;
    //    } else {
    //        qDebug() << "instance is invalid";
    //    }
    //} else {
    //    qDebug() << "schema is invalid";
    //}
    return result;

}

QStringList xmlReader::readChapterVerses(QString fileName){
    qDebug() << "reading chapter and verses";

    //QFileInfo fi(fileName);
    QFile xmlFile(fileName);
    if(!xmlFile.open(QIODevice::ReadOnly|QIODevice::Text)) {
        qDebug() << "Error opening file:" << fileName;
        return QStringList();
    }

    //initiate multiset
    std::multiset<QString> bookChapterVerses;


    QXmlStreamReader xml;
    xml.setDevice(&xmlFile);

    QStringList result;
    //QString resChapter;
    QString resVerse;

    while( !xml.atEnd() && !xml.hasError()){
        xml.readNext();
        if(xml.isStartElement()){
            // do processing
            if(xml.name() == "c"){
                QXmlStreamAttributes chapter = xml.attributes();
                //XXX qDebug() << "chapter: " + chapter.first().value().toString();
            }
            if(xml.name() == "v"){
                QXmlStreamAttributes verse = xml.attributes();
                //XXX qDebug() << "Verse: " + verse.first().value().toString();
                resVerse = verse.first().value().toString();
            }
        }
        if(xml.isEndElement()){
            if(xml.name() == "c"){
                result << resVerse;
            }
        }
    }

    if (xml.hasError()) {
        // do error handling
        xml.raiseError();
        qDebug() << xml.error();
    }

    qDebug() << result;
    return result;
}

QString xmlReader::readBookTitle(QString fileName){
    qDebug() << "reading book title";

    QFile xmlFile(fileName);
    if(!xmlFile.open(QIODevice::ReadOnly|QIODevice::Text)) {
        qDebug() << "Error opening file:" << fileName;
        return QString();
    }

    QXmlStreamReader xml;
    xml.setDevice(&xmlFile);

    QString result;

    while( !xml.atEnd() && !xml.hasError()){
        xml.readNext();
        if(xml.isStartElement()){
            // do processing
            if(xml.name() == "title"){
                QXmlStreamAttributes attr = xml.attributes();
                QString level = attr.value("level").toString();
                QString type = attr.value("type").toString();

                if((level == "a") && (type == "main")){
                    result = xml.readElementText();
                }else { xml.readElementText(QXmlStreamReader::SkipChildElements);}
            }
        }

    }

    if (xml.hasError()) {
        // do error handling
        xml.raiseError();
        qDebug() << xml.error();
    }

    qDebug() << "Book title result: " + result;
    return result;
}
/* ======================================================================
 * Format aware API
 * ====================================================================== */

namespace {

const QString kChapterColor = QStringLiteral("#68C3A3");
const QString kVerseColor   = QStringLiteral("#66CC99");
const QString kMarkerColor  = QStringLiteral("#6C7A89");
const QString kDirMarker    = QStringLiteral("\x01" "DIR" "\x01");
const QChar   kMaqaf(0x05BE);

struct OsisBook { const char *id; const char *name; };

const OsisBook kOldTestament[] = {
    {"Gen","Genesis"},{"Exod","Exodus"},{"Lev","Leviticus"},{"Num","Numbers"},
    {"Deut","Deuteronomy"},{"Josh","Joshua"},{"Judg","Judges"},{"Ruth","Ruth"},
    {"1Sam","1 Samuel"},{"2Sam","2 Samuel"},{"1Kgs","1 Kings"},{"2Kgs","2 Kings"},
    {"1Chr","1 Chronicles"},{"2Chr","2 Chronicles"},{"Ezra","Ezra"},{"Neh","Nehemiah"},
    {"Esth","Esther"},{"Job","Job"},{"Ps","Psalms"},{"Prov","Proverbs"},
    {"Eccl","Ecclesiastes"},{"Song","Song of Songs"},{"Isa","Isaiah"},{"Jer","Jeremiah"},
    {"Lam","Lamentations"},{"Ezek","Ezekiel"},{"Dan","Daniel"},{"Hos","Hosea"},
    {"Joel","Joel"},{"Amos","Amos"},{"Obad","Obadiah"},{"Jonah","Jonah"},
    {"Mic","Micah"},{"Nah","Nahum"},{"Hab","Habakkuk"},{"Zeph","Zephaniah"},
    {"Hag","Haggai"},{"Zech","Zechariah"},{"Mal","Malachi"}
};

const OsisBook kNewTestament[] = {
    {"Matt","Matthew"},{"Mark","Mark"},{"Luke","Luke"},{"John","John"},
    {"Acts","Acts"},{"Rom","Romans"},{"1Cor","1 Corinthians"},{"2Cor","2 Corinthians"},
    {"Gal","Galatians"},{"Eph","Ephesians"},{"Phil","Philippians"},{"Col","Colossians"},
    {"1Thess","1 Thessalonians"},{"2Thess","2 Thessalonians"},{"1Tim","1 Timothy"},
    {"2Tim","2 Timothy"},{"Titus","Titus"},{"Phlm","Philemon"},{"Heb","Hebrews"},
    {"Jas","James"},{"1Pet","1 Peter"},{"2Pet","2 Peter"},{"1John","1 John"},
    {"2John","2 John"},{"3John","3 John"},{"Jude","Jude"},{"Rev","Revelation"}
};

// File stems of the Tanach.us distribution in canonical (Tanach) order.
const char *const kTanachOrder[] = {
    "Genesis","Exodus","Leviticus","Numbers","Deuteronomy","Joshua","Judges",
    "Samuel_1","Samuel_2","Kings_1","Kings_2","Isaiah","Jeremiah","Ezekiel",
    "Hosea","Joel","Amos","Obadiah","Jonah","Micah","Nahum","Habakkuk",
    "Zephaniah","Haggai","Zechariah","Malachi","Psalms","Proverbs","Job",
    "Song_of_Songs","Ruth","Lamentations","Ecclesiastes","Esther","Daniel",
    "Ezra","Nehemiah","Chronicles_1","Chronicles_2"
};

// OSIS ids of kTanachOrder (same order).
const char *const kTanachOsis[] = {
    "Gen","Exod","Lev","Num","Deut","Josh","Judg",
    "1Sam","2Sam","1Kgs","2Kgs","Isa","Jer","Ezek",
    "Hos","Joel","Amos","Obad","Jonah","Mic","Nah","Hab",
    "Zeph","Hag","Zech","Mal","Ps","Prov","Job",
    "Song","Ruth","Lam","Eccl","Esth","Dan",
    "Ezra","Neh","1Chr","2Chr"
};
static_assert(sizeof(kTanachOsis) == sizeof(kTanachOrder), "Tanach tables differ");

// Protestant canon book numbers 1..66 → OSIS ids (Zefania bnumber attribute).
const char *const kProtestantOsis[] = {
    "Gen","Exod","Lev","Num","Deut","Josh","Judg","Ruth",
    "1Sam","2Sam","1Kgs","2Kgs","1Chr","2Chr","Ezra","Neh",
    "Esth","Job","Ps","Prov","Eccl","Song","Isa","Jer",
    "Lam","Ezek","Dan","Hos","Joel","Amos","Obad","Jonah",
    "Mic","Nah","Hab","Zeph","Hag","Zech","Mal",
    "Matt","Mark","Luke","John","Acts","Rom","1Cor","2Cor",
    "Gal","Eph","Phil","Col","1Thess","2Thess","1Tim","2Tim",
    "Titus","Phlm","Heb","Jas","1Pet","2Pet","1John","2John",
    "3John","Jude","Rev"
};

// Book ids of the SBLGNT XML edition and their OSIS ids.
const OsisBook kSblgntOsis[] = {
    {"Mt","Matt"},{"Mk","Mark"},{"Lu","Luke"},{"Jn","John"},{"Ac","Acts"},
    {"Ro","Rom"},{"1Co","1Cor"},{"2Co","2Cor"},{"Gal","Gal"},{"Eph","Eph"},
    {"Php","Phil"},{"Col","Col"},{"1Th","1Thess"},{"2Th","2Thess"},{"1Tim","1Tim"},
    {"2Tim","2Tim"},{"Tit","Titus"},{"Phm","Phlm"},{"Heb","Heb"},{"Jam","Jas"},
    {"1Pe","1Pet"},{"2Pe","2Pet"},{"1Jn","1John"},{"2Jn","2John"},{"3Jn","3John"},
    {"Jud","Jude"},{"Re","Rev"}
};

QString tanachDisplayName(QString stem)
{
    // "Samuel_1" -> "1 Samuel", "Song_of_Songs" -> "Song of Songs"
    const int underscore = stem.lastIndexOf(QLatin1Char('_'));
    if(underscore > 0){
        bool isNumber = false;
        stem.mid(underscore + 1).toInt(&isNumber);
        if(isNumber)
            stem = stem.mid(underscore + 1) + QLatin1Char(' ') + stem.left(underscore);
    }
    stem.replace(QLatin1Char('_'), QLatin1Char(' '));
    return stem;
}

bool isHebrewText(const QString &text)
{
    int hebrew = 0, letters = 0;
    for(const QChar c : text){
        if(!c.isLetter())
            continue;
        ++letters;
        if(c.unicode() >= 0x0590 && c.unicode() <= 0x05FF)
            ++hebrew;
    }
    return letters > 0 && hebrew * 2 > letters;
}

/** Appends character data, collapsing whitespace; no space after a maqaf. */
void appendText(QString &html, const QString &text)
{
    QString normalized = text;
    normalized.replace(QRegularExpression(QStringLiteral("\\s+")), QStringLiteral(" "));
    if(normalized.startsWith(QLatin1Char(' '))
       && (html.endsWith(kMaqaf) || html.endsWith(QLatin1Char(' '))))
        normalized.remove(0, 1);
    html += normalized.toHtmlEscaped();
}

QString chapterHeading(int index, const QString &label)
{
    const QString anchor = QStringLiteral("ch_%1").arg(index);
    return QStringLiteral("<h2%1 style=\"color:%2;\"><a name=\"%3\" id=\"%3\">%4</a></h2>")
        .arg(kDirMarker, kChapterColor, anchor, label.toHtmlEscaped());
}

QString verseAnchor(int chapterIndex, const QString &verse)
{
    const QString anchor = QStringLiteral("c%1_v%2").arg(chapterIndex).arg(verse);
    return QStringLiteral("<a name=\"%1\" id=\"%1\"><b style=\"color:%2;\">%3</b></a> ")
        .arg(anchor, kVerseColor, verse.toHtmlEscaped());
}

void finish(RenderedBook &book, QString html)
{
    book.html = html.replace(kDirMarker, book.rightToLeft ? QStringLiteral(" dir=\"rtl\" align=\"right\"")
                                                           : QString());
    if(book.html.isEmpty() && book.error.isEmpty())
        book.error = QObject::tr("The book contains no text.");
}

} // namespace

QString xmlReader::formatName(Format format)
{
    switch(format){
    case Format::TanachXml:      return QStringLiteral("tanach-xml");
    case Format::SblgntXml:      return QStringLiteral("sblgnt-xml");
    case Format::SimpleBibleXml: return QStringLiteral("bible-xml");
    case Format::ZefaniaXml:     return QStringLiteral("zefania-xml");
    case Format::Unknown:        break;
    }
    return QString();
}

xmlReader::Format xmlReader::formatFromName(const QString &name)
{
    if(name == QLatin1String("tanach-xml"))  return Format::TanachXml;
    if(name == QLatin1String("sblgnt-xml")) return Format::SblgntXml;
    if(name == QLatin1String("bible-xml"))  return Format::SimpleBibleXml;
    if(name == QLatin1String("zefania-xml")) return Format::ZefaniaXml;
    return Format::Unknown;
}

QString xmlReader::rootElement(const QString &fileName)
{
    QFile file(fileName);
    if(!file.open(QIODevice::ReadOnly))
        return QString();
    QXmlStreamReader xml(&file);
    while(!xml.atEnd()){
        if(xml.readNext() == QXmlStreamReader::StartElement)
            return xml.name().toString();
        if(xml.hasError())
            break;
    }
    return QString();
}

xmlReader::Format xmlReader::detectFormat(const QString &path)
{
    QFileInfo info(path);
    if(!info.exists() || !info.isReadable())
        return Format::Unknown;

    if(info.isDir()){
        const QDir dir(path);
        QStringList candidates;
        if(dir.exists(QStringLiteral("Genesis.xml")))
            candidates << dir.filePath(QStringLiteral("Genesis.xml"));
        const QStringList files = dir.entryList({QStringLiteral("*.xml")}, QDir::Files, QDir::Name);
        for(const QString &file : files)
            candidates << dir.filePath(file);
        for(int i = 0; i < candidates.size() && i < 5; ++i){
            if(rootElement(candidates.at(i)) == QLatin1String("Tanach"))
                return Format::TanachXml;
        }
        return Format::Unknown;
    }

    const QString root = rootElement(path);
    if(root == QLatin1String("Tanach"))
        return Format::TanachXml;
    if(root == QLatin1String("sblgnt"))
        return Format::SblgntXml;
    if(root == QLatin1String("bible"))
        return Format::SimpleBibleXml;
    if(root.compare(QLatin1String("XMLBIBLE"), Qt::CaseInsensitive) == 0)
        return Format::ZefaniaXml;
    return Format::Unknown;
}

bool xmlReader::isOldTestamentBook(const QString &osisId)
{
    for(const OsisBook &book : kOldTestament)
        if(osisId.compare(QLatin1String(book.id), Qt::CaseInsensitive) == 0)
            return true;
    return false;
}

bool xmlReader::isNewTestamentBook(const QString &osisId)
{
    for(const OsisBook &book : kNewTestament)
        if(osisId.compare(QLatin1String(book.id), Qt::CaseInsensitive) == 0)
            return true;
    return false;
}

QString xmlReader::osisBookName(const QString &osisId)
{
    for(const OsisBook &book : kOldTestament)
        if(osisId.compare(QLatin1String(book.id), Qt::CaseInsensitive) == 0)
            return QString::fromLatin1(book.name);
    for(const OsisBook &book : kNewTestament)
        if(osisId.compare(QLatin1String(book.id), Qt::CaseInsensitive) == 0)
            return QString::fromLatin1(book.name);
    return osisId;
}

QString xmlReader::osisIdForBook(Format format, const QString &bookKey)
{
    if(format == Format::ZefaniaXml){
        bool ok = false;
        int num = bookKey.toInt(&ok);
        if(ok && num >= 1 && num <= static_cast<int>(std::size(kProtestantOsis)))
            return QString::fromLatin1(kProtestantOsis[num - 1]);
        // bsname might already be an OSIS id
        for(const OsisBook &book : kOldTestament)
            if(bookKey.compare(QLatin1String(book.id), Qt::CaseInsensitive) == 0)
                return QString::fromLatin1(book.id);
        for(const OsisBook &book : kNewTestament)
            if(bookKey.compare(QLatin1String(book.id), Qt::CaseInsensitive) == 0)
                return QString::fromLatin1(book.id);
        return QString();
    }
    QString candidate = bookKey;
    if(format == Format::TanachXml){
        const QString stem = bookKey.endsWith(QLatin1String(".xml"), Qt::CaseInsensitive)
                                 ? bookKey.chopped(4) : bookKey;
        for(size_t i = 0; i < std::size(kTanachOrder); ++i)
            if(stem.compare(QLatin1String(kTanachOrder[i]), Qt::CaseInsensitive) == 0)
                return QString::fromLatin1(kTanachOsis[i]);
        return QString();
    }
    if(format == Format::SblgntXml){
        for(const OsisBook &book : kSblgntOsis)
            if(bookKey.compare(QLatin1String(book.id), Qt::CaseInsensitive) == 0)
                return QString::fromLatin1(book.name);
        // Fall through: some editions already use OSIS ids.
    }
    for(const OsisBook &book : kOldTestament)
        if(candidate.compare(QLatin1String(book.id), Qt::CaseInsensitive) == 0)
            return QString::fromLatin1(book.id);
    for(const OsisBook &book : kNewTestament)
        if(candidate.compare(QLatin1String(book.id), Qt::CaseInsensitive) == 0)
            return QString::fromLatin1(book.id);
    return QString();
}

namespace {

QString joinSentences(const QStringList &parts)
{
    QStringList cleaned;
    for(QString part : parts){
        part = part.simplified();
        while(part.endsWith(QLatin1Char('.')) || part.endsWith(QLatin1Char(',')))
            part.chop(1);
        if(!part.isEmpty() && !cleaned.contains(part))
            cleaned << part;
    }
    return cleaned.isEmpty() ? QString() : cleaned.join(QStringLiteral(". ")) + QLatin1Char('.');
}

QString tanachBibliography(const QString &fileName)
{
    QFile file(fileName);
    if(!file.open(QIODevice::ReadOnly))
        return QString();
    QXmlStreamReader xml(&file);
    QString title, version, date, organisation, url;
    bool inTitleStmt = false, inEdition = false, inDistributor = false;
    while(!xml.atEnd() && !xml.hasError()){
        const auto token = xml.readNext();
        if(token == QXmlStreamReader::EndElement){
            const auto name = xml.name();
            if(name == QLatin1String("teiHeader"))
                break;
            if(name == QLatin1String("titleStmt")) inTitleStmt = false;
            else if(name == QLatin1String("edition")) inEdition = false;
            else if(name == QLatin1String("distributor")) inDistributor = false;
            continue;
        }
        if(token != QXmlStreamReader::StartElement)
            continue;
        const auto name = xml.name();
        const QString type = xml.attributes().value(QStringLiteral("type")).toString();
        if(name == QLatin1String("tanach") || name == QLatin1String("book"))
            break;      // header is over
        if(name == QLatin1String("sourceDesc") || name == QLatin1String("notesStmt")){
            xml.skipCurrentElement();
        } else if(name == QLatin1String("titleStmt")){
            inTitleStmt = true;
        } else if(name == QLatin1String("edition")){
            inEdition = true;
        } else if(name == QLatin1String("distributor")){
            inDistributor = true;
        } else if(name == QLatin1String("title") && inTitleStmt && type == QLatin1String("main")
                  && xml.attributes().value(QStringLiteral("level")) == QLatin1String("s")){
            title = xml.readElementText().simplified();
        } else if(name == QLatin1String("version") && inEdition){
            version = xml.readElementText().simplified();
        } else if(name == QLatin1String("date") && inEdition){
            date = xml.readElementText().simplified();
        } else if(name == QLatin1String("name") && type == QLatin1String("org") && inTitleStmt
                  && organisation.isEmpty()){
            organisation = xml.readElementText().simplified();
        } else if(name == QLatin1String("name") && type == QLatin1String("url") && inDistributor){
            url = xml.readElementText().simplified();
        }
    }
    if(title.isEmpty())
        title = QStringLiteral("Tanach");
    QString edition = title;
    if(!version.isEmpty())
        edition += QStringLiteral(", version %1").arg(version);
    if(!date.isEmpty())
        edition += QStringLiteral(" (%1)").arg(date);
    return joinSentences({edition, organisation, url});
}

QString sblgntBibliography(const QString &fileName)
{
    QFile file(fileName);
    if(!file.open(QIODevice::ReadOnly))
        return QString();
    QXmlStreamReader xml(&file);
    QStringList parts;
    QString licenseUrl;
    while(!xml.atEnd() && !xml.hasError()){
        if(xml.readNext() != QXmlStreamReader::StartElement)
            continue;
        const auto name = xml.name();
        if(name == QLatin1String("book"))
            break;
        if(name == QLatin1String("title")){
            while(xml.readNextStartElement()){
                if(xml.name() == QLatin1String("p"))
                    parts << xml.readElementText(QXmlStreamReader::IncludeChildElements);
                else
                    xml.skipCurrentElement();
            }
        } else if(name == QLatin1String("a") && licenseUrl.isEmpty()){
            licenseUrl = xml.readElementText().simplified();
        }
    }
    if(!licenseUrl.isEmpty())
        parts << licenseUrl;
    return joinSentences(parts);
}

} // namespace

QString xmlReader::bibliography(const QString &path, Format format)
{
    switch(format){
    case Format::TanachXml: {
        QFileInfo info(path);
        QString file = path;
        if(info.isDir()){
            const QDir dir(path);
            file = dir.exists(QStringLiteral("Genesis.xml"))
                ? dir.filePath(QStringLiteral("Genesis.xml"))
                : dir.filePath(dir.entryList({QStringLiteral("*.xml")}, QDir::Files, QDir::Name).value(0));
        }
        return tanachBibliography(file);
    }
    case Format::SblgntXml:
        return sblgntBibliography(path);
    case Format::SimpleBibleXml: {
        QFile file(path);
        if(!file.open(QIODevice::ReadOnly))
            return QString();
        QXmlStreamReader xml(&file);
        while(!xml.atEnd() && !xml.hasError()){
            if(xml.readNext() != QXmlStreamReader::StartElement)
                continue;
            const QString name = xml.attributes().value(QStringLiteral("name")).toString().simplified();
            const QString abbrev = xml.attributes().value(QStringLiteral("abbrev")).toString().simplified();
            if(name.isEmpty())
                return abbrev.isEmpty() ? QString() : abbrev + QLatin1Char('.');
            return abbrev.isEmpty() ? name + QLatin1Char('.')
                                    : QStringLiteral("%1 (%2).").arg(name, abbrev);
        }
        return QString();
    }
    case Format::ZefaniaXml: {
        QFile file(path);
        if(!file.open(QIODevice::ReadOnly))
            return QString();
        QXmlStreamReader xml(&file);
        QString title, description, publisher;
        bool inInfo = false;
        while(!xml.atEnd() && !xml.hasError()){
            const auto token = xml.readNext();
            if(token == QXmlStreamReader::EndElement
               && xml.name().compare(QLatin1String("INFORMATION"), Qt::CaseInsensitive) == 0){
                break;
            }
            if(token != QXmlStreamReader::StartElement)
                continue;
            const QString tag = xml.name().toString().toUpper();
            if(tag == QLatin1String("INFORMATION")){
                inInfo = true;
            } else if(tag == QLatin1String("BIBLEBOOK")){
                break;
            } else if(inInfo){
                if(tag == QLatin1String("TITLE"))
                    title = xml.readElementText().simplified();
                else if(tag == QLatin1String("DESCRIPTION"))
                    description = xml.readElementText().simplified();
                else if(tag == QLatin1String("PUBLISHER"))
                    publisher = xml.readElementText().simplified();
            }
        }
        if(title.isEmpty()){
            const QString biblename = [&]{
                QFile f2(path);
                if(!f2.open(QIODevice::ReadOnly)) return QString();
                QXmlStreamReader x2(&f2);
                while(!x2.atEnd())
                    if(x2.readNext() == QXmlStreamReader::StartElement)
                        return x2.attributes().value(QStringLiteral("biblename")).toString().simplified();
                return QString();
            }();
            title = biblename.isEmpty() ? QFileInfo(path).baseName() : biblename;
        }
        return joinSentences({title, description, publisher});
    }
    case Format::Unknown:
        break;
    }
    return QString();
}

QList<BibleBook> xmlReader::readBooks(const QString &path, Format format)
{
    QList<BibleBook> books = readBookList(path, format);
    for(BibleBook &book : books)
        book.osisId = osisIdForBook(format, book.key);
    return books;
}

QList<BibleBook> xmlReader::readBookList(const QString &path, Format format)
{
    QList<BibleBook> books;

    if(format == Format::TanachXml){
        QFileInfo info(path);
        QStringList files;
        QDir dir = info.isDir() ? QDir(path) : info.dir();
        if(info.isDir()){
            files = dir.entryList({QStringLiteral("*.xml")}, QDir::Files);
        } else {
            files << info.fileName();
        }

        QList<BibleBook> unordered;
        for(const QString &file : std::as_const(files)){
            const QString stem = file.chopped(4);
            // Skip the index/header files and the documentary hypothesis variants.
            if(stem.startsWith(QLatin1String("Tanach")) || stem.endsWith(QLatin1String(".DH")))
                continue;
            BibleBook book;
            book.key = file;
            book.name = tanachDisplayName(stem);
            book.file = dir.filePath(file);
            book.oldTestament = true;
            unordered << book;
        }
        for(const char *stem : kTanachOrder){
            for(int i = 0; i < unordered.size(); ++i){
                if(unordered.at(i).key == QLatin1String(stem) + QLatin1String(".xml")){
                    books << unordered.takeAt(i);
                    break;
                }
            }
        }
        std::sort(unordered.begin(), unordered.end(),
                  [](const BibleBook &a, const BibleBook &b){ return a.key < b.key; });
        books << unordered;
        return books;
    }

    QFile file(path);
    if(!file.open(QIODevice::ReadOnly))
        return books;
    QXmlStreamReader xml(&file);

    if(format == Format::SblgntXml){
        while(!xml.atEnd() && !xml.hasError()){
            if(xml.readNext() != QXmlStreamReader::StartElement || xml.name() != QLatin1String("book"))
                continue;
            BibleBook book;
            book.key = xml.attributes().value(QStringLiteral("id")).toString();
            book.file = path;
            book.newTestament = true;
            // The first child element of a book is its title.
            while(xml.readNextStartElement()){
                if(xml.name() == QLatin1String("title")){
                    book.name = xml.readElementText(QXmlStreamReader::IncludeChildElements).simplified();
                }
                break;
            }
            if(book.name.isEmpty())
                book.name = book.key;
            if(xml.isStartElement())
                xml.skipCurrentElement();   // rest of the title's sibling
            // Skip the remaining content of the book.
            int depth = (xml.isEndElement() && xml.name() == QLatin1String("book")) ? 0 : 1;
            while(depth > 0 && !xml.atEnd() && !xml.hasError()){
                const auto token = xml.readNext();
                if(token == QXmlStreamReader::StartElement) ++depth;
                else if(token == QXmlStreamReader::EndElement) --depth;
            }
            books << book;
        }
        return books;
    }

    if(format == Format::ZefaniaXml){
        while(!xml.atEnd() && !xml.hasError()){
            if(xml.readNext() != QXmlStreamReader::StartElement
               || xml.name().compare(QLatin1String("BIBLEBOOK"), Qt::CaseInsensitive) != 0)
                continue;
            BibleBook book;
            book.key = xml.attributes().value(QStringLiteral("bnumber")).toString();
            book.name = xml.attributes().value(QStringLiteral("bname")).toString();
            if(book.name.isEmpty())
                book.name = xml.attributes().value(QStringLiteral("bsname")).toString();
            if(book.name.isEmpty())
                book.name = osisBookName(osisIdForBook(Format::ZefaniaXml, book.key));
            book.file = path;
            book.oldTestament = isOldTestamentBook(osisIdForBook(Format::ZefaniaXml, book.key));
            book.newTestament = isNewTestamentBook(osisIdForBook(Format::ZefaniaXml, book.key));
            xml.skipCurrentElement();
            books << book;
        }
        return books;
    }

    if(format == Format::SimpleBibleXml){
        while(!xml.atEnd() && !xml.hasError()){
            if(xml.readNext() != QXmlStreamReader::StartElement || xml.name() != QLatin1String("book"))
                continue;
            BibleBook book;
            book.key = xml.attributes().value(QStringLiteral("num")).toString();
            book.name = osisBookName(book.key);
            book.file = path;
            book.oldTestament = isOldTestamentBook(book.key);
            book.newTestament = isNewTestamentBook(book.key);
            xml.skipCurrentElement();
            books << book;
        }
    }
    return books;
}

RenderedBook xmlReader::renderBook(const QString &path, Format format, const QString &bookKey)
{
    switch(format){
    case Format::TanachXml: {
        QFileInfo info(path);
        QString file = path;
        if(info.isDir()){
            const QList<BibleBook> books = readBooks(path, format);
            file.clear();
            for(const BibleBook &book : books){
                if(bookKey.isEmpty() || book.key == bookKey){
                    file = book.file;
                    break;
                }
            }
        }
        if(file.isEmpty()){
            RenderedBook book;
            book.error = QObject::tr("Book %1 not found.").arg(bookKey);
            return book;
        }
        return renderTanachBook(file);
    }
    case Format::SblgntXml:
        return renderSblgntBook(path, bookKey);
    case Format::SimpleBibleXml:
        return renderSimpleBibleBook(path, bookKey);
    case Format::ZefaniaXml:
        return renderZefaniaBook(path, bookKey);
    case Format::Unknown:
        break;
    }
    RenderedBook book;
    book.error = QObject::tr("Unsupported resource format.");
    return book;
}

RenderedBook xmlReader::renderTanachBook(const QString &fileName)
{
    RenderedBook book;
    book.rightToLeft = true;

    QFile file(fileName);
    if(!file.open(QIODevice::ReadOnly)){
        book.error = file.errorString();
        return book;
    }

    QXmlStreamReader xml(&file);
    QString html;
    int chapterIndex = 0;
    int maxVerse = 0;

    auto closeChapter = [&]{
        if(chapterIndex > 0){
            html += QStringLiteral("</p>");
            book.verseCounts << maxVerse;
        }
    };

    while(!xml.atEnd() && !xml.hasError()){
        if(xml.readNext() != QXmlStreamReader::StartElement)
            continue;
        const auto name = xml.name();
        if(name == QLatin1String("teiHeader") || name == QLatin1String("notes")){
            xml.skipCurrentElement();
        } else if(name == QLatin1String("c")){
            closeChapter();
            ++chapterIndex;
            maxVerse = 0;
            const QString label = xml.attributes().value(QStringLiteral("n")).toString();
            book.chapters << label;
            html += chapterHeading(chapterIndex, label);
            html += QStringLiteral("<p%1>").arg(kDirMarker);
        } else if(name == QLatin1String("v") && chapterIndex > 0){
            const QString verse = xml.attributes().value(QStringLiteral("n")).toString();
            maxVerse = qMax(maxVerse, verse.toInt());
            html += verseAnchor(chapterIndex, verse);
        } else if(name == QLatin1String("w")){
            // Character data of the word; <x> children are note markers
            // ("c", "p", "1", ...) of the Tanach.us edition, not text.
            QString word;
            int depth = 1;
            while(depth > 0 && !xml.atEnd() && !xml.hasError()){
                const auto token = xml.readNext();
                if(token == QXmlStreamReader::StartElement){
                    if(xml.name() == QLatin1String("x"))
                        xml.skipCurrentElement();
                    else
                        ++depth;
                } else if(token == QXmlStreamReader::EndElement){
                    --depth;
                } else if(token == QXmlStreamReader::Characters){
                    word += xml.text();
                }
            }
            word.remove(QLatin1Char('/'));   // morpheme separators
            html += word.toHtmlEscaped();
            if(!word.endsWith(kMaqaf))
                html += QLatin1Char(' ');
        } else if(name == QLatin1String("pe")){
            html += QStringLiteral(" <b style=\"color:%1;\">\u05E4</b><br />").arg(kMarkerColor);
        } else if(name == QLatin1String("samekh")){
            html += QStringLiteral("<b style=\"color:%1;\">\u05E1</b> ").arg(kMarkerColor);
        }
    }
    if(xml.hasError()){
        book.error = xml.errorString();
        return book;
    }
    closeChapter();
    finish(book, html);
    return book;
}

RenderedBook xmlReader::renderSblgntBook(const QString &fileName, const QString &bookKey)
{
    RenderedBook book;
    QFile file(fileName);
    if(!file.open(QIODevice::ReadOnly)){
        book.error = file.errorString();
        return book;
    }

    QXmlStreamReader xml(&file);
    QString html;
    bool found = false;
    bool inParagraph = false;
    int chapterIndex = 0;
    QString currentChapter;
    int maxVerse = 0;
    static const QRegularExpression reference(QStringLiteral("(\\d+):(\\d+)\\s*$"));

    while(!xml.atEnd() && !xml.hasError()){
        const auto token = xml.readNext();
        if(!found){
            if(token == QXmlStreamReader::StartElement && xml.name() == QLatin1String("book")){
                const QString id = xml.attributes().value(QStringLiteral("id")).toString();
                if(bookKey.isEmpty() || id == bookKey)
                    found = true;
                else
                    xml.skipCurrentElement();
            }
            continue;
        }

        if(token == QXmlStreamReader::EndElement){
            if(xml.name() == QLatin1String("book"))
                break;
            if(xml.name() == QLatin1String("p") && inParagraph){
                html += QStringLiteral("</p>");
                inParagraph = false;
            }
            continue;
        }
        if(token != QXmlStreamReader::StartElement)
            continue;

        const auto name = xml.name();
        if(name == QLatin1String("title")){
            html += QStringLiteral("<h1 style=\"color:%1;\">%2</h1>")
                        .arg(kChapterColor, xml.readElementText(QXmlStreamReader::IncludeChildElements)
                                                .simplified().toHtmlEscaped());
        } else if(name == QLatin1String("p")){
            html += QStringLiteral("<p>");
            inParagraph = true;
        } else if(name == QLatin1String("verse-number")){
            const QString id = xml.attributes().value(QStringLiteral("id")).toString();
            const QString text = xml.readElementText().trimmed();
            const QRegularExpressionMatch match = reference.match(id);
            const QString chapter = match.hasMatch() ? match.captured(1) : QString::number(qMax(1, chapterIndex));
            const QString verse = match.hasMatch() ? match.captured(2) : text;
            if(chapter != currentChapter){
                if(chapterIndex > 0)
                    book.verseCounts << maxVerse;
                ++chapterIndex;
                maxVerse = 0;
                currentChapter = chapter;
                book.chapters << chapter;
                if(inParagraph){
                    if(html.endsWith(QLatin1String("<p>")))
                        html.chop(3);   // no empty paragraph before the heading
                    else
                        html += QStringLiteral("</p>");
                }
                html += chapterHeading(chapterIndex, chapter);
                html += QStringLiteral("<p>");
                inParagraph = true;
            }
            maxVerse = qMax(maxVerse, verse.toInt());
            html += verseAnchor(chapterIndex, verse);
        } else if(name == QLatin1String("w") || name == QLatin1String("suffix")){
            html += xml.readElementText(QXmlStreamReader::IncludeChildElements).toHtmlEscaped();
        }
    }

    if(xml.hasError()){
        book.error = xml.errorString();
        return book;
    }
    if(!found){
        book.error = QObject::tr("Book %1 not found.").arg(bookKey);
        return book;
    }
    if(inParagraph)
        html += QStringLiteral("</p>");
    if(chapterIndex > 0)
        book.verseCounts << maxVerse;
    finish(book, html);
    return book;
}

RenderedBook xmlReader::renderSimpleBibleBook(const QString &fileName, const QString &bookKey)
{
    RenderedBook book;
    QFile file(fileName);
    if(!file.open(QIODevice::ReadOnly)){
        book.error = file.errorString();
        return book;
    }

    QXmlStreamReader xml(&file);
    QString html;
    QString sample;
    bool found = false;
    int chapterIndex = 0;
    int maxVerse = 0;

    while(!xml.atEnd() && !xml.hasError()){
        const auto token = xml.readNext();
        if(!found){
            if(token == QXmlStreamReader::StartElement && xml.name() == QLatin1String("book")){
                const QString num = xml.attributes().value(QStringLiteral("num")).toString();
                if(bookKey.isEmpty() || num == bookKey){
                    found = true;
                    html += QStringLiteral("<h1%1 style=\"color:%2;\">%3</h1>")
                                .arg(kDirMarker, kChapterColor, osisBookName(num).toHtmlEscaped());
                } else {
                    xml.skipCurrentElement();
                }
            }
            continue;
        }

        if(token == QXmlStreamReader::EndElement){
            if(xml.name() == QLatin1String("book"))
                break;
            if(xml.name() == QLatin1String("chapter"))
                html += QStringLiteral("</p>");
            continue;
        }
        if(token != QXmlStreamReader::StartElement)
            continue;

        if(xml.name() == QLatin1String("chapter")){
            if(chapterIndex > 0)
                book.verseCounts << maxVerse;
            ++chapterIndex;
            maxVerse = 0;
            const QString label = xml.attributes().value(QStringLiteral("num")).toString();
            book.chapters << label;
            html += chapterHeading(chapterIndex, label);
            html += QStringLiteral("<p%1>").arg(kDirMarker);
        } else if(xml.name() == QLatin1String("verse") && chapterIndex > 0){
            const QString verse = xml.attributes().value(QStringLiteral("num")).toString();
            maxVerse = qMax(maxVerse, verse.toInt());
            html += verseAnchor(chapterIndex, verse);

            // Verse content: text, words (<w>) and italics; notes are skipped.
            int depth = 1;
            while(depth > 0 && !xml.atEnd() && !xml.hasError()){
                const auto t = xml.readNext();
                if(t == QXmlStreamReader::Characters){
                    const QString text = xml.text().toString();
                    if(sample.size() < 400)
                        sample += text;
                    appendText(html, text);
                } else if(t == QXmlStreamReader::StartElement){
                    const QString element = xml.name().toString().toLower();
                    if(element == QLatin1String("note") || element == QLatin1String("rf")){
                        xml.skipCurrentElement();
                        continue;
                    }
                    ++depth;
                    if(element == QLatin1String("i"))
                        html += QStringLiteral("<i>");
                } else if(t == QXmlStreamReader::EndElement){
                    --depth;
                    if(xml.name().toString().toLower() == QLatin1String("i"))
                        html += QStringLiteral("</i>");
                }
            }
            if(!html.endsWith(QLatin1Char(' ')))
                html += QLatin1Char(' ');
        } else if(xml.name() == QLatin1String("title")){
            html += QStringLiteral("<h2%1>%2</h2>")
                        .arg(kDirMarker, xml.readElementText(QXmlStreamReader::IncludeChildElements)
                                              .simplified().toHtmlEscaped());
        }
    }

    if(xml.hasError()){
        book.error = xml.errorString();
        return book;
    }
    if(!found){
        book.error = QObject::tr("Book %1 not found.").arg(bookKey);
        return book;
    }
    if(chapterIndex > 0)
        book.verseCounts << maxVerse;
    book.rightToLeft = isHebrewText(sample);
    finish(book, html);
    return book;
}

RenderedBook xmlReader::renderZefaniaBook(const QString &fileName, const QString &bookKey)
{
    RenderedBook book;
    QFile file(fileName);
    if(!file.open(QIODevice::ReadOnly)){
        book.error = file.errorString();
        return book;
    }

    QXmlStreamReader xml(&file);
    QString html;
    QString sample;
    bool found = false;
    int chapterIndex = 0;
    int maxVerse = 0;

    while(!xml.atEnd() && !xml.hasError()){
        const auto token = xml.readNext();
        if(!found){
            if(token == QXmlStreamReader::StartElement
               && xml.name().compare(QLatin1String("BIBLEBOOK"), Qt::CaseInsensitive) == 0){
                const QString num = xml.attributes().value(QStringLiteral("bnumber")).toString();
                if(bookKey.isEmpty() || num == bookKey){
                    found = true;
                    QString bookName = xml.attributes().value(QStringLiteral("bname")).toString();
                    if(bookName.isEmpty())
                        bookName = xml.attributes().value(QStringLiteral("bsname")).toString();
                    if(bookName.isEmpty())
                        bookName = osisBookName(osisIdForBook(Format::ZefaniaXml, num));
                    html += QStringLiteral("<h1%1 style=\"color:%2;\">%3</h1>")
                                .arg(kDirMarker, kChapterColor, bookName.toHtmlEscaped());
                } else {
                    xml.skipCurrentElement();
                }
            }
            continue;
        }

        if(token == QXmlStreamReader::EndElement){
            const QString tag = xml.name().toString().toUpper();
            if(tag == QLatin1String("BIBLEBOOK"))
                break;
            if(tag == QLatin1String("CHAPTER"))
                html += QStringLiteral("</p>");
            continue;
        }
        if(token != QXmlStreamReader::StartElement)
            continue;

        const QString tag = xml.name().toString().toUpper();
        if(tag == QLatin1String("CHAPTER")){
            if(chapterIndex > 0)
                book.verseCounts << maxVerse;
            ++chapterIndex;
            maxVerse = 0;
            const QString label = xml.attributes().value(QStringLiteral("cnumber")).toString();
            book.chapters << label;
            html += chapterHeading(chapterIndex, label);
            html += QStringLiteral("<p%1>").arg(kDirMarker);
        } else if(tag == QLatin1String("VERS") && chapterIndex > 0){
            const QString verse = xml.attributes().value(QStringLiteral("vnumber")).toString();
            maxVerse = qMax(maxVerse, verse.toInt());
            html += verseAnchor(chapterIndex, verse);

            int depth = 1;
            while(depth > 0 && !xml.atEnd() && !xml.hasError()){
                const auto t = xml.readNext();
                if(t == QXmlStreamReader::Characters){
                    const QString text = xml.text().toString();
                    if(sample.size() < 400)
                        sample += text;
                    appendText(html, text);
                } else if(t == QXmlStreamReader::StartElement){
                    const QString el = xml.name().toString().toUpper();
                    if(el == QLatin1String("NOTE") || el == QLatin1String("XREF")){
                        xml.skipCurrentElement();
                        continue;
                    }
                    ++depth;
                    if(el == QLatin1String("STYLE")){
                        const QString css = xml.attributes().value(QStringLiteral("css")).toString();
                        if(!css.isEmpty())
                            html += QStringLiteral("<span style=\"%1\">").arg(css.toHtmlEscaped());
                        else
                            html += QStringLiteral("<span>");
                    }
                } else if(t == QXmlStreamReader::EndElement){
                    --depth;
                    const QString el = xml.name().toString().toUpper();
                    if(el == QLatin1String("STYLE"))
                        html += QStringLiteral("</span>");
                }
            }
            if(!html.endsWith(QLatin1Char(' ')))
                html += QLatin1Char(' ');
        } else if(tag == QLatin1String("CAPTION") || tag == QLatin1String("TITLE")){
            html += QStringLiteral("<h2%1>%2</h2>")
                        .arg(kDirMarker, xml.readElementText(QXmlStreamReader::IncludeChildElements)
                                              .simplified().toHtmlEscaped());
        }
    }

    if(xml.hasError()){
        book.error = xml.errorString();
        return book;
    }
    if(!found){
        book.error = QObject::tr("Book %1 not found.").arg(bookKey);
        return book;
    }
    if(chapterIndex > 0)
        book.verseCounts << maxVerse;
    book.rightToLeft = isHebrewText(sample);
    finish(book, html);
    return book;
}

//TODO: tanach-xml full
//TODO: read multiple XML Versions
//TODO: XSEM from SIL
//TODO: OSIS http://www.bibletechnologies.net/ http://www.crosswire.org/study/
//TODO: ThML http://www.ccel.org/ThML/
//TODO: http://ebible.org/bible/gbf.htm http://ebible.org/translation/
//TODO: Mechon Mamre as html
//TODO: Develop Emmeth XML Markup language
//TODO: Unified Scripture Format XML (USFX)
//TODO: TEI http://www.tei-c.org/index.xml
//TODO: SWORD Project http://www.crosswire.org/sword/index.jsp
//TODO: STEP https://www.stepbible.org/
//TODO: XML format for Hebrew Bible



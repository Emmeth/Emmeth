/*********************************
 *
 * testsupport.h
 *
 * Shared helpers for the Qt Test suites: isolated settings, temporary
 * directories and synthetic bible resources. The synthetic texts are
 * invented placeholders and contain no protected bible text.
 *
 **********************************/
#ifndef EMMETH_TESTSUPPORT_H
#define EMMETH_TESTSUPPORT_H

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QStandardPaths>
#include <QString>
#include <QTemporaryDir>

namespace TestSupport {

/**
 * Redirects QSettings (INI format) and QStandardPaths into temporary
 * locations so tests never touch the user's configuration.
 */
inline void isolate(const QString &settingsDirectory, const QString &applicationName)
{
    qputenv("EMMETH_NO_LIBRARY_AUTODETECT", "1");
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setOrganizationName(QStringLiteral("EmmethTest"));
    QCoreApplication::setApplicationName(applicationName);
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDirectory);
    QSettings().clear();
}

inline bool writeFile(const QString &path, const QByteArray &content)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if(!file.open(QIODevice::WriteOnly))
        return false;
    return file.write(content) == content.size();
}

/** <bible> format, Latin script, OT + NT. */
inline QByteArray simpleBible(const QByteArray &abbrev, const QByteArray &name,
                              const QByteArray &verseText, bool withNewTestament = true)
{
    QByteArray xml = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                     "<bible abbrev=\"" + abbrev + "\" name=\"" + name + "\">\n"
                     " <book num=\"Gen\">\n"
                     "  <chapter num=\"1\">\n"
                     "   <verse num=\"1\">" + verseText + " one <i>marked</i> alpha.</verse>\n"
                     "   <verse num=\"2\">" + verseText + " two beta.</verse>\n"
                     "   <verse num=\"3\">" + verseText + " three gamma.</verse>\n"
                     "  </chapter>\n"
                     "  <chapter num=\"2\">\n"
                     "   <verse num=\"1\">" + verseText + " four delta.</verse>\n"
                     "   <verse num=\"2\">" + verseText + " five epsilon.</verse>\n"
                     "  </chapter>\n"
                     " </book>\n"
                     " <book num=\"Exod\">\n"
                     "  <chapter num=\"1\">\n"
                     "   <verse num=\"1\">" + verseText + " six zeta.</verse>\n"
                     "  </chapter>\n"
                     " </book>\n";
    if(withNewTestament){
        xml += " <book num=\"Matt\">\n"
               "  <chapter num=\"1\">\n"
               "   <verse num=\"1\">" + verseText + " seven eta.</verse>\n"
               "  </chapter>\n"
               " </book>\n";
    }
    xml += "</bible>\n";
    return xml;
}

/** English placeholder sentences (enough stop words for detection). */
inline QByteArray englishText()
{
    return "And the lamp of the house that was there and the door";
}

/** German placeholder sentences. */
inline QByteArray germanText()
{
    return "Und der Weg und die Tür, das Haus und der Garten, nicht die Mauer";
}

/** Hebrew-script placeholder (letters only, invented sequence). */
inline QByteArray hebrewText()
{
    return QString::fromUtf8("אבג דהו זחט יכל").toUtf8();
}

/** Greek-script placeholder (letters only, invented sequence). */
inline QByteArray greekText()
{
    return QString::fromUtf8("αβγ δεζ ηθι κλμ").toUtf8();
}

/** Tanach.us style book file with two chapters. */
inline QByteArray tanachBook(const QByteArray &bookName)
{
    return "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
           "<Tanach>\n"
           " <teiHeader><fileDesc><titleStmt>\n"
           "  <title level=\"s\" type=\"main\">Synthetic Codex</title>\n"
           "  <title level=\"a\" type=\"main\">" + bookName + "</title>\n"
           " </titleStmt></fileDesc></teiHeader>\n"
           " <tanach><book>\n"
           "  <names><name>" + bookName + "</name></names>\n"
           "  <c n=\"1\">\n"
           "   <v n=\"1\"><w>" + QString::fromUtf8("אב/ג").toUtf8() + "</w><w>"
           + QString::fromUtf8("דה־").toUtf8() + "</w><w>" + QString::fromUtf8("וז").toUtf8() + "</w></v>\n"
           "   <v n=\"2\"><w>" + QString::fromUtf8("חט").toUtf8() + "<x>c</x><x>1</x></w><pe/></v>\n"
           "  </c>\n"
           "  <c n=\"2\">\n"
           "   <v n=\"1\"><w>" + QString::fromUtf8("יכ").toUtf8() + "</w><samekh/></v>\n"
           "   <v n=\"2\"><w>" + QString::fromUtf8("למ").toUtf8() + "</w></v>\n"
           "   <v n=\"3\"><w>" + QString::fromUtf8("נס").toUtf8() + "</w></v>\n"
           "  </c>\n"
           " </book></tanach>\n"
           "</Tanach>\n";
}

/** SBLGNT style file with two books. */
inline QByteArray sblgntBible()
{
    const QByteArray a = QString::fromUtf8("αβγ").toUtf8();
    const QByteArray b = QString::fromUtf8("δεζ").toUtf8();
    return "<sblgnt>\n"
           " <title><p>Synthetic Greek Text</p></title>\n"
           " <license><p>Test fixture</p></license>\n"
           " <book id=\"Mt\">\n"
           "  <title>" + a + "</title>\n"
           "  <p><verse-number id=\"Matthew 1:1\">1:1</verse-number><w>" + a + "</w><suffix> </suffix>"
           "<w>" + b + "</w><suffix>. </suffix></p>\n"
           "  <p><verse-number id=\"Matthew 1:2\">2</verse-number><w>" + b + "</w><suffix> </suffix></p>\n"
           "  <p><verse-number id=\"Matthew 2:1\">2:1</verse-number><w>" + a + "</w><suffix> </suffix>"
           "<verse-number id=\"Matthew 2:2\">2</verse-number><w>" + b + "</w><suffix> </suffix>"
           "<verse-number id=\"Matthew 2:3\">3</verse-number><w>" + a + "</w><suffix>.</suffix></p>\n"
           " </book>\n"
           " <book id=\"Mk\">\n"
           "  <title>" + b + "</title>\n"
           "  <p><verse-number id=\"Mark 1:1\">1:1</verse-number><w>" + b + "</w><suffix>.</suffix></p>\n"
           " </book>\n"
           "</sblgnt>\n";
}

/**
 * Creates a synthetic library below root:
 *   bibles/tanach-xml/{Genesis,Exodus,TanachIndex}.xml   (Hebrew OT)
 *   bibles/SBLGNTxml/sblgnt.xml                         (Greek NT)
 *   bibles/eng.xml, bibles/deu.xml                      (English, German)
 *   bibles/lexicon.xml                                  (not a bible)
 */
inline bool createLibrary(const QString &root)
{
    const QDir dir(root);
    bool ok = true;
    ok &= writeFile(dir.filePath("bibles/tanach-xml/Genesis.xml"), tanachBook("Genesis"));
    ok &= writeFile(dir.filePath("bibles/tanach-xml/Exodus.xml"), tanachBook("Exodus"));
    ok &= writeFile(dir.filePath("bibles/tanach-xml/TanachIndex.xml"), "<Tanach><index/></Tanach>");
    ok &= writeFile(dir.filePath("bibles/SBLGNTxml/sblgnt.xml"), sblgntBible());
    ok &= writeFile(dir.filePath("bibles/eng.xml"), simpleBible("ENGT", "English Test Bible", englishText()));
    ok &= writeFile(dir.filePath("bibles/deu.xml"), simpleBible("DEUT", "Deutsche Testbibel", germanText()));
    ok &= writeFile(dir.filePath("bibles/lexicon.xml"), "<lexicon><entry>x</entry></lexicon>");
    return ok;
}

} // namespace TestSupport

#endif // EMMETH_TESTSUPPORT_H

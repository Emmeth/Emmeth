/*********************************
 *
 * resourceregistry.cpp
 *
 * Provisional registry of locally available bible resources.
 *
 **********************************/
#include "resourceregistry.h"

#include "documentio.h"
#include "pathmanager.h"
#include "xmlreader.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <QSettings>
#include <QVariantMap>
#include <QXmlStreamReader>

#include <algorithm>

namespace {

struct TextSample
{
    QString text;
    QString declaredLanguage;
    QString abbreviation;
    QString title;
    QString firstBook;
};

QString canonicalPath(const QString &path)
{
    const QFileInfo info(path);
    const QString canonical = info.canonicalFilePath();
    return canonical.isEmpty() ? QDir::cleanPath(info.absoluteFilePath()) : canonical;
}

QString shortHash(const QString &text)
{
    return QString::fromLatin1(QCryptographicHash::hash(text.toUtf8(), QCryptographicHash::Sha1)
                                   .toHex().left(8));
}

QString slug(const QString &text)
{
    QString s = text.toLower();
    s.replace(QRegularExpression(QStringLiteral("[^a-z0-9]+")), QStringLiteral("-"));
    while(s.startsWith(QLatin1Char('-'))) s.remove(0, 1);
    while(s.endsWith(QLatin1Char('-'))) s.chop(1);
    return s;
}

/** Reads the root attributes and the first verses of a simple bible file. */
TextSample sampleSimpleBible(const QString &path)
{
    TextSample sample;
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly))
        return sample;
    QXmlStreamReader xml(&file);
    int verseDepth = 0;
    while(!xml.atEnd() && !xml.hasError() && sample.text.size() < 1500){
        const auto token = xml.readNext();
        if(token == QXmlStreamReader::StartElement){
            if(xml.name() == QLatin1String("bible")){
                const auto attributes = xml.attributes();
                sample.abbreviation = attributes.value(QStringLiteral("abbrev")).toString();
                sample.title = attributes.value(QStringLiteral("name")).toString();
                sample.declaredLanguage = attributes.value(QStringLiteral("lang")).toString();
                if(sample.declaredLanguage.isEmpty())
                    sample.declaredLanguage = attributes.value(QStringLiteral("xml:lang")).toString();
            } else if(xml.name() == QLatin1String("book") && sample.firstBook.isEmpty()){
                sample.firstBook = xml.attributes().value(QStringLiteral("num")).toString();
            } else if(xml.name() == QLatin1String("verse")){
                ++verseDepth;
            }
        } else if(token == QXmlStreamReader::EndElement && xml.name() == QLatin1String("verse")){
            --verseDepth;
            sample.text += QLatin1Char(' ');
        } else if(token == QXmlStreamReader::Characters && verseDepth > 0){
            sample.text += xml.text();
        }
    }
    return sample;
}

/** Last <book num="..."> of a file, read from its tail only. */
QString lastBookId(const QString &path)
{
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly))
        return QString();
    const qint64 tailSize = 4 * 1024 * 1024;
    if(file.size() > tailSize)
        file.seek(file.size() - tailSize);
    const QString tail = QString::fromUtf8(file.readAll());
    static const QRegularExpression book(QStringLiteral("<book\\s+num=\"([^\"]+)\""));
    QString last;
    auto it = book.globalMatch(tail);
    while(it.hasNext())
        last = it.next().captured(1);
    return last;
}

QString tanachTitle(const QString &directory)
{
    QFile file(QDir(directory).filePath(QStringLiteral("Genesis.xml")));
    if(!file.open(QIODevice::ReadOnly))
        return QString();
    QXmlStreamReader xml(&file);
    while(!xml.atEnd() && !xml.hasError()){
        if(xml.readNext() != QXmlStreamReader::StartElement)
            continue;
        if(xml.name() == QLatin1String("title")
           && xml.attributes().value(QStringLiteral("level")) == QLatin1String("s")
           && xml.attributes().value(QStringLiteral("type")) == QLatin1String("main")){
            QString title = xml.readElementText().simplified();
            title.remove(QStringLiteral("Unicode/XML "));
            return title;
        }
        if(xml.name() == QLatin1String("tanach"))
            break;
    }
    return QString();
}

QString sblgntTitle(const QString &path)
{
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly))
        return QString();
    QXmlStreamReader xml(&file);
    while(!xml.atEnd() && !xml.hasError()){
        if(xml.readNext() == QXmlStreamReader::StartElement && xml.name() == QLatin1String("p"))
            return xml.readElementText(QXmlStreamReader::IncludeChildElements).simplified();
        if(xml.isStartElement() && xml.name() == QLatin1String("book"))
            break;
    }
    return QString();
}

} // namespace

/* ---- BibleResource ------------------------------------------------ */

bool BibleResource::isAvailable() const
{
    if(path.isEmpty())
        return false;
    const QFileInfo info(path);
    return info.exists() && info.isReadable();
}

QString BibleResource::displayName() const
{
    QString name = (abbreviation.isEmpty() || title.contains(abbreviation))
                       ? title
                       : QStringLiteral("%1 \u2013 %2").arg(abbreviation, title);
    // The same text may exist in several formats (e.g. WLC as Tanach.us
    // XML and as bible XML): the format keeps the entries distinguishable.
    const QString label = formatLabel();
    return label.isEmpty() ? name : QStringLiteral("%1 (%2)").arg(name, label);
}

QString BibleResource::formatLabel() const
{
    if(format == QLatin1String("tanach-xml")) return QStringLiteral("Tanach.us XML");
    if(format == QLatin1String("sblgnt-xml")) return QStringLiteral("SBLGNT XML");
    if(format == QLatin1String("bible-xml"))  return QStringLiteral("Bible XML");
    return QString();
}

QString BibleResource::languageName() const
{
    return languageName(language);
}

QString BibleResource::languageName(const QString &code)
{
    if(code == QLatin1String("he"))  return QObject::tr("Hebrew");
    if(code == QLatin1String("grc")) return QObject::tr("Greek");
    if(code == QLatin1String("en"))  return QObject::tr("English");
    if(code == QLatin1String("de"))  return QObject::tr("German");
    if(code == QLatin1String("es"))  return QObject::tr("Spanish");
    if(code == QLatin1String("pt"))  return QObject::tr("Portuguese");
    if(code == QLatin1String("fr"))  return QObject::tr("French");
    if(code == QLatin1String("la"))  return QObject::tr("Latin");
    return QObject::tr("Unknown language");
}

/* ---- ResourceRegistry --------------------------------------------- */

ResourceRegistry::ResourceRegistry(QObject *parent)
    : QObject(parent)
{
}

ResourceRegistry *ResourceRegistry::instance()
{
    static ResourceRegistry *registry = nullptr;
    if(!registry){
        registry = new ResourceRegistry(QCoreApplication::instance());
        registry->reload();
    }
    return registry;
}

QString ResourceRegistry::userResourcesSettingsKey()
{
    return QStringLiteral("resources/userBibles");
}

QString ResourceRegistry::detectLanguage(const QString &sample, const QString &abbreviation,
                                         const QString &declaredLanguage)
{
    if(!declaredLanguage.isEmpty())
        return declaredLanguage.section(QLatin1Char('-'), 0, 0).toLower();

    // Script based detection
    int letters = 0, hebrew = 0, greek = 0;
    for(const QChar c : sample){
        if(!c.isLetter())
            continue;
        ++letters;
        const ushort u = c.unicode();
        if(u >= 0x0590 && u <= 0x05FF)
            ++hebrew;
        else if((u >= 0x0370 && u <= 0x03FF) || (u >= 0x1F00 && u <= 0x1FFF))
            ++greek;
    }
    if(letters > 0 && hebrew * 2 > letters) return QStringLiteral("he");
    if(letters > 0 && greek * 2 > letters)  return QStringLiteral("grc");

    // Well known abbreviations
    static const QHash<QString, QString> known = {
        {QStringLiteral("kjv"), QStringLiteral("en")},  {QStringLiteral("asv"), QStringLiteral("en")},
        {QStringLiteral("web"), QStringLiteral("en")},  {QStringLiteral("leb"), QStringLiteral("en")},
        {QStringLiteral("ylt"), QStringLiteral("en")},  {QStringLiteral("darby"), QStringLiteral("en")},
        {QStringLiteral("lut"), QStringLiteral("de")},  {QStringLiteral("luther"), QStringLiteral("de")},
        {QStringLiteral("lut1912"), QStringLiteral("de")}, {QStringLiteral("elb"), QStringLiteral("de")},
        {QStringLiteral("elberfelder"), QStringLiteral("de")}, {QStringLiteral("sch"), QStringLiteral("de")},
        {QStringLiteral("schlachter"), QStringLiteral("de")},
        {QStringLiteral("se"), QStringLiteral("es")},   {QStringLiteral("rva"), QStringLiteral("es")},
        {QStringLiteral("rvr"), QStringLiteral("es")},  {QStringLiteral("reinav"), QStringLiteral("es")}
    };
    const QString abbrev = abbreviation.toLower();
    if(known.contains(abbrev))
        return known.value(abbrev);
    if(abbrev.startsWith(QLatin1String("por")))
        return QStringLiteral("pt");

    // Stop word heuristics for Latin script texts
    static const QHash<QString, QStringList> stopWords = {
        {QStringLiteral("en"), {QStringLiteral("the"), QStringLiteral("and"), QStringLiteral("of"), QStringLiteral("that"), QStringLiteral("unto")}},
        {QStringLiteral("de"), {QStringLiteral("und"), QStringLiteral("der"), QStringLiteral("die"), QStringLiteral("das"), QStringLiteral("nicht")}},
        {QStringLiteral("es"), {QStringLiteral("el"), QStringLiteral("los"), QStringLiteral("que"), QStringLiteral("y"), QStringLiteral("del")}},
        {QStringLiteral("pt"), {QStringLiteral("os"), QStringLiteral("que"), QStringLiteral("do"), QStringLiteral("da"), QStringLiteral("não")}},
        {QStringLiteral("fr"), {QStringLiteral("le"), QStringLiteral("et"), QStringLiteral("les"), QStringLiteral("des"), QStringLiteral("est")}}
    };
    const QStringList words = sample.toLower().split(QRegularExpression(QStringLiteral("[^\\p{L}]+")),
                                                     Qt::SkipEmptyParts);
    QString best;
    int bestScore = 0;
    for(auto it = stopWords.cbegin(); it != stopWords.cend(); ++it){
        int score = 0;
        for(const QString &word : words)
            if(it.value().contains(word))
                ++score;
        if(score > bestScore){
            bestScore = score;
            best = it.key();
        }
    }
    if(bestScore >= 3)
        return best;
    return QStringLiteral("und");
}

BibleResource ResourceRegistry::probe(const QString &path, QString *error)
{
    BibleResource resource;
    const QFileInfo info(path);
    if(!info.exists()){
        if(error) *error = QObject::tr("The file does not exist: %1").arg(QDir::toNativeSeparators(path));
        return resource;
    }
    if(!info.isReadable()){
        if(error) *error = QObject::tr("The file is not readable: %1").arg(QDir::toNativeSeparators(path));
        return resource;
    }

    const xmlReader::Format format = xmlReader::detectFormat(path);
    resource.path = canonicalPath(path);
    resource.format = xmlReader::formatName(format);

    switch(format){
    case xmlReader::Format::TanachXml: {
        // A single Tanach file is registered through its directory.
        const QString directory = info.isDir() ? resource.path : info.absolutePath();
        resource.path = canonicalPath(directory);
        resource.abbreviation = QStringLiteral("WLC");
        resource.title = tanachTitle(directory);
        if(resource.title.isEmpty())
            resource.title = QObject::tr("Tanach (%1)").arg(QFileInfo(directory).fileName());
        resource.language = QStringLiteral("he");
        resource.oldTestament = true;
        resource.id = QStringLiteral("tanach:%1").arg(slug(resource.abbreviation));
        break;
    }
    case xmlReader::Format::SblgntXml:
        resource.abbreviation = QStringLiteral("SBLGNT");
        resource.title = sblgntTitle(path);
        if(resource.title.isEmpty())
            resource.title = QStringLiteral("SBL Greek New Testament");
        resource.language = QStringLiteral("grc");
        resource.newTestament = true;
        resource.id = QStringLiteral("sblgnt:sblgnt");
        break;
    case xmlReader::Format::SimpleBibleXml: {
        const TextSample sample = sampleSimpleBible(path);
        resource.abbreviation = sample.abbreviation;
        resource.title = sample.title.isEmpty() ? info.completeBaseName() : sample.title;
        resource.language = detectLanguage(sample.text, sample.abbreviation, sample.declaredLanguage);
        const QString last = lastBookId(path);
        for(const QString &book : {sample.firstBook, last}){
            resource.oldTestament |= xmlReader::isOldTestamentBook(book);
            resource.newTestament |= xmlReader::isNewTestamentBook(book);
        }
        const QString key = slug(sample.abbreviation.isEmpty() ? info.completeBaseName()
                                                               : sample.abbreviation);
        resource.id = QStringLiteral("bible:%1").arg(key);
        break;
    }
    case xmlReader::Format::ZefaniaXml: {
        QFile f(path);
        QString bibleName, abbreviation, language;
        if(f.open(QIODevice::ReadOnly)){
            QXmlStreamReader x(&f);
            bool inInfo = false;
            while(!x.atEnd() && !x.hasError()){
                const auto token = x.readNext();
                if(token == QXmlStreamReader::StartElement){
                    const QString tag = x.name().toString().toUpper();
                    if(tag == QLatin1String("XMLBIBLE")){
                        bibleName = x.attributes().value(QStringLiteral("biblename")).toString().simplified();
                    } else if(tag == QLatin1String("INFORMATION")){
                        inInfo = true;
                    } else if(tag == QLatin1String("BIBLEBOOK")){
                        break;
                    } else if(inInfo){
                        if(tag == QLatin1String("TITLE"))
                            abbreviation = x.readElementText().simplified();
                        else if(tag == QLatin1String("LANGUAGE"))
                            language = x.readElementText().simplified().toLower();
                    }
                } else if(token == QXmlStreamReader::EndElement
                           && x.name().compare(QLatin1String("INFORMATION"), Qt::CaseInsensitive) == 0){
                    inInfo = false;
                }
            }
        }
        if(abbreviation.isEmpty())
            abbreviation = bibleName.isEmpty() ? info.completeBaseName() : bibleName;
        resource.abbreviation = abbreviation;
        resource.title = bibleName.isEmpty() ? abbreviation : bibleName;
        resource.language = language.isEmpty() ? QStringLiteral("en") : language;
        const QList<BibleBook> books = xmlReader::readBooks(path, format);
        for(const BibleBook &book : books){
            resource.oldTestament |= book.oldTestament;
            resource.newTestament |= book.newTestament;
        }
        const QString key = slug(abbreviation);
        resource.id = QStringLiteral("zefania:%1").arg(key);
        break;
    }
    case xmlReader::Format::Unknown:
        if(error) *error = QObject::tr("Unsupported bible format: %1").arg(QDir::toNativeSeparators(path));
        return BibleResource();
    }
    return resource;
}

BibleResource ResourceRegistry::registerResource(BibleResource resource)
{
    if(!resource.isValid())
        return resource;

    for(const BibleResource &existing : std::as_const(m_resources)){
        if(existing.path == resource.path)
            return existing;    // already registered
    }
    // Stable, unique id: the probed id, disambiguated by the path hash
    // if another file already uses it.
    if(contains(resource.id))
        resource.id += QLatin1Char('~') + shortHash(resource.path);

    m_resources << resource;
    return resource;
}

void ResourceRegistry::scanDirectory(const QString &biblesDirectory)
{
    const QDir dir(biblesDirectory);
    if(biblesDirectory.isEmpty() || !dir.exists())
        return;

    QStringList candidates;
    const QStringList subdirectories = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for(const QString &sub : subdirectories){
        const QString subPath = dir.filePath(sub);
        if(xmlReader::detectFormat(subPath) == xmlReader::Format::TanachXml){
            candidates << subPath;
            continue;
        }
        const QStringList files = QDir(subPath).entryList({QStringLiteral("*.xml")}, QDir::Files, QDir::Name);
        for(const QString &file : files)
            candidates << QDir(subPath).filePath(file);
    }
    const QStringList files = dir.entryList({QStringLiteral("*.xml")}, QDir::Files, QDir::Name);
    for(const QString &file : files)
        candidates << dir.filePath(file);

    for(const QString &candidate : std::as_const(candidates)){
        if(xmlReader::detectFormat(candidate) == xmlReader::Format::Unknown)
            continue;
        registerResource(probe(candidate));
    }
}

void ResourceRegistry::reload()
{
    m_resources.clear();
    m_missing.clear();
    scanDirectory(PathManager::biblesDirectory());
    loadUserResources();
    updateProtectedPaths();
    emit resourcesChanged();
}

void ResourceRegistry::loadUserResources()
{
    const QVariantList entries = QSettings().value(userResourcesSettingsKey()).toList();
    for(const QVariant &entry : entries){
        const QVariantMap map = entry.toMap();
        const QString path = map.value(QStringLiteral("path")).toString();
        const QString id = map.value(QStringLiteral("id")).toString();
        BibleResource resource = probe(path);
        if(!resource.isValid()){
            m_missing << MissingResource{id, map.value(QStringLiteral("title")).toString(), path};
            continue;
        }
        resource.userAdded = true;
        // Keep the id that was assigned when the file was added.
        if(!id.isEmpty() && !contains(id))
            resource.id = id;
        registerResource(resource);
    }
}

void ResourceRegistry::saveUserResources() const
{
    QVariantList entries;
    for(const BibleResource &resource : m_resources){
        if(!resource.userAdded)
            continue;
        entries << QVariantMap{{QStringLiteral("id"), resource.id},
                               {QStringLiteral("title"), resource.title},
                               {QStringLiteral("path"), resource.path}};
    }
    for(const MissingResource &missing : m_missing){
        entries << QVariantMap{{QStringLiteral("id"), missing.id},
                               {QStringLiteral("title"), missing.title},
                               {QStringLiteral("path"), missing.path}};
    }
    QSettings().setValue(userResourcesSettingsKey(), entries);
}

void ResourceRegistry::updateProtectedPaths() const
{
    QStringList paths;
    for(const BibleResource &resource : m_resources)
        paths << resource.path;
    DocumentIO::setProtectedPaths(paths);
}

QList<BibleResource> ResourceRegistry::resources() const
{
    QList<BibleResource> available;
    for(const BibleResource &resource : m_resources)
        if(resource.isAvailable())
            available << resource;
    std::sort(available.begin(), available.end(), [](const BibleResource &a, const BibleResource &b){
        if(a.language != b.language)
            return a.languageName().localeAwareCompare(b.languageName()) < 0;
        return a.displayName().localeAwareCompare(b.displayName()) < 0;
    });
    return available;
}

BibleResource ResourceRegistry::resource(const QString &id) const
{
    for(const BibleResource &resource : m_resources)
        if(resource.id == id)
            return resource.isAvailable() ? resource : BibleResource();
    return BibleResource();
}

bool ResourceRegistry::contains(const QString &id) const
{
    for(const BibleResource &resource : m_resources)
        if(resource.id == id)
            return true;
    return false;
}

BibleResource ResourceRegistry::resourceForPath(const QString &path) const
{
    for(const BibleResource &resource : m_resources)
        if(PathManager::isInsideDirectory(path, resource.path))
            return resource;
    return BibleResource();
}

QList<MissingResource> ResourceRegistry::missingResources() const
{
    return m_missing;
}

BibleResource ResourceRegistry::addLocalResource(const QString &path, QString *error)
{
    BibleResource resource = probe(path, error);
    if(!resource.isValid())
        return resource;

    const BibleResource existing = resourceForPath(resource.path);
    if(existing.isValid())
        return existing;

    resource.userAdded = true;
    resource = registerResource(resource);

    // A re-added file is no longer missing.
    m_missing.erase(std::remove_if(m_missing.begin(), m_missing.end(),
                                   [&](const MissingResource &m){
                                       return canonicalPath(m.path) == resource.path;
                                   }),
                    m_missing.end());
    saveUserResources();
    updateProtectedPaths();
    emit resourcesChanged();
    return resource;
}

bool ResourceRegistry::removeUserResource(const QString &id)
{
    bool removed = false;
    for(int i = m_resources.size() - 1; i >= 0; --i){
        if(m_resources.at(i).id == id && m_resources.at(i).userAdded){
            m_resources.removeAt(i);
            removed = true;
        }
    }
    for(int i = m_missing.size() - 1; i >= 0; --i){
        if(m_missing.at(i).id == id){
            m_missing.removeAt(i);
            removed = true;
        }
    }
    if(removed){
        saveUserResources();
        updateProtectedPaths();
        emit resourcesChanged();
    }
    return removed;
}

/*********************************
 *
 * resourceregistry.h
 *
 * Provisional registry of locally available bible resources. It is
 * the seed of the later library engine: resources get stable
 * identifiers, metadata is probed from the files, user added files
 * are persisted in QSettings. No content is copied or distributed.
 *
 **********************************/
#ifndef RESOURCEREGISTRY_H
#define RESOURCEREGISTRY_H

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

struct BibleResource
{
    QString id;             ///< stable identifier, e.g. "bible:kjv", "tanach:wlc"
    QString title;
    QString abbreviation;
    QString language;       ///< "he", "grc", "en", "de", "es", "pt" or "und"
    QString format;         ///< xmlReader::formatName()
    QString path;           ///< file or directory
    bool oldTestament = false;
    bool newTestament = false;
    bool userAdded = false;

    bool isValid() const { return !id.isEmpty(); }
    /** The file or directory exists and is readable. */
    bool isAvailable() const;
    QString displayName() const;
    QString formatLabel() const;
    QString languageName() const;

    static QString languageName(const QString &code);
};

/** A user added resource whose file is currently missing. */
struct MissingResource
{
    QString id;
    QString title;
    QString path;
};

class ResourceRegistry : public QObject
{
    Q_OBJECT

public:
    explicit ResourceRegistry(QObject *parent = nullptr);

    /** Application wide registry, created and loaded on first use. */
    static ResourceRegistry *instance();

    /** Rescans the library and the user added resources. */
    void reload();

    /** Scans a bibles directory (library layout) and registers what it finds. */
    void scanDirectory(const QString &biblesDirectory);

    /** All available resources, sorted by language and title. */
    QList<BibleResource> resources() const;

    /** Resource by id; an invalid resource if unknown or unavailable. */
    BibleResource resource(const QString &id) const;
    bool contains(const QString &id) const;

    /** Registered resource whose path is (or contains) the given file. */
    BibleResource resourceForPath(const QString &path) const;

    /** User added resources that are currently not readable. */
    QList<MissingResource> missingResources() const;

    /**
     * Registers a local bible file (or Tanach-XML directory) and
     * persists it. Returns an invalid resource and sets error if the
     * file cannot be read or has an unsupported format.
     */
    BibleResource addLocalResource(const QString &path, QString *error = nullptr);

    /** Removes a user added resource (also a missing one). */
    bool removeUserResource(const QString &id);

    /** Probes metadata of a file or directory without registering it. */
    static BibleResource probe(const QString &path, QString *error = nullptr);

    /** Language heuristics for a text sample (exposed for tests). */
    static QString detectLanguage(const QString &sample, const QString &abbreviation,
                                  const QString &declaredLanguage = QString());

    static QString userResourcesSettingsKey();

signals:
    void resourcesChanged();

private:
    BibleResource registerResource(BibleResource resource);
    void loadUserResources();
    void saveUserResources() const;
    void updateProtectedPaths() const;

    QList<BibleResource> m_resources;
    QList<MissingResource> m_missing;
};

#endif // RESOURCEREGISTRY_H

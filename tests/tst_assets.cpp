#include <QDirIterator>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>

/**
 * Checks the data files shipped in assets/: every JSON file must be
 * valid JSON (no comments, no trailing commas), and the abbreviation
 * files must have the documented structure (assets/abbreviations/info.md).
 */
class TestAssets : public QObject
{
    Q_OBJECT

private:
    static QJsonObject load(const QString &path, QString *error)
    {
        QFile file(path);
        if(!file.open(QIODevice::ReadOnly)){
            *error = file.errorString();
            return {};
        }
        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
        if(parseError.error != QJsonParseError::NoError){
            *error = QStringLiteral("%1 at offset %2").arg(parseError.errorString()).arg(parseError.offset);
            return {};
        }
        if(!document.isObject())
            *error = QStringLiteral("top level is not an object");
        return document.object();
    }

    static bool isStringArray(const QJsonValue &value)
    {
        if(!value.isArray() || value.toArray().isEmpty())
            return false;
        for(const QJsonValue &item : value.toArray())
            if(!item.isString() || item.toString().isEmpty())
                return false;
        return true;
    }

private slots:
    void jsonFilesAreValid_data()
    {
        QTest::addColumn<QString>("path");
        QDirIterator it(QStringLiteral(ASSETS_DIR), {QStringLiteral("*.json")},
                        QDir::Files, QDirIterator::Subdirectories);
        int count = 0;
        while(it.hasNext()){
            const QString path = it.next();
            QTest::newRow(qPrintable(QDir(QStringLiteral(ASSETS_DIR)).relativeFilePath(path))) << path;
            ++count;
        }
        QVERIFY(count >= 2);
    }

    void jsonFilesAreValid()
    {
        QFETCH(QString, path);
        QString error;
        load(path, &error);
        QVERIFY2(error.isEmpty(), qPrintable(error));
    }

    void abbreviationFiles()
    {
        QDirIterator it(QStringLiteral(ASSETS_DIR "/abbreviations"), {QStringLiteral("*.json")}, QDir::Files);
        int files = 0;
        while(it.hasNext()){
            const QString path = it.next();
            ++files;
            QString error;
            const QJsonObject root = load(path, &error);
            QVERIFY2(error.isEmpty(), qPrintable(error));

            QCOMPARE(root.value("code").toString() + ".json", QFileInfo(path).fileName());
            for(const char *key : {"encoding", "language", "native"})
                QVERIFY2(root.value(key).isString(), key);
            for(const char *key : {"dividers", "format", "multiples", "names", "groups"})
                QVERIFY2(root.value(key).isObject(), key);
            QVERIFY(isStringArray(root.value("dividers").toObject().value("verse")));
            QVERIFY(isStringArray(root.value("format").toObject().value("booknumber")));
            QVERIFY(isStringArray(root.value("arrangement")));

            const QJsonObject names = root.value("names").toObject();
            QVERIFY(names.size() >= 66);
            for(auto book = names.begin(); book != names.end(); ++book)
                QVERIFY2(isStringArray(book.value()), qPrintable(book.key()));

            const QJsonObject groups = root.value("groups").toObject();
            for(auto group = groups.begin(); group != groups.end(); ++group){
                QVERIFY2(group.value().isArray(), qPrintable(group.key()));
                for(const QJsonValue &book : group.value().toArray())
                    QVERIFY2(names.contains(book.toString()), qPrintable(group.key() + ": " + book.toString()));
            }
        }
        QVERIFY(files >= 1);
    }

    void englishAbbreviations()
    {
        QString error;
        const QJsonObject root = load(QStringLiteral(ASSETS_DIR "/abbreviations/en-US.json"), &error);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        const QJsonObject names = root.value("names").toObject();
        QCOMPARE(names.size(), 82);       // 39 OT, 16 deuterocanonical, 27 NT
        QCOMPARE(names.value("Genesis").toArray(), QJsonArray({"Gen", "Genesis"}));
        QVERIFY(names.contains("Revelation"));
        QVERIFY(names.contains("Psalm 151"));
        QCOMPARE(root.value("dividers").toObject().value("verse").toArray(), QJsonArray({":", "."}));
        QCOMPARE(root.value("format").toObject().value("booknumber").toArray(), QJsonArray({"arabic", "roman"}));
        QVERIFY(root.value("groups").toObject().contains("old testament"));
    }
};

QTEST_GUILESS_MAIN(TestAssets)
#include "tst_assets.moc"

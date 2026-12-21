#include <QTest>
#include <QTextEdit>
#include <QSaveFile>
#include <QTemporaryDir>
#include <QFile>
#include <QTextStream>

class TestDocumentSave : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir tempDir;

private slots:
    void initTestCase()
    {
        QVERIFY(tempDir.isValid());
    }

    void savePlainTextRoundTrip()
    {
        QString path = tempDir.filePath("test.txt");
        QString content = "Hello World\nLine two";

        QSaveFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        QTextStream out(&file);
        out << content;
        QVERIFY(file.commit());

        QFile readFile(path);
        QVERIFY(readFile.open(QIODevice::ReadOnly | QIODevice::Text));
        QTextStream in(&readFile);
        QString loaded = in.readAll();
        QCOMPARE(loaded, content);
    }

    void saveHtmlRoundTrip()
    {
        QTextEdit edit;
        edit.setHtml("<b>Bold</b> and <i>italic</i>");
        QString html = edit.toHtml();

        QString path = tempDir.filePath("test.html");
        QSaveFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        QTextStream out(&file);
        out << html;
        QVERIFY(file.commit());

        QFile readFile(path);
        QVERIFY(readFile.open(QIODevice::ReadOnly | QIODevice::Text));
        QTextStream in(&readFile);
        QString loaded = in.readAll();
        QVERIFY(loaded.contains("<b>Bold</b>") || loaded.contains("font-weight:700"));
    }

    void saveHebrewUtf8RoundTrip()
    {
        QString hebrew = QString::fromUtf8("בְּרֵאשִׁית בָּרָא אֱלֹהִים");
        QString path = tempDir.filePath("hebrew.txt");

        QSaveFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        QTextStream out(&file);
        out << hebrew;
        QVERIFY(file.commit());

        QFile readFile(path);
        QVERIFY(readFile.open(QIODevice::ReadOnly | QIODevice::Text));
        QTextStream in(&readFile);
        QString loaded = in.readAll();
        QCOMPARE(loaded, hebrew);
    }

    void saveGreekUtf8RoundTrip()
    {
        QString greek = QString::fromUtf8("Ἐν ἀρχῇ ἦν ὁ λόγος");
        QString path = tempDir.filePath("greek.txt");

        QSaveFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        QTextStream out(&file);
        out << greek;
        QVERIFY(file.commit());

        QFile readFile(path);
        QVERIFY(readFile.open(QIODevice::ReadOnly | QIODevice::Text));
        QTextStream in(&readFile);
        QString loaded = in.readAll();
        QCOMPARE(loaded, greek);
    }

    void saveToReadOnlyDirectoryFails()
    {
        QTemporaryDir readOnlyDir;
        QVERIFY(readOnlyDir.isValid());
        QFile::setPermissions(readOnlyDir.path(), QFileDevice::ReadOwner | QFileDevice::ExeOwner);

        QString path = readOnlyDir.filePath("shouldfail.txt");
        QSaveFile file(path);
        bool opened = file.open(QIODevice::WriteOnly | QIODevice::Text);
        if (opened) {
            QTextStream out(&file);
            out << "test";
            QVERIFY(!file.commit());
        }

        QFile::setPermissions(readOnlyDir.path(),
            QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
    }

    void textEditContentPreserved()
    {
        QTextEdit edit;
        edit.setPlainText("Test content with special chars: äöü ñ");
        QString path = tempDir.filePath("textedit.txt");

        QSaveFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        QTextStream out(&file);
        out << edit.toPlainText();
        QVERIFY(file.commit());

        QFile readFile(path);
        QVERIFY(readFile.open(QIODevice::ReadOnly | QIODevice::Text));
        QTextStream in(&readFile);
        QCOMPARE(in.readAll(), edit.toPlainText());
    }
};

QTEST_MAIN(TestDocumentSave)
#include "tst_documentsave.moc"

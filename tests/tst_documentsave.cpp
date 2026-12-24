#include <QFile>
#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTextDocument>
#include <QTextEdit>

#include "documentio.h"
#include "pathmanager.h"
#include "texteditor.h"
#include "testsupport.h"

class TestDocumentSave : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir settingsDir;
    QTemporaryDir tempDir;

    static QByteArray readAll(const QString &path)
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

private slots:
    void initTestCase()
    {
        QVERIFY(settingsDir.isValid());
        QVERIFY(tempDir.isValid());
        TestSupport::isolate(settingsDir.path(), "tst_documentsave");
    }

    void cleanup()
    {
        DocumentIO::setProtectedPaths({});
    }

    void savePlainTextAsUtf8()
    {
        QTextDocument document;
        document.setPlainText(QString::fromUtf8("Hello World\nLine two \u00e4\u00f6\u00fc"));
        const QString path = tempDir.filePath("plain.txt");
        QString error;
        QVERIFY2(DocumentIO::save(&document, path, &error), qPrintable(error));
        QCOMPARE(readAll(path), QString::fromUtf8("Hello World\nLine two \u00e4\u00f6\u00fc").toUtf8());
    }

    void saveHtmlContainsFormatting()
    {
        QTextDocument document;
        document.setHtml("<p><b>Bold</b> and <i>italic</i></p>");
        const QString path = tempDir.filePath("formatted.html");
        QVERIFY(DocumentIO::save(&document, path));
        const QString saved = QString::fromUtf8(readAll(path));
        QVERIFY(saved.contains("<!DOCTYPE HTML") || saved.contains("<html"));
        QVERIFY(saved.contains("font-weight:700"));
        QVERIFY(saved.contains("font-style:italic"));
        QVERIFY(saved.contains("<meta charset=\"utf-8\"", Qt::CaseInsensitive));
    }

    void unsupportedSuffixIsRejected()
    {
        QTextDocument document;
        document.setPlainText("x");
        QString error;
        QVERIFY(!DocumentIO::save(&document, tempDir.filePath("file.docx"), &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(!QFile::exists(tempDir.filePath("file.docx")));
    }

    void resourceFilesAreNeverOverwritten()
    {
        // An existing "resource" next to user files
        const QString resource = tempDir.filePath("resource/bible.xml");
        QVERIFY(TestSupport::writeFile(resource, "<bible/>"));
        QTextDocument document;
        document.setPlainText("overwrite attempt");

        QString error;
        QVERIFY(DocumentIO::isProtectedPath(resource));            // resource suffix
        QVERIFY(!DocumentIO::save(&document, resource, &error));
        QCOMPARE(readAll(resource), QByteArray("<bible/>"));

        // A registered resource directory protects all files below it
        DocumentIO::setProtectedPaths({tempDir.filePath("resource")});
        const QString inside = tempDir.filePath("resource/notes.html");
        QVERIFY(DocumentIO::isProtectedPath(inside));
        QVERIFY(!DocumentIO::save(&document, inside, &error));
        QVERIFY(!QFile::exists(inside));

        const QString outside = tempDir.filePath("notes.html");
        QVERIFY(!DocumentIO::isProtectedPath(outside));
        QVERIFY(DocumentIO::save(&document, outside, &error));
    }

    void libraryRootIsProtected()
    {
        const QString library = tempDir.filePath("library");
        QVERIFY(QDir().mkpath(library + "/bibles"));
        PathManager::setLibraryRoot(library);
        QVERIFY(DocumentIO::isProtectedPath(library + "/bibles/readme.txt"));
        QVERIFY(DocumentIO::isProtectedPath(library + "/new.html"));
        PathManager::setLibraryRoot(QString());
        QVERIFY(!DocumentIO::isProtectedPath(library + "/new.html"));
    }

    void failedWriteKeepsOriginal()
    {
        const QString directory = tempDir.filePath("readonly");
        QVERIFY(QDir().mkpath(directory));
        const QString path = directory + "/doc.txt";
        QVERIFY(TestSupport::writeFile(path, "original"));
        QFile::setPermissions(directory, QFileDevice::ReadOwner | QFileDevice::ExeOwner);

        QTextDocument document;
        document.setPlainText("replacement");
        QString error;
        const bool saved = DocumentIO::save(&document, path, &error);
        QFile::setPermissions(directory, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        if(saved)
            QSKIP("File system permissions are not enforced (e.g. running as root).");
        QVERIFY(!error.isEmpty());
        QCOMPARE(readAll(path), QByteArray("original"));
    }

    void editorSaveWritesCurrentFileAndClearsModified()
    {
        const QString path = tempDir.filePath("editor.html");
        QVERIFY(TestSupport::writeFile(path, "<html><body><p>Start</p></body></html>"));

        TextEditor editor;
        QVERIFY(editor.loadFile(path));
        QCOMPARE(editor.currentFile(), path);
        QVERIFY(!editor.editor()->document()->isModified());

        QTextCursor cursor(editor.editor()->document());
        cursor.movePosition(QTextCursor::End);
        cursor.insertText(" added");
        QVERIFY(editor.editor()->document()->isModified());

        QSignalSpy spy(&editor, &TextEditor::saved);
        QVERIFY(editor.save());                     // known file name: no dialog
        QCOMPARE(spy.count(), 1);
        QVERIFY(!editor.editor()->document()->isModified());
        QVERIFY(QString::fromUtf8(readAll(path)).contains("Start added"));
        QVERIFY(editor.windowTitle().contains("editor.html"));
    }

    void editorSavesPlainTextWithoutFormatting()
    {
        const QString path = tempDir.filePath("editor.txt");
        QVERIFY(TestSupport::writeFile(path, "line one\n"));
        TextEditor editor;
        QVERIFY(editor.loadFile(path));
        QTextCursor cursor(editor.editor()->document());
        cursor.movePosition(QTextCursor::End);
        cursor.insertText("line two");
        // Plain text without formatting: saved directly, no format question
        QVERIFY(editor.save());
        QCOMPARE(readAll(path), QByteArray("line one\nline two"));
    }

    void saveHebrewAndGreekUtf8RoundTrip()
    {
        const QString text = QString::fromUtf8("\u05d0\u05d1\u05d2 \u05d3\u05d4 / \u03b1\u03b2\u03b3 \u1f00\u03b4");
        QTextDocument document;
        document.setPlainText(text);
        const QString path = tempDir.filePath("scripts.txt");
        QVERIFY(DocumentIO::save(&document, path));
        QTextDocument loaded;
        QVERIFY(DocumentIO::load(&loaded, path));
        QCOMPARE(loaded.toPlainText(), text);
    }
};

QTEST_MAIN(TestDocumentSave)
#include "tst_documentsave.moc"

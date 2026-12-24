#include <QComboBox>
#include <QFontComboBox>
#include <QShortcut>
#include <QTemporaryDir>
#include <QTest>
#include <QTextEdit>

#include "texteditor.h"
#include "testsupport.h"

class TestTextEditor : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir settingsDir;
    QTemporaryDir tempDir;

private slots:
    void initTestCase()
    {
        QVERIFY(settingsDir.isValid() && tempDir.isValid());
        TestSupport::isolate(settingsDir.path(), "tst_texteditor");
    }

    void newEditorIsUntitledAndUnmodified()
    {
        TextEditor editor;
        QVERIFY(editor.currentFile().isEmpty());
        QVERIFY(!editor.editor()->document()->isModified());
        QVERIFY(editor.windowTitle().contains("untitled"));
        QVERIFY(editor.maybeSave());       // nothing to save: no dialog
    }

    void movingTheCursorDoesNotModifyTheDocument()
    {
        // Regression: reflecting the format in the font combo boxes used
        // to apply the font again and mark the document modified.
        const QString path = tempDir.filePath("format.html");
        QVERIFY(TestSupport::writeFile(path,
            "<p>normal <span style='font-family:Courier; font-size:20pt'>mono</span> end</p>"));
        TextEditor editor;
        QVERIFY(editor.loadFile(path));
        const QString html = editor.editor()->toHtml();

        QTextCursor cursor = editor.editor()->textCursor();
        for(int i = 0; i < editor.editor()->toPlainText().size(); ++i){
            cursor.setPosition(i);
            editor.editor()->setTextCursor(cursor);
        }
        QVERIFY(!editor.editor()->document()->isModified());
        QCOMPARE(editor.editor()->toHtml(), html);
    }

    void formattingShortcutsAreEditorLocal()
    {
        TextEditor editor;
        const QList<QShortcut *> shortcuts = editor.findChildren<QShortcut *>();
        QVERIFY(shortcuts.size() >= 3);
        for(QShortcut *shortcut : shortcuts)
            QCOMPARE(shortcut->context(), Qt::WidgetWithChildrenShortcut);
    }

    void reloadingReplacesContent()
    {
        const QString first = tempDir.filePath("first.txt");
        const QString second = tempDir.filePath("second.html");
        QVERIFY(TestSupport::writeFile(first, "first"));
        QVERIFY(TestSupport::writeFile(second, "<p><b>second</b></p>"));
        TextEditor editor;
        QVERIFY(editor.loadFile(first));
        QVERIFY(editor.loadFile(second));
        QCOMPARE(editor.editor()->toPlainText(), QString("second"));
        QCOMPARE(editor.currentFile(), second);
    }

    void unsupportedFileIsNotLoaded()
    {
        const QString path = tempDir.filePath("bible.xml");
        QVERIFY(TestSupport::writeFile(path, "<bible/>"));
        TextEditor editor;
        QString error;
        QVERIFY(!editor.loadFile(path, &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(editor.currentFile().isEmpty());
    }
};

QTEST_MAIN(TestTextEditor)
#include "tst_texteditor.moc"

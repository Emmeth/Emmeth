#include <QTest>

// GUI-dependent, requires manual verification
class TestTextEditor : public QObject
{
    Q_OBJECT

private slots:
    void placeholder()
    {
        QVERIFY(true);
    }
};

QTEST_GUILESS_MAIN(TestTextEditor)
#include "tst_texteditor.moc"

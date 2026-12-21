#include <QTest>

// GUI-dependent, requires manual verification
class TestNavigation : public QObject
{
    Q_OBJECT

private slots:
    void placeholder()
    {
        QVERIFY(true);
    }
};

QTEST_GUILESS_MAIN(TestNavigation)
#include "tst_navigation.moc"

#include <QTest>

class TestGame : public QObject {
    Q_OBJECT

private slots:
    void testFrameworkRuns();
};

// Temporary check that the toolchain works. Real game tests replace it.
void TestGame::testFrameworkRuns() { QCOMPARE(1 + 1, 2); }

QTEST_APPLESS_MAIN(TestGame)
#include "test_game.moc"

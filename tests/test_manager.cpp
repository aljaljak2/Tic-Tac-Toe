#include "GameManager.h"
#include <QLoggingCategory>
#include <QTest>

#include <atomic>
#include <latch>
#include <thread>
#include <vector>

using namespace ttt;

class TestManager : public QObject {
    Q_OBJECT

private slots:
    void createdGameCanBeFound();
    void unknownGameIsReported();
    void removedGameIsGone();
    void gamesAreIndependent();
    void snapshotDoesNotChangeLater();
    void onlyOneThreadWinsTheSameCell();
    void manyGamesRunInParallel();
    void initTestCase();
};

// The thread tests make thousands of moves. Logging has its own tests in test_logging.cpp.
void TestManager::initTestCase() { QLoggingCategory::setFilterRules("ttt.*=false"); }

void TestManager::createdGameCanBeFound() {
    GameManager manager;
    const QUuid id = manager.createGame();

    QVERIFY(manager.gameIds() == std::vector<QUuid>{id});
    QVERIFY(manager.snapshot(id).has_value());
}

void TestManager::unknownGameIsReported() {
    GameManager manager;
    const QUuid unknown = QUuid::createUuid();

    QVERIFY(!manager.makeMove(unknown, Player::X, 0, 0).has_value());
    QVERIFY(!manager.snapshot(unknown).has_value());
    QVERIFY(!manager.removeGame(unknown));
}

void TestManager::removedGameIsGone() {
    GameManager manager;
    const QUuid id = manager.createGame();

    QVERIFY(manager.removeGame(id));
    QVERIFY(!manager.removeGame(id));
    QVERIFY(!manager.makeMove(id, Player::X, 0, 0).has_value());
    QVERIFY(manager.gameIds().empty());
}

void TestManager::gamesAreIndependent() {
    GameManager manager;
    const QUuid first = manager.createGame();
    const QUuid second = manager.createGame();

    QVERIFY(manager.makeMove(first, Player::X, 1, 1) == MoveResult::Ok);

    QCOMPARE(manager.snapshot(first)->history.size(), 1U);
    QCOMPARE(manager.snapshot(second)->history.size(), 0U);
    QVERIFY(manager.makeMove(second, Player::X, 1, 1) == MoveResult::Ok);
}

void TestManager::snapshotDoesNotChangeLater() {
    GameManager manager;
    const QUuid id = manager.createGame();
    const auto before = manager.snapshot(id);

    QVERIFY(manager.makeMove(id, Player::X, 0, 0) == MoveResult::Ok);

    QVERIFY(before->history.empty());
    QVERIFY(!before->board.cellAt(0, 0).has_value());
}

void TestManager::onlyOneThreadWinsTheSameCell() {
    constexpr int threadCount = 8;
    constexpr int rounds = 200; // a race may not show up on the first try

    GameManager manager;
    for (int round = 0; round < rounds; ++round) {
        const QUuid id = manager.createGame();
        std::atomic<int> accepted = 0;
        std::latch start(threadCount); // makes all threads begin at the same moment

        {
            std::vector<std::thread> threads;
            for (int i = 0; i < threadCount; ++i) {
                threads.emplace_back([&] {
                    start.arrive_and_wait();
                    if (manager.makeMove(id, Player::X, 1, 1) == MoveResult::Ok) {
                        ++accepted;
                    }
                });
            }
            for (std::thread &thread : threads) {
                thread.join();
            }
        }

        QCOMPARE(accepted.load(), 1);
        QCOMPARE(manager.snapshot(id)->history.size(), 1U);
    }
}

void TestManager::manyGamesRunInParallel() {
    constexpr int threadCount = 8;
    constexpr int gamesPerThread = 100;

    GameManager manager;
    std::atomic<int> finishedCorrectly = 0;
    std::latch start(threadCount);

    {
        std::vector<std::thread> threads;
        for (int i = 0; i < threadCount; ++i) {
            threads.emplace_back([&] {
                start.arrive_and_wait();
                for (int gameNumber = 0; gameNumber < gamesPerThread; ++gameNumber) {
                    // X takes the top row while O plays in the middle row.
                    const QUuid id = manager.createGame();
                    manager.makeMove(id, Player::X, 0, 0);
                    manager.makeMove(id, Player::O, 1, 0);
                    manager.makeMove(id, Player::X, 0, 1);
                    manager.makeMove(id, Player::O, 1, 1);
                    manager.makeMove(id, Player::X, 0, 2);

                    // QVERIFY must stay on the main thread, so only count the results here.
                    const auto game = manager.snapshot(id);
                    if (game && game->status == GameStatus::XWon && manager.removeGame(id)) {
                        ++finishedCorrectly;
                    }
                }
            });
        }
        for (std::thread &thread : threads) {
            thread.join();
        }
    }

    QCOMPARE(finishedCorrectly.load(), threadCount * gamesPerThread);
    QVERIFY(manager.gameIds().empty());
}

QTEST_APPLESS_MAIN(TestManager)
#include "test_manager.moc"
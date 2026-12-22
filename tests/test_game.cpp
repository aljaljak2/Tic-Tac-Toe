#include "Board.h"

#include <QTest>

using namespace ttt;

class TestGame : public QObject {
    Q_OBJECT

private slots:
    void newBoardIsEmpty();
    void placeChangesOnlyOneCell();
    void isInsideRejectsCoordinatesOffTheBoard();
    void boardIsFullOnlyAfterLastCell();
};

void TestGame::newBoardIsEmpty() {
    const Board board;
    for (int row = 0; row < Board::Size; ++row) {
        for (int col = 0; col < Board::Size; ++col) {
            QVERIFY(!board.cellAt(row, col).has_value());
        }
    }
    QVERIFY(!board.isFull());
}

void TestGame::placeChangesOnlyOneCell() {
    Board board;
    board.place(Player::X, 0, 2);

    QVERIFY(board.cellAt(0, 2) == Player::X);
    QVERIFY(!board.cellAt(2, 0).has_value()); // catches swapped row and column
}

void TestGame::isInsideRejectsCoordinatesOffTheBoard() {
    QVERIFY(Board::isInside(0, 0));
    QVERIFY(Board::isInside(2, 2));
    QVERIFY(!Board::isInside(-1, 0));
    QVERIFY(!Board::isInside(0, -1));
    QVERIFY(!Board::isInside(3, 0));
    QVERIFY(!Board::isInside(0, 3));
}

void TestGame::boardIsFullOnlyAfterLastCell() {
    Board board;
    for (int row = 0; row < Board::Size; ++row) {
        for (int col = 0; col < Board::Size; ++col) {
            QVERIFY(!board.isFull());
            board.place(Player::X, row, col);
        }
    }
    QVERIFY(board.isFull());
}

QTEST_APPLESS_MAIN(TestGame)
#include "test_game.moc"
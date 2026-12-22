#include "Board.h"
#include "Game.h"

#include <QList>
#include <QTest>

using namespace ttt;

namespace {

// Tests number the cells 0 to 8, left to right and top to bottom, to keep move lists short.
MoveResult playCell(Game &game, int cell) {
    return game.makeMove(game.currentPlayer(), cell / Board::Size, cell % Board::Size);
}

// Plays the cells in order, with X and O taking turns.
Game playGame(const QList<int> &cells) {
    Game game;
    for (const int cell : cells) {
        if (playCell(game, cell) != MoveResult::Ok) {
            qFatal("The test contains an invalid move: cell %d", cell);
        }
    }
    return game;
}

} // namespace

class TestGame : public QObject {
    Q_OBJECT

private slots:
    void newBoardIsEmpty();
    void placeChangesOnlyOneCell();
    void isInsideRejectsCoordinatesOffTheBoard();
    void boardIsFullOnlyAfterLastCell();
    void newGameStartsWithX();
    void playersTakeTurns();
    void completedLineWins_data();
    void completedLineWins();
    void fullBoardWithoutLineIsDraw();
    void winOnNinthMoveIsNotDraw();
    void invalidMoveIsRejectedAndChangesNothing_data();
    void invalidMoveIsRejectedAndChangesNothing();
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

void TestGame::newGameStartsWithX() {
    const Game game;
    QVERIFY(game.status() == GameStatus::InProgress);
    QVERIFY(game.currentPlayer() == Player::X);
    QVERIFY(game.history().empty());
}

void TestGame::playersTakeTurns() {
    Game game;
    QVERIFY(game.makeMove(Player::X, 0, 0) == MoveResult::Ok);
    QVERIFY(game.currentPlayer() == Player::O);
    QVERIFY(game.makeMove(Player::O, 1, 2) == MoveResult::Ok);
    QVERIFY(game.currentPlayer() == Player::X);

    const std::vector<Move> expected{{Player::X, 0, 0}, {Player::O, 1, 2}};
    QVERIFY(game.history() == expected);
}

void TestGame::completedLineWins_data() {
    QTest::addColumn<QList<int>>("line");
    QTest::addColumn<QList<int>>("otherCells"); // the opponent's moves, which never form a line

    QTest::newRow("top row") << QList<int>{0, 1, 2} << QList<int>{3, 4, 8};
    QTest::newRow("middle row") << QList<int>{3, 4, 5} << QList<int>{0, 1, 8};
    QTest::newRow("bottom row") << QList<int>{6, 7, 8} << QList<int>{0, 1, 5};
    QTest::newRow("left column") << QList<int>{0, 3, 6} << QList<int>{1, 4, 8};
    QTest::newRow("middle column") << QList<int>{1, 4, 7} << QList<int>{0, 3, 8};
    QTest::newRow("right column") << QList<int>{2, 5, 8} << QList<int>{0, 3, 7};
    QTest::newRow("diagonal") << QList<int>{0, 4, 8} << QList<int>{1, 2, 3};
    QTest::newRow("anti-diagonal") << QList<int>{2, 4, 6} << QList<int>{0, 1, 5};
}

void TestGame::completedLineWins() {
    QFETCH(const QList<int>, line);
    QFETCH(const QList<int>, otherCells);

    // X moves first and completes the line on the fifth move.
    Game xGame = playGame({line[0], otherCells[0], line[1], otherCells[1]});
    QVERIFY(xGame.status() == GameStatus::InProgress);
    QVERIFY(playCell(xGame, line[2]) == MoveResult::Ok);
    QVERIFY(xGame.status() == GameStatus::XWon);

    // O moves second and completes the same line on the sixth move.
    Game oGame = playGame({otherCells[0], line[0], otherCells[1], line[1], otherCells[2]});
    QVERIFY(oGame.status() == GameStatus::InProgress);
    QVERIFY(playCell(oGame, line[2]) == MoveResult::Ok);
    QVERIFY(oGame.status() == GameStatus::OWon);
}

void TestGame::fullBoardWithoutLineIsDraw() {
    // X O X
    // X O O
    // O X X
    const Game game = playGame({0, 1, 2, 4, 3, 5, 7, 6, 8});
    QVERIFY(game.status() == GameStatus::Draw);
}

void TestGame::winOnNinthMoveIsNotDraw() {
    // X X X   <- the last move is the top right corner
    // O O X
    // X O O
    const Game game = playGame({0, 3, 1, 4, 5, 7, 6, 8, 2});
    QVERIFY(game.board().isFull());
    QVERIFY(game.status() == GameStatus::XWon);
}

void TestGame::invalidMoveIsRejectedAndChangesNothing_data() {
    QTest::addColumn<QList<int>>("movesBefore");
    QTest::addColumn<Player>("player");
    QTest::addColumn<int>("row");
    QTest::addColumn<int>("col");
    QTest::addColumn<MoveResult>("expected");

    const QList<int> noMoves;
    const QList<int> xInCenter{4};
    const QList<int> xWon{0, 3, 1, 4, 2};

    QTest::newRow("row too small") << noMoves << Player::X << -1 << 0 << MoveResult::OutOfRange;
    QTest::newRow("row too big") << noMoves << Player::X << 3 << 0 << MoveResult::OutOfRange;
    QTest::newRow("column too small") << noMoves << Player::X << 0 << -1 << MoveResult::OutOfRange;
    QTest::newRow("column too big") << noMoves << Player::X << 0 << 3 << MoveResult::OutOfRange;
    QTest::newRow("occupied cell") << xInCenter << Player::O << 1 << 1 << MoveResult::CellOccupied;
    QTest::newRow("O moves first") << noMoves << Player::O << 0 << 0 << MoveResult::WrongTurn;
    QTest::newRow("X moves twice") << xInCenter << Player::X << 0 << 0 << MoveResult::WrongTurn;
    QTest::newRow("game is over") << xWon << Player::O << 2 << 2 << MoveResult::GameOver;

    // When several rules are broken, the documented check order decides the reason.
    QTest::newRow("over, then range") << xWon << Player::O << 9 << 9 << MoveResult::GameOver;
    QTest::newRow("turn, then range") << noMoves << Player::O << 9 << 9 << MoveResult::WrongTurn;
}

void TestGame::invalidMoveIsRejectedAndChangesNothing() {
    QFETCH(const QList<int>, movesBefore);
    QFETCH(const Player, player);
    QFETCH(const int, row);
    QFETCH(const int, col);
    QFETCH(const MoveResult, expected);

    Game game = playGame(movesBefore);
    const Game before = game;

    QVERIFY(game.makeMove(player, row, col) == expected);
    QVERIFY(game == before); // compares the board, turn, status, history and line counters
}
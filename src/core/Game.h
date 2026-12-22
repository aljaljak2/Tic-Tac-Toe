#pragma once

#include "Board.h"
#include "Types.h"

#include <array>
#include <vector>

namespace ttt {

// A read-only copy of everything a user interface needs to draw a game.
struct GameSnapshot {
    Board board;
    GameStatus status;
    Player currentPlayer;
    std::vector<Move> history;
};

// The rules of one game: turns, move validation, win and draw detection.
// Not thread-safe on purpose. GameManager is responsible for locking.
class Game {
public:
    // Plays a move, or returns the reason why it is not allowed.
    // A rejected move does not change the game in any way.
    MoveResult makeMove(Player player, int row, int col);

    GameStatus status() const { return m_status; }

    // The player whose turn it is. Only meaningful while the game is in progress.
    Player currentPlayer() const { return m_currentPlayer; }

    const Board &board() const { return m_board; }
    const std::vector<Move> &history() const { return m_history; }

    GameSnapshot snapshot() const;

    bool operator==(const Game &) const = default;

private:
    MoveResult validateMove(Player player, int row, int col) const;

    // Adds the move to the line counters and returns true if it completed a line.
    bool updateLineCounters(Player player, int row, int col);

    Board m_board;
    GameStatus m_status = GameStatus::InProgress;
    Player m_currentPlayer = Player::X;
    std::vector<Move> m_history;

    // One counter per line: X adds 1 and O subtracts 1. A line is complete when its counter
    // reaches +Size or -Size, so a win is found in O(1) without scanning the board.
    std::array<int, Board::Size> m_rows{};
    std::array<int, Board::Size> m_cols{};
    int m_diagonal = 0;
    int m_antiDiagonal = 0;
};

} // namespace ttt
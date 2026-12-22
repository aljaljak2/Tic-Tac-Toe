#include "Game.h"

#include <cstdlib>

namespace ttt {

MoveResult Game::makeMove(Player player, int row, int col) {
    const MoveResult result = validateMove(player, row, col);
    if (result != MoveResult::Ok) {
        return result;
    }

    m_board.place(player, row, col);
    m_history.push_back({player, row, col});

    // Check for a win before a draw: the ninth move can fill the board and also win.
    if (updateLineCounters(player, row, col)) {
        m_status = player == Player::X ? GameStatus::XWon : GameStatus::OWon;
    } else if (m_board.isFull()) {
        m_status = GameStatus::Draw;
    } else {
        m_currentPlayer = player == Player::X ? Player::O : Player::X;
    }
    return MoveResult::Ok;
}

GameSnapshot Game::snapshot() const { return {m_board, m_status, m_currentPlayer, m_history}; }

MoveResult Game::validateMove(Player player, int row, int col) const {
    if (m_status != GameStatus::InProgress) {
        return MoveResult::GameOver;
    }
    if (player != m_currentPlayer) {
        return MoveResult::WrongTurn;
    }
    if (!Board::isInside(row, col)) {
        return MoveResult::OutOfRange;
    }
    if (m_board.cellAt(row, col).has_value()) {
        return MoveResult::CellOccupied;
    }
    return MoveResult::Ok;
}

bool Game::updateLineCounters(Player player, int row, int col) {
    const int value = player == Player::X ? 1 : -1;
    const auto addAndCheck = [value](int &counter) {
        counter += value;
        return std::abs(counter) == Board::Size;
    };

    // Every affected counter must be updated, so do not return early on the first win.
    bool won = addAndCheck(m_rows[row]);
    won |= addAndCheck(m_cols[col]);
    if (row == col) {
        won |= addAndCheck(m_diagonal);
    }
    if (row + col == Board::Size - 1) {
        won |= addAndCheck(m_antiDiagonal);
    }
    return won;
}

} // namespace ttt

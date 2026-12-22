#pragma once

namespace ttt {

enum class Player { X, O };

enum class GameStatus { InProgress, XWon, OWon, Draw };

// Invalid moves are expected input, so they are reported as values, not exceptions.
enum class MoveResult { Ok, OutOfRange, CellOccupied, WrongTurn, GameOver };

struct Move {
    Player player;
    int row;
    int col;

    bool operator==(const Move &) const = default;
};

} // namespace ttt
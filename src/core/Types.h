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

// Fixed names for the log file. They have no spaces, so a log line is easy to search and split.
const char *toString(Player player);
const char *toString(GameStatus status);
const char *toString(MoveResult result);

} // namespace ttt
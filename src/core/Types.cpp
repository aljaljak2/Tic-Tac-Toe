#include "Types.h"

namespace ttt {

// The switches have no default case, so the compiler warns when a new value is not handled.

const char *toString(Player player) {
    switch (player) {
    case Player::X:
        return "X";
    case Player::O:
        return "O";
    }
    return "unknown";
}

const char *toString(GameStatus status) {
    switch (status) {
    case GameStatus::InProgress:
        return "in_progress";
    case GameStatus::XWon:
        return "x_won";
    case GameStatus::OWon:
        return "o_won";
    case GameStatus::Draw:
        return "draw";
    }
    return "unknown";
}

const char *toString(MoveResult result) {
    switch (result) {
    case MoveResult::Ok:
        return "ok";
    case MoveResult::OutOfRange:
        return "out_of_range";
    case MoveResult::CellOccupied:
        return "cell_occupied";
    case MoveResult::WrongTurn:
        return "wrong_turn";
    case MoveResult::GameOver:
        return "game_over";
    }
    return "unknown";
}

} // namespace ttt
#pragma once

#include "Game.h"

#include <QUuid>

#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <vector>

namespace ttt {

// Owns all running games. Every public function can be called from any thread.
//
// There are two levels of locks: one for the list of games and one for each game. The list is
// locked only long enough to find a game, so games do not block each other while a move is played.
// They share only the log file, which has its own short lock.
class GameManager {
public:
    QUuid createGame();

    // Returns false if there is no game with this ID.
    bool removeGame(const QUuid &id);

    // Returns an empty optional if there is no game with this ID. That is not a rule of the
    // game, so it is kept separate from MoveResult.
    std::optional<MoveResult> makeMove(const QUuid &id, Player player, int row, int col);

    // Returns a copy, so the caller never holds a reference to a game that another thread changes.
    std::optional<GameSnapshot> snapshot(const QUuid &id) const;

    // The IDs of all games, in no particular order.
    std::vector<QUuid> gameIds() const;

private:
    struct Entry {
        std::mutex mutex; // protects game
        Game game;
    };

    // Returns nullptr if there is no game with this ID. The shared_ptr keeps the game alive for
    // the caller even if another thread removes it from the list at the same time.
    std::shared_ptr<Entry> findEntry(const QUuid &id) const;

    mutable std::shared_mutex m_gamesMutex; // protects m_games, but not the games inside it
    std::map<QUuid, std::shared_ptr<Entry>> m_games;
};

} // namespace ttt
#include "GameManager.h"

#include "Logging.h"

#include <utility>

namespace ttt {

namespace {

QByteArray idText(const QUuid &id) { return id.toByteArray(QUuid::WithoutBraces); }

} // namespace

QUuid GameManager::createGame() {
    const QUuid id = QUuid::createUuid();
    auto entry = std::make_shared<Entry>();

    {
        const std::unique_lock lock(m_gamesMutex);
        m_games.emplace(id, std::move(entry));
    }
    qCInfo(lcManager, "event=game_created game=%s", idText(id).constData());
    return id;
}

bool GameManager::removeGame(const QUuid &id) {
    bool removed = false;
    {
        const std::unique_lock lock(m_gamesMutex);
        removed = m_games.erase(id) > 0;
    }

    if (removed) {
        qCInfo(lcManager, "event=game_removed game=%s", idText(id).constData());
    } else {
        qCWarning(lcManager, "event=remove_rejected game=%s reason=unknown_game",
                  idText(id).constData());
    }
    return removed;
}

std::optional<MoveResult> GameManager::makeMove(const QUuid &id, Player player, int row, int col) {
    const std::shared_ptr<Entry> entry = findEntry(id);
    if (!entry) {
        qCWarning(lcManager,
                  "event=move_rejected game=%s player=%s row=%d col=%d reason=unknown_game",
                  idText(id).constData(), toString(player), row, col);
        return std::nullopt;
    }

    // Log while the game is locked, so the log has the moves in the order they were played.
    const std::scoped_lock lock(entry->mutex);
    const MoveResult result = entry->game.makeMove(player, row, col);
    if (result != MoveResult::Ok) {
        qCWarning(lcGame, "event=move_rejected game=%s player=%s row=%d col=%d reason=%s",
                  idText(id).constData(), toString(player), row, col, toString(result));
        return result;
    }

    qCInfo(lcGame, "event=move_accepted game=%s player=%s row=%d col=%d", idText(id).constData(),
           toString(player), row, col);
    if (entry->game.status() != GameStatus::InProgress) {
        qCInfo(lcGame, "event=game_finished game=%s status=%s", idText(id).constData(),
               toString(entry->game.status()));
    }
    return result;
}

std::optional<GameSnapshot> GameManager::snapshot(const QUuid &id) const {
    const std::shared_ptr<Entry> entry = findEntry(id);
    if (!entry) {
        return std::nullopt;
    }

    const std::scoped_lock lock(entry->mutex);
    return entry->game.snapshot();
}

std::vector<QUuid> GameManager::gameIds() const {
    const std::shared_lock lock(m_gamesMutex);
    std::vector<QUuid> ids;
    ids.reserve(m_games.size());
    for (const auto &[id, entry] : m_games) {
        ids.push_back(id);
    }
    return ids;
}

std::shared_ptr<GameManager::Entry> GameManager::findEntry(const QUuid &id) const {
    const std::shared_lock lock(m_gamesMutex);
    const auto it = m_games.find(id);
    return it != m_games.end() ? it->second : nullptr;
}

} // namespace ttt
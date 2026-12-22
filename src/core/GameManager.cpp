#include "GameManager.h"

#include <utility>

namespace ttt {

QUuid GameManager::createGame() {
    const QUuid id = QUuid::createUuid();
    auto entry = std::make_shared<Entry>();

    const std::unique_lock lock(m_gamesMutex);
    m_games.emplace(id, std::move(entry));
    return id;
}

bool GameManager::removeGame(const QUuid &id) {
    const std::unique_lock lock(m_gamesMutex);
    return m_games.erase(id) > 0;
}

std::optional<MoveResult> GameManager::makeMove(const QUuid &id, Player player, int row, int col) {
    const std::shared_ptr<Entry> entry = findEntry(id);
    if (!entry) {
        return std::nullopt;
    }

    const std::scoped_lock lock(entry->mutex);
    return entry->game.makeMove(player, row, col);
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
#pragma once

#include "Types.h"

#include <array>
#include <optional>

namespace ttt {

// Stores the marks on the grid. It knows nothing about turns or winning; that is Game's job.
class Board {
public:
    static constexpr int Size = 3;

    // An empty optional means that the cell is free.
    using Cell = std::optional<Player>;

    static bool isInside(int row, int col);

    // Precondition: isInside(row, col).
    Cell cellAt(int row, int col) const;

    // Precondition: the cell is inside the board and free.
    void place(Player player, int row, int col);

    bool isFull() const;
    bool operator==(const Board &) const = default;

private:
    std::array<std::array<Cell, Size>, Size> m_cells{};
    int m_markCount = 0;
};

} // namespace ttt
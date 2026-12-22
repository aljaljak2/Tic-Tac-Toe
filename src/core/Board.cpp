#include "Board.h"

#include <QtAssert>

namespace ttt {

bool Board::isInside(int row, int col) { return row >= 0 && row < Size && col >= 0 && col < Size; }

Board::Cell Board::cellAt(int row, int col) const {
    Q_ASSERT(isInside(row, col));
    return m_cells[row][col];
}

void Board::place(Player player, int row, int col) {
    Q_ASSERT(isInside(row, col));
    Q_ASSERT(!m_cells[row][col].has_value());
    m_cells[row][col] = player;
    ++m_markCount;
}

bool Board::isFull() const { return m_markCount == Size * Size; }

} // namespace ttt
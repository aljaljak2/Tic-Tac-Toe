#pragma once

#include "GameManager.h"

#include <QLabel>
#include <QPushButton>
#include <QUuid>
#include <QWidget>

#include <array>

namespace ttt {

// Shows one game and turns clicks into moves. All game rules are in ttt_core.
class MainWindow : public QWidget {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void startNewGame();
    void playCell(int row, int col);
    void updateView();

    GameManager m_manager;
    QUuid m_gameId;
    // The window is the parent of these widgets, so Qt deletes them together with it.
    QLabel *m_statusLabel;
    std::array<std::array<QPushButton *, Board::Size>, Board::Size> m_cells{};
};

} // namespace ttt
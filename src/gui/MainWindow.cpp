#include "MainWindow.h"

#include <QGridLayout>
#include <QVBoxLayout>

namespace ttt {

namespace {

QString describe(const GameSnapshot &game) {
    switch (game.status) {
    case GameStatus::InProgress:
        return game.currentPlayer == Player::X ? "X to move" : "O to move";
    case GameStatus::XWon:
        return "X won";
    case GameStatus::OWon:
        return "O won";
    case GameStatus::Draw:
        return "Draw";
    }
    return "Unknown status";
}

} // namespace

MainWindow::MainWindow(QWidget *parent) : QWidget(parent), m_statusLabel(new QLabel) {
    setWindowTitle("Tic-Tac-Toe");
    m_statusLabel->setAlignment(Qt::AlignCenter);

    auto *grid = new QGridLayout;
    for (int row = 0; row < Board::Size; ++row) {
        for (int col = 0; col < Board::Size; ++col) {
            auto *cell = new QPushButton;
            cell->setFixedSize(100, 100);
            cell->setStyleSheet("font-size: 40px");
            grid->addWidget(cell, row, col);
            m_cells[row][col] = cell;
            connect(cell, &QPushButton::clicked, this, [this, row, col] { playCell(row, col); });
        }
    }

    auto *newGameButton = new QPushButton("New game");
    connect(newGameButton, &QPushButton::clicked, this, &MainWindow::startNewGame);

    // Places the widgets from top to bottom and makes this window their parent.
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(m_statusLabel);
    layout->addLayout(grid);
    layout->addWidget(newGameButton);

    startNewGame();
}

void MainWindow::startNewGame() {
    if (!m_gameId.isNull()) {
        m_manager.removeGame(m_gameId);
    }
    m_gameId = m_manager.createGame();
    updateView();
}

void MainWindow::playCell(int row, int col) {
    const auto game = m_manager.snapshot(m_gameId);
    if (!game) {
        return;
    }
    // The core rejects and logs an invalid click, for example on a taken cell.
    m_manager.makeMove(m_gameId, game->currentPlayer, row, col);
    updateView();
}

void MainWindow::updateView() {
    const auto game = m_manager.snapshot(m_gameId);
    if (!game) {
        return;
    }
    m_statusLabel->setText(describe(*game));
    for (int row = 0; row < Board::Size; ++row) {
        for (int col = 0; col < Board::Size; ++col) {
            const Board::Cell cell = game->board.cellAt(row, col);
            m_cells[row][col]->setText(!cell ? "" : *cell == Player::X ? "X" : "O");
        }
    }
}

} // namespace ttt
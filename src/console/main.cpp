#include "GameManager.h"
#include "Logging.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QFile>
#include <QStringList>
#include <QSysInfo>
#include <QTextStream>

#include <optional>
#include <vector>

using namespace ttt;

namespace {

QString playerName(Player player) { return player == Player::X ? "X" : "O"; }

QString describe(MoveResult result) {
    switch (result) {
    case MoveResult::Ok:
        return "Move accepted.";
    case MoveResult::OutOfRange:
        return "That cell is outside the board.";
    case MoveResult::CellOccupied:
        return "That cell is already taken.";
    case MoveResult::WrongTurn:
        return "It is the other player's turn.";
    case MoveResult::GameOver:
        return "This game is already over.";
    }
    return "Unknown result.";
}

QString describe(const GameSnapshot &game) {
    switch (game.status) {
    case GameStatus::InProgress:
        return playerName(game.currentPlayer) + " to move";
    case GameStatus::XWon:
        return "X won";
    case GameStatus::OWon:
        return "O won";
    case GameStatus::Draw:
        return "Draw";
    }
    return "Unknown status";
}

std::optional<Player> parsePlayer(const QString &text) {
    if (text.toUpper() == "X") {
        return Player::X;
    }
    if (text.toUpper() == "O") {
        return Player::O;
    }
    return std::nullopt;
}

// Reads commands and prints the answers. All game rules are in ttt_core.
class Console {
public:
    // echoCommands prints each command, so the output of a script can be followed.
    Console(QTextStream &input, QTextStream &output, bool echoCommands)
        : m_input(input), m_output(output), m_echoCommands(echoCommands) {}

    // Runs until "quit" or the end of the input.
    void run();

private:
    void execute(const QStringList &words);

    void printHelp();
    void createGame();
    void listGames();
    void selectGame(const QStringList &words);
    void makeMove(const QStringList &words);
    void showGame();
    void showHistory();

    // Returns the selected game, or prints a hint and returns nothing.
    std::optional<GameSnapshot> selectedGame();

    QTextStream &m_input;
    QTextStream &m_output;
    bool m_echoCommands;

    GameManager m_manager;
    std::vector<QUuid> m_games; // game 1 is at index 0, so users can type numbers and not IDs
    std::size_t m_selected = 0; // the number of the selected game, or 0 if there is none
};

void Console::run() {
    m_output << "Tic-Tac-Toe. Type \"help\" to see the commands.\n";

    while (true) {
        m_output << "> " << Qt::flush;
        QString line;
        if (!m_input.readLineInto(&line)) {
            m_output << '\n';
            return;
        }
        if (m_echoCommands) {
            m_output << line << '\n';
        }

        const QStringList words = line.simplified().split(' ', Qt::SkipEmptyParts);
        if (words.isEmpty() || words[0].startsWith('#')) {
            continue;
        }
        if (words[0] == "quit") {
            return;
        }
        execute(words);
    }
}

void Console::execute(const QStringList &words) {
    const QString &command = words[0];
    if (command == "help") {
        printHelp();
    } else if (command == "new") {
        createGame();
    } else if (command == "list") {
        listGames();
    } else if (command == "use") {
        selectGame(words);
    } else if (command == "move") {
        makeMove(words);
    } else if (command == "show") {
        showGame();
    } else if (command == "history") {
        showHistory();
    } else {
        m_output << "Unknown command. Type \"help\" to see the commands.\n";
    }
}

void Console::printHelp() {
    m_output << "new                      start a new game and select it\n"
                "list                     show all games\n"
                "use <number>             select another game\n"
                "move <X|O> <row> <col>   play a move; rows and columns are 0 to 2\n"
                "show                     show the board\n"
                "history                  show all moves of the game\n"
                "quit                     leave the program\n";
}

void Console::createGame() {
    m_games.push_back(m_manager.createGame());
    m_selected = m_games.size();
    showGame();
}

void Console::listGames() {
    if (m_games.empty()) {
        m_output << "There are no games. Type \"new\" to start one.\n";
        return;
    }
    for (std::size_t number = 1; number <= m_games.size(); ++number) {
        if (const auto game = m_manager.snapshot(m_games[number - 1])) {
            m_output << (number == m_selected ? "* " : "  ") << "Game " << number << ": "
                     << describe(*game) << '\n';
        }
    }
}

void Console::selectGame(const QStringList &words) {
    const std::size_t number = words.size() == 2 ? words[1].toUInt() : 0; // 0 if not a number
    if (number < 1 || number > m_games.size()) {
        m_output << "Usage: use <number>. Type \"list\" to see the games.\n";
        return;
    }
    m_selected = number;
    showGame();
}

void Console::makeMove(const QStringList &words) {
    if (!selectedGame()) {
        return;
    }

    bool rowIsNumber = false;
    bool colIsNumber = false;
    const auto player = parsePlayer(words.value(1));
    const int row = words.value(2).toInt(&rowIsNumber);
    const int col = words.value(3).toInt(&colIsNumber);
    if (words.size() != 4 || !player || !rowIsNumber || !colIsNumber) {
        m_output << "Usage: move <X|O> <row> <col>, for example: move X 0 2\n";
        return;
    }

    const auto result = m_manager.makeMove(m_games[m_selected - 1], *player, row, col);
    if (result == MoveResult::Ok) {
        showGame();
    } else if (result) {
        m_output << "Invalid move. " << describe(*result) << '\n';
    }
}

void Console::showGame() {
    const auto game = selectedGame();
    if (!game) {
        return;
    }

    m_output << "Game " << m_selected << ": " << describe(*game) << "\n\n    0   1   2\n";
    for (int row = 0; row < Board::Size; ++row) {
        QStringList cells;
        for (int col = 0; col < Board::Size; ++col) {
            const Board::Cell cell = game->board.cellAt(row, col);
            cells << (cell ? playerName(*cell) : ".");
        }
        m_output << ' ' << row << "  " << cells.join(" | ") << '\n';
    }
    m_output << '\n';
}

void Console::showHistory() {
    const auto game = selectedGame();
    if (!game) {
        return;
    }
    if (game->history.empty()) {
        m_output << "No moves yet.\n";
    }
    for (std::size_t i = 0; i < game->history.size(); ++i) {
        const Move &move = game->history[i];
        m_output << i + 1 << ". " << playerName(move.player) << ' ' << move.row << ' ' << move.col
                 << '\n';
    }
}

std::optional<GameSnapshot> Console::selectedGame() {
    if (m_selected == 0) {
        m_output << "No game is selected. Type \"new\" to start one.\n";
        return std::nullopt;
    }
    return m_manager.snapshot(m_games[m_selected - 1]);
}

} // namespace

int main(int argc, char *argv[]) {
    const QCoreApplication app(argc, argv);

    QCommandLineParser parser;
    parser.setApplicationDescription("Tic-Tac-Toe for two players in the terminal.");
    parser.addHelpOption();
    parser.addPositionalArgument("script", "Optional file with commands to run.", "[script]");
    const QCommandLineOption logFileOption(
        "log-file", "Write the log to <path> instead of a new file in ./logs.", "path",
        defaultLogPath("logs"));
    parser.addOption(logFileOption);
    parser.process(app);

    QTextStream output(stdout);
    const FileLogger logger(parser.value(logFileOption));
    if (logger.isOpen()) {
        output << "Log file: " << logger.path() << '\n';
    } else {
        // The game is still playable without a log, so this is not a reason to stop.
        QTextStream(stderr) << "Cannot write the log file " << logger.path() << ": "
                            << logger.errorString() << '\n';
    }
    qCInfo(lcApp, "event=app_started qt=%s os=\"%s\"", qVersion(),
           qPrintable(QSysInfo::prettyProductName()));

    const QStringList arguments = parser.positionalArguments();
    if (arguments.isEmpty()) {
        QTextStream input(stdin);
        Console(input, output, false).run();
        return 0;
    }

    QFile script(arguments.first());
    if (!script.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream(stderr) << "Cannot open " << script.fileName() << ": " << script.errorString()
                            << '\n';
        return 1;
    }
    QTextStream input(&script);
    Console(input, output, true).run();
    return 0;
}
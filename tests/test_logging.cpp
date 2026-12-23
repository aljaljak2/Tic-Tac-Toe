#include "GameManager.h"
#include "Logging.h"

#include <QTemporaryDir>
#include <QTest>

using namespace ttt;

namespace {

QStringList g_messages;

void storeMessage(QtMsgType type, const QMessageLogContext &context, const QString &message) {
    const QString level = type == QtWarningMsg ? "warning" : "info";
    g_messages << level + ' ' + context.category + ' ' + message;
}

// Collects log messages in memory, so a test can check them without a file.
class MessageCapture {
public:
    MessageCapture() {
        g_messages.clear();
        m_previous = qInstallMessageHandler(storeMessage);
    }
    ~MessageCapture() { qInstallMessageHandler(m_previous); }

private:
    QtMessageHandler m_previous;
};

QStringList readLines(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }
    return QString::fromUtf8(file.readAll()).split('\n', Qt::SkipEmptyParts);
}

} // namespace

class TestLogging : public QObject {
    Q_OBJECT

private slots:
    void rejectedMoveIsLoggedWithReason();
    void wholeGameCanBeFollowedInTheLog();
    void logLineHasFixedFormat();
    void fileLoggerWritesUntilDestroyed();
    void fileLoggerReportsUnusablePath();
};

void TestLogging::rejectedMoveIsLoggedWithReason() {
    GameManager manager;
    const QUuid id = manager.createGame();
    manager.makeMove(id, Player::X, 1, 1);

    const MessageCapture capture;
    manager.makeMove(id, Player::O, 1, 1);

    QCOMPARE(g_messages.size(), 1);
    QCOMPARE(g_messages[0],
             "warning ttt.game event=move_rejected game=" + id.toString(QUuid::WithoutBraces) +
                 " player=O row=1 col=1 reason=cell_occupied");
}

void TestLogging::wholeGameCanBeFollowedInTheLog() {
    const MessageCapture capture;
    GameManager manager;
    const QUuid id = manager.createGame();
    manager.makeMove(id, Player::X, 0, 0);
    manager.makeMove(id, Player::O, 1, 0);
    manager.makeMove(id, Player::X, 0, 1);
    manager.makeMove(id, Player::O, 1, 1);
    manager.makeMove(id, Player::X, 0, 2);
    manager.removeGame(id);

    const QString game = " game=" + id.toString(QUuid::WithoutBraces);
    const QStringList expected{
        "info ttt.manager event=game_created" + game,
        "info ttt.game event=move_accepted" + game + " player=X row=0 col=0",
        "info ttt.game event=move_accepted" + game + " player=O row=1 col=0",
        "info ttt.game event=move_accepted" + game + " player=X row=0 col=1",
        "info ttt.game event=move_accepted" + game + " player=O row=1 col=1",
        "info ttt.game event=move_accepted" + game + " player=X row=0 col=2",
        "info ttt.game event=game_finished" + game + " status=x_won",
        "info ttt.manager event=game_removed" + game,
    };
    QCOMPARE(g_messages, expected);
}

void TestLogging::logLineHasFixedFormat() {
    const QDateTime time = QDateTime::fromString("2026-12-22T17:20:01.123Z", Qt::ISODateWithMs);

    QCOMPARE(formatLogLine(time, QtWarningMsg, "ttt.game", 4711, "event=test"),
             "2026-12-22T17:20:01.123Z WARN ttt.game thread=4711 event=test");
}

void TestLogging::fileLoggerWritesUntilDestroyed() {
    const QTemporaryDir directory; // deleted automatically
    const QString path = directory.filePath("new_folder/test.log");
    {
        const FileLogger logger(path);
        QVERIFY(logger.isOpen());
        qCInfo(lcApp, "event=inside");
    }
    {
        const MessageCapture capture;
        qCInfo(lcApp, "event=outside");
    }

    const QStringList lines = readLines(path);
    QCOMPARE(lines.size(), 1);
    QVERIFY(lines[0].endsWith("event=inside"));
}

void TestLogging::fileLoggerReportsUnusablePath() {
    const QTemporaryDir directory;
    const FileLogger logger(directory.path()); // a directory cannot be opened as a file

    QVERIFY(!logger.isOpen());
    QVERIFY(!logger.errorString().isEmpty());
}

QTEST_APPLESS_MAIN(TestLogging)
#include "test_logging.moc"
#pragma once

#include <QDateTime>
#include <QFile>
#include <QLoggingCategory>
#include <QString>

namespace ttt {

Q_DECLARE_LOGGING_CATEGORY(lcApp)     // ttt.app: program start
Q_DECLARE_LOGGING_CATEGORY(lcManager) // ttt.manager: games created, removed or not found
Q_DECLARE_LOGGING_CATEGORY(lcGame)    // ttt.game: moves and results

// Builds one line of the log file, without the line break at the end.
QString formatLogLine(const QDateTime &time, QtMsgType type, const QString &category,
                      quint64 threadId, const QString &message);

// A new file name for every run, for example <directory>/ttt_20261223-101500_4711.log.
QString defaultLogPath(const QString &directory);

// Sends all Qt log messages to a file for as long as this object exists, then restores the
// previous message handler. Create only one, at the start of main().
class FileLogger {
public:
    // Creates the directory if needed. Check isOpen() afterwards.
    explicit FileLogger(const QString &path);
    ~FileLogger();

    FileLogger(const FileLogger &) = delete;
    FileLogger &operator=(const FileLogger &) = delete;

    bool isOpen() const { return m_file.isOpen(); }
    QString path() const { return m_file.fileName(); }
    QString errorString() const { return m_file.errorString(); }

private:
    QFile m_file;
};

} // namespace ttt
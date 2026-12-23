#include "Logging.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QStringList>
#include <QThread>

#include <mutex>

namespace ttt {

Q_LOGGING_CATEGORY(lcApp, "ttt.app")
Q_LOGGING_CATEGORY(lcManager, "ttt.manager")
Q_LOGGING_CATEGORY(lcGame, "ttt.game")

namespace {

// Qt's message handler is a plain function, so it can only reach the file through globals.
std::mutex g_logMutex; // protects g_logFile and keeps lines from different threads apart
QFile *g_logFile = nullptr;
QtMessageHandler g_previousHandler = nullptr;

const char *levelName(QtMsgType type) {
    switch (type) {
    case QtDebugMsg:
        return "DEBUG";
    case QtInfoMsg:
        return "INFO";
    case QtWarningMsg:
        return "WARN";
    case QtCriticalMsg:
        return "ERROR";
    case QtFatalMsg:
        return "FATAL";
    }
    return "UNKNOWN";
}

void writeToLogFile(QtMsgType type, const QMessageLogContext &context, const QString &message) {
    const auto threadId = reinterpret_cast<quintptr>(QThread::currentThreadId());
    const QString line = formatLogLine(QDateTime::currentDateTimeUtc(), type,
                                       QString::fromUtf8(context.category), threadId, message);
    {
        const std::scoped_lock lock(g_logMutex);
        if (g_logFile) {
            g_logFile->write(line.toUtf8() + '\n');
            g_logFile->flush(); // the last lines before a crash are the most important ones
        }
    }

    // The program stops after a fatal message, so the user must see it in the terminal too.
    if (type == QtFatalMsg && g_previousHandler) {
        g_previousHandler(type, context, message);
    }
}

} // namespace

QString formatLogLine(const QDateTime &time, QtMsgType type, const QString &category,
                      quint64 threadId, const QString &message) {
    return QStringList{time.toUTC().toString(Qt::ISODateWithMs), levelName(type), category,
                       "thread=" + QString::number(threadId), message}
        .join(' ');
}

QString defaultLogPath(const QString &directory) {
    const QString time = QDateTime::currentDateTimeUtc().toString("yyyyMMdd-HHmmss");
    return QString("%1/ttt_%2_%3.log")
        .arg(directory, time, QString::number(QCoreApplication::applicationPid()));
}

FileLogger::FileLogger(const QString &path) : m_file(path) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    if (!m_file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        return;
    }

    {
        const std::scoped_lock lock(g_logMutex);
        Q_ASSERT_X(!g_logFile, "FileLogger", "only one FileLogger may exist at a time");
        g_logFile = &m_file;
    }
    g_previousHandler = qInstallMessageHandler(writeToLogFile);
}

FileLogger::~FileLogger() {
    if (!isOpen()) {
        return;
    }
    qInstallMessageHandler(g_previousHandler);

    const std::scoped_lock lock(g_logMutex);
    g_logFile = nullptr;
}

} // namespace ttt
#pragma once

#include <QObject>
#include <QThread>
#include <QMutex>
#include <QWaitCondition>
#include <QQueue>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QDir>
#include <QCoreApplication>
#include <QDate>

class Logger : public QObject
{
    Q_OBJECT
public:
    enum Level { Info, Warning, Error, Debug };

    static Logger& instance();

    void log(Level level, const QString& module, const QString& message);

    static void info(const QString& module, const QString& message) {
        instance().log(Info, module, message);
    }
    static void warn(const QString& module, const QString& message) {
        instance().log(Warning, module, message);
    }
    static void error(const QString& module, const QString& message) {
        instance().log(Error, module, message);
    }
    static void debug(const QString& module, const QString& message) {
        instance().log(Debug, module, message);
    }

    void start();
    void stop();

signals:
    void newLogLine(const QString& line); // 实时日志信号

private:
    Logger();
    ~Logger();

    void logWriterThreadFunc();

    struct LogMsg {
        QDateTime time;
        Level level;
        QString module;
        QString message;
        Qt::HANDLE threadId;
    };

    QThread* writerThread = nullptr;
    QMutex mutex;
    QWaitCondition cond;
    QQueue<LogMsg> queue;
    bool running = true;

    QFile logFile;
    QTextStream logStream;
};

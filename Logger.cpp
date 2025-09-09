#include "Logger.h"

Logger& Logger::instance() {
    static Logger logger;
    return logger;
}

Logger::Logger() : writerThread(nullptr), running(true) {
    // 获取exe同级目录
    QString exeDir = QCoreApplication::applicationDirPath();
    // 拼接logs目录
    QString logsDir = exeDir + "/logs";
    QDir dir;
    if (!dir.exists(logsDir)) {
        dir.mkpath(logsDir); // 自动创建logs目录
    }
    // 文件名为当日日期.log
    QString logFileName = logsDir + "/" + QDate::currentDate().toString("yyyy-MM-dd") + ".log";
    logFile.setFileName(logFileName);
    logFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text);
    logStream.setDevice(&logFile);
    writerThread = QThread::create([this] { this->logWriterThreadFunc(); });
    writerThread->start();
}


Logger::~Logger() {
    stop();
    if (logFile.isOpen())
        logFile.close();
}

void Logger::start() {
    running = true;
    if (!writerThread) {
        writerThread = QThread::create([this] { this->logWriterThreadFunc(); });
        writerThread->start();
    }
}

void Logger::stop() {
    running = false;
    cond.wakeAll();
    if (writerThread) {
        writerThread->wait();
        delete writerThread;
        writerThread = nullptr;
    }
}

void Logger::log(Level level, const QString& module, const QString& message) {
    LogMsg msg;
    msg.time = QDateTime::currentDateTime();
    msg.level = level;
    msg.module = module;
    msg.message = message;
    msg.threadId = QThread::currentThreadId();

    {
        QMutexLocker locker(&mutex);
        queue.enqueue(msg);
        cond.wakeOne();
    }

    // 实时推送日志到UI
    QString levelStr;
    switch (level) {
    case Info: levelStr = "INFO"; break;
    case Warning: levelStr = "WARN"; break;
    case Error: levelStr = "ERROR"; break;
    case Debug: levelStr = "DEBUG"; break;
    }
    QString line = QString("[%1][%2][%3][%4] %5")
                       .arg(msg.time.toString("yyyy-MM-dd HH:mm:ss"))
                       .arg(levelStr)
                       .arg(module)
                       .arg((quintptr)msg.threadId, 0, 16)
                       .arg(message);
    emit newLogLine(line);
}

void Logger::logWriterThreadFunc() {
    while (running) {
        LogMsg msg;
        {
            QMutexLocker locker(&mutex);
            if (queue.isEmpty())
                cond.wait(&mutex);
            if (!running) break;
            if (!queue.isEmpty())
                msg = queue.dequeue();
            else
                continue;
        }
        QString levelStr;
        switch (msg.level) {
        case Info: levelStr = "INFO"; break;
        case Warning: levelStr = "WARN"; break;
        case Error: levelStr = "ERROR"; break;
        case Debug: levelStr = "DEBUG"; break;
        }
        QString line = QString("[%1][%2][%3][%4] %5")
                           .arg(msg.time.toString("yyyy-MM-dd HH:mm:ss"))
                           .arg(levelStr)
                           .arg(msg.module)
                           .arg((quintptr)msg.threadId, 0, 16)
                           .arg(msg.message);
        if (logStream.device()) {
            logStream << line << "\n";
            logStream.flush();
        }
    }
}

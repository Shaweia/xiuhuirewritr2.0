
#pragma once

#include <QObject>
#include <QThread>
#include <QMutex>
#include <QQueue>
#include <QWaitCondition>
#include <functional>
#include <vector>

class SimpleThreadPool : public QObject
{
    Q_OBJECT
public:
    using Task = std::function<void()>;

    SimpleThreadPool(int threadCount, QObject* parent = nullptr);
    ~SimpleThreadPool();

    void start();
    void stop();
    void addTask(Task task);

signals:
    void taskStarted();
    void taskFinished();

private:
    void workerFunc();

    int threadCount;
    std::vector<QThread*> threads;
    QQueue<Task> tasks;
    QMutex mutex;
    QWaitCondition cond;
    bool running = false;
};

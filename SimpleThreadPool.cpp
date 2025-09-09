// SimpleThreadPool.cpp
#include "SimpleThreadPool.h"

SimpleThreadPool::SimpleThreadPool(int threadCount, QObject *parent)
    : QObject(parent), threadCount(threadCount)
{}

SimpleThreadPool::~SimpleThreadPool()
{
    stop();
}

void SimpleThreadPool::start()
{
    running = true;
    for (int i = 0; i < threadCount; ++i) {
        QThread* t = QThread::create([this](){ workerFunc(); });
        threads.push_back(t);
        t->start();
    }
}

void SimpleThreadPool::stop()
{
    mutex.lock();
    running = false;
    cond.wakeAll();
    mutex.unlock();

    for (QThread* t : threads) {
        t->quit();
        t->wait();
        delete t;
    }
    threads.clear();
}

void SimpleThreadPool::addTask(Task task)
{
    QMutexLocker locker(&mutex);
    tasks.enqueue(task);
    cond.wakeOne();
}

void SimpleThreadPool::workerFunc()
{
    while (true) {
        mutex.lock();
        while (tasks.isEmpty() && running)
            cond.wait(&mutex);
        if (!running && tasks.isEmpty()) {
            mutex.unlock();
            break;
        }
        if (tasks.isEmpty()) {
            mutex.unlock();
            continue;
        }
        Task task = tasks.dequeue();
        mutex.unlock();

        emit taskStarted();
        task();
        emit taskFinished();
    }
}

#pragma once

#include <QWidget>
#include <QTableWidget>
#include <QComboBox>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>
#include <memory>
#include <QVector>
#include <Mutex>
#include <Queue>
#include <QWaitCondition>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QEventLoop>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include "TaskItem.h"
#include "SimpleThreadPool.h"
#include "Logger.h"
#include "DatabaseManager.h"

class SettingsPage;

class BatchEditPage : public QWidget
{
    Q_OBJECT
public:
    explicit BatchEditPage(QWidget *parent = nullptr);
    ~BatchEditPage();

    void setSettingsPage(SettingsPage *settings);
    // 刷新指令下拉框
    void refreshCommandCombos();

signals:
    void progressChanged(int current, int total);
    // AI任务信号，线程池任务用emit发给主线程
    void requestOpenAI(TaskItem* item, const QStringList& prompt, QString titlePrompt, bool washTitle, int washTitleMode);

private slots:
    void onImportLinks();
    void onSelectOutputPath();
    void onStart();
    void onPause();
    void onWashTitleChanged(bool checked);
    void onNoWashTitleChanged(bool checked);
    void onWashTitleChanged(int index);

    // AI请求槽函数（主线程发起请求，异步处理结果）
    void onRequestOpenAI(TaskItem* item, const QStringList& prompt, QString titlePrompt, bool washTitle, int washTitleMode);

private:
    QWidget* setupTopBar();
    void setupTable();
    void initThreadPools(int crawlerThreads, int aiThreads, int wordThreads);
    void startPipeline();
    void stopPipeline();
    void launchCrawlerThreads(const QString& proxyApiUrl, int wordCountFilter, int imageCountFilter,bool isuseproxyip, bool issave);
    void launchAIThreads();
    void launchWordThreads(const QString& proxyApiUrl, double cropPercent,bool isuseproxyip);

    void loadWashTitleSettings();
    void saveWashTitleSettings();
    void updateWashTitleUi();
    void runCrawlerTask(TaskItem& item);
    void updateTableRow(const TaskItem& item);

    QTableWidget *table;

    // 顶部功能区
    QComboBox *comboCommand;
    QComboBox *comboTitleCommand;
    QComboBox *comboWashTitle;
    QCheckBox *checkWashTitle;
    QCheckBox *checkNoWashTitle;
    QPushButton *btnImportLinks;
    QPushButton *btnOutputPath;
    QPushButton *btnPause;
    QPushButton *btnStart;
    QLabel *outputPathLabel;

    QVector<TaskItem> allTasks;
    QString outputPath;

    std::unique_ptr<SimpleThreadPool> crawlerPool;
    std::unique_ptr<SimpleThreadPool> aiPool;
    std::unique_ptr<SimpleThreadPool> wordPool;

    // 队列和锁
    QQueue<TaskItem*> crawlerQueue;
    QQueue<TaskItem*> aiQueue;
    QQueue<TaskItem*> wordQueue;
    QMutex crawlerLock;
    QMutex aiLock;
    QMutex wordLock;
    QWaitCondition crawlerCond;
    QWaitCondition aiCond;
    QWaitCondition wordCond;

    std::atomic<bool> isStopping = false;
    QStringList currentPrompts;
    QString currentTitlePrompt;
    bool pipelineRunning = false;
    int finishedCount = 0;
    int totalCount = 0;

    SettingsPage *settingsPage = nullptr;
    QNetworkAccessManager* globalManager = nullptr;
    
    // 数据库管理器
    std::unique_ptr<DatabaseManager> dbManager;
    bool initDatabase();
};

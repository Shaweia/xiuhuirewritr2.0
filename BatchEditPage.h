#pragma once

#include <QWidget>
#include <QTableWidget>
#include <QComboBox>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>
#include <memory>
#include <QVector>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QEventLoop>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include "TaskItem.h"
#include "SimpleThreadPool.h"

class SettingsPage;

class BatchEditPage : public QWidget
{
    Q_OBJECT
public:
    explicit BatchEditPage(QWidget *parent = nullptr);
    ~BatchEditPage();

    void setSettingsPage(SettingsPage *settings);

signals:
    void progressChanged(int current, int total);
    // AI任务信号，线程池任务用emit发给主线程
    void requestOpenAI(int row, QString prompt, QString content, QString titlePrompt, bool washTitle);

private slots:
    void onImportLinks();
    void onSelectOutputPath();
    void onStart();
    void onPause();
    void onWashTitleChanged(bool checked);
    void onNoWashTitleChanged(bool checked);

    // AI请求槽函数（主线程发起请求，异步处理结果）
    void onRequestOpenAI(int row, QString prompt, QString content, QString titlePrompt, bool washTitle);

private:
    QWidget* setupTopBar();
    void setupTable();
    void initThreadPools(int crawlerThreads, int aiThreads, int wordThreads);
    void startPipeline();
    void stopPipeline();
    void runCrawlerTask(TaskItem& item);
    void updateTableRow(const TaskItem& item);
    void appendLog(const QString& text);

    QTableWidget *table;

    // 顶部功能区
    QComboBox *comboCommand;
    QComboBox *comboTitleCommand;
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

    bool pipelineRunning = false;
    int finishedCount = 0;
    int totalCount = 0;

    SettingsPage *settingsPage = nullptr;
    QNetworkAccessManager* globalManager = nullptr;
};

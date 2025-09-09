#pragma once

#include <QWidget>
#include <QTableWidget>
#include <QComboBox>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>
#include <memory>
#include <QVector>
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

private slots:
    void onImportLinks();
    void onSelectOutputPath();
    void onStart();
    void onPause();
    void onWashTitleChanged(bool checked);
    void onNoWashTitleChanged(bool checked);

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
};

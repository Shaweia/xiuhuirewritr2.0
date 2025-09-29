#include "MainWindow.h"
#include "BatchEditPage.h"
#include "SettingsPage.h"
#include "commandManagePage.h"
#include "LogPage.h"
#include "Logger.h"
#include <QVBoxLayout>
#include <QStatusBar>
#include <QIcon>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("绣虎AI"));
    setWindowIcon(QIcon(":/resources/icons/xiuhu.ico"));
    resize(1280, 800);
    setMinimumSize(800, 600);

    tabWidget = new QTabWidget(this);

    batchEditPage = new BatchEditPage(this);
    settingsPage = new SettingsPage(this);
    commandManagePage = new CommandManagePage(this);
    logPage = new LogPage;
    batchEditPage->setSettingsPage(settingsPage);

    tabWidget->addTab(batchEditPage, tr("批量改写"));
    tabWidget->addTab(commandManagePage, tr("指令管理"));
    tabWidget->addTab(settingsPage, tr("基本设置"));
    tabWidget->addTab(logPage, tr("运行日志"));
    // connect(&Logger::instance(), &Logger::newLogLine, logPage, &LogPage::appendLog);

    setCentralWidget(tabWidget);

    // 状态栏与进度条
    setStatusBar(new QStatusBar(this));
    progressBar = new QProgressBar();
    statusBar()->addPermanentWidget(progressBar);
    progressBar->setRange(0, 100);
    progressBar->setValue(0);
    progressBar->setTextVisible(true);

    // 连接进度信号
    connect(batchEditPage, &BatchEditPage::progressChanged, this, &MainWindow::onBatchProgressChanged);
    connect(commandManagePage, &CommandManagePage::commandListChanged,
            batchEditPage, &BatchEditPage::refreshCommandCombos);

}

MainWindow::~MainWindow() {}

void MainWindow::onBatchProgressChanged(int current, int total)
{
    if (total == 0) {
        progressBar->setRange(0, 100);
        progressBar->setValue(0);
        progressBar->setFormat("");
    } else {
        progressBar->setRange(0, total);
        progressBar->setValue(current);
        progressBar->setFormat(QString("%1/%2").arg(current).arg(total));
    }
}

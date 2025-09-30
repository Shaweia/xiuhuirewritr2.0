#include "MainWindow.h"
#include "BatchEditPage.h"
#include "SettingsPage.h"
#include "commandManagePage.h"
#include "LogPage.h"
#include "Logger.h"
#include <QVBoxLayout>
#include <QStatusBar>
#include <QMessageBox>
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
    connect(tabWidget, &QTabWidget::currentChanged, this, [=](int index){
        static int lastIndex = 0;
        // 如果上一个页面是设置页
        if (tabWidget->widget(lastIndex) == settingsPage) {
            if (settingsPage->isSettingsModified()) {
                int ret = QMessageBox::question(this, tr("配置已修改"),
                                                tr("配置已修改，是否保存？"),
                                                QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel,
                                                QMessageBox::Yes);
                if (ret == QMessageBox::Yes) {
                    settingsPage->onSaveConfig();
                } else if (ret == QMessageBox::Cancel) {
                    // 取消切换，回到设置页
                    tabWidget->setCurrentIndex(lastIndex);
                    return;
                } else {
                    // 否，丢弃更改，重新加载原始配置
                    settingsPage->loadSettings();
                }
            }
        }
        lastIndex = index;
    });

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

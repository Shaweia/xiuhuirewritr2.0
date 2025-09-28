#pragma once

#include <QMainWindow>
#include <QTabWidget>
#include <QProgressBar>

class BatchEditPage;
class CommandManagePage;
class SettingsPage;
class LogPage;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onBatchProgressChanged(int current, int total);

private:
    QTabWidget *tabWidget;
    BatchEditPage *batchEditPage;
    CommandManagePage *commandManagePage;
    SettingsPage *settingsPage;
    LogPage *logPage;

    QProgressBar *progressBar;
};

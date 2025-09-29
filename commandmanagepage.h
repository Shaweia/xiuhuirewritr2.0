#pragma once
#include <QWidget>
#include <QListWidget>
#include <QLineEdit>
#include <QTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QButtonGroup>
#include <QLabel>
#include <QString>
#include <QVector>
#include "newcommanddialog.h"

class CommandManagePage : public QWidget
{
    Q_OBJECT
public:
    explicit CommandManagePage(QWidget *parent = nullptr);

private slots:
    void onCommandSelected();
    // void onAddCommand();
    void onDeleteCommand();
    void onSaveCommand();
    void loadCommandList();
    // void loadContentCommand(const QString &name);
    // void loadTitleCommand(const QString &name);

signals:
    void commandListChanged();

private:
    QListWidget *contentListWidget;
    QListWidget *titleListWidget;

    QLineEdit *editName;
    QTextEdit *editContent[4];
    QPushButton *btnAdd;
    QPushButton *btnAddContent;
    QPushButton *btnAddTitle;

    QPushButton *btnSave;
    QPushButton *btnDelete;

    QRadioButton *radioContent;
    QRadioButton *radioTitle;
    QButtonGroup *typeGroup;

    QString commandsDir;
    QString contentDir;
    QString titleDir;

    QString currentType; // "content" or "title"
    QString currentName;
};

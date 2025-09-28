#pragma once
#include <QDialog>
#include <QLineEdit>
#include <QTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QVector>

class NewCommandDialog : public QDialog
{
    Q_OBJECT
public:
    explicit NewCommandDialog(bool isContentType, QWidget *parent = nullptr);
    QString getCommandName() const;
    QStringList getContents() const;
private:
    QLineEdit *editName;
    QTextEdit *editContent[4];
    bool isContentType;
};

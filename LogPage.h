#pragma once
#include <QWidget>
#include <QTextEdit>

class LogPage : public QWidget
{
    Q_OBJECT
public:
    explicit LogPage(QWidget *parent = nullptr);

private:
    QTextEdit* logEdit;
};

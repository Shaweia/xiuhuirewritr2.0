#pragma once
#include <QString>
#include <QStringList>

struct TaskItem {
    int row = -1;
    QString url;
    QString title;
    QString author;
    QString status;
    QString remark;
    QString content;
    QStringList images;
};

#pragma once
#include <QString>
#include <QStringList>
#include <QMap>
#include <QVariant>


struct TaskItem {
    int row = -1;                   // 表格行号
    QString url;                    // 原文链接
    QString title;                  // 标题（可被AI处理）
    QString author;                 // 作者
    QString status;                 // 状态（流水线状态）
    QString remark;                 // 备注/日志
    QString content;                // 主内容（原文或AI处理后内容）

    // 如需多段内容，可用QStringList或QVector<QString>
    QStringList contents;           // 可选：多段内容（如原文、AI洗文、摘要等）

    QStringList images;             // 图片链接数组
    bool needAI = true;             // 是否需要AI处理
    // 可扩展字段
    QMap<QString, QVariant> ext;    // 扩展字段（如AI结果、Word路径等）

    // 构造函数（可选，便于初始化）
    TaskItem() = default;
    TaskItem(int r, const QString& u, const QString& t, const QString& a)
        : row(r), url(u), title(t), author(a) {}
};

Q_DECLARE_METATYPE(TaskItem)
Q_DECLARE_METATYPE(TaskItem*)

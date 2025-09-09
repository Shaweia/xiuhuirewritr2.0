#include "LogPage.h"
#include "Logger.h"
#include <QVBoxLayout>

LogPage::LogPage(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    logEdit = new QTextEdit(this);
    logEdit->setReadOnly(true);
    layout->addWidget(logEdit);
    setLayout(layout);

    connect(&Logger::instance(), &Logger::newLogLine, this, [this](const QString& line){
        logEdit->append(line);
    });
}

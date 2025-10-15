#include <QProcess>
#include <QCoreApplication>
#include <QString>
#include <QStringList>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include "Logger.h"
#include "TaskItem.h"

bool runPythonCrawler(TaskItem& item,const QString proxyApiUrl,const int wordCountFilter,const int imageCountFilter,const bool issave);
bool runPythonWord(TaskItem& item, const QString proxyApiUrl,const double cropPercent, const QString& outputDir);

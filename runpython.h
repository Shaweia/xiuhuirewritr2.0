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


QString getScriptPathForUrl(const QString& url);
bool runPythonCrawler(TaskItem& item,const QString proxyApiUrl,const int wordCountFilter,const int imageCountFilter,const bool isuseproxyip,const bool issave);
bool runPythonWord(TaskItem& item, const QString proxyApiUrl,const double cropPercent, const QString& outputDir, const bool isuseproxyip);

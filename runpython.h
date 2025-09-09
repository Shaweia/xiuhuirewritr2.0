#include <QProcess>
#include <QCoreApplication>
#include <QString>
#include <QStringList>
#include <QDebug>
#include "Logger.h" // 你的日志头文件

void runPythonCrawler(const QString& url,const QString proxyApiUrl,const int wordCountFilter,const int imageCountFilter,const bool issave);

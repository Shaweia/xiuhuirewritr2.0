#include "runpython.h"

//爬虫
//入参：原文链接，ip_api,字数，图片数， 是否存原文和图片
void runPythonCrawler(const QString& url,const QString proxyApiUrl,const int wordCountFilter,const int imageCountFilter,const bool issave) {
    QString pythonPath = QCoreApplication::applicationDirPath() + "/python/python.exe";
    QString scriptPath = QCoreApplication::applicationDirPath() + "/script/playwrightcrawler_tt.py";
    QStringList args;
    args << scriptPath
         << "--url" << url
         << "--proxy_api" << proxyApiUrl
         << "--word_filter" << QString::number(wordCountFilter)
         << "--img_filter" << QString::number(imageCountFilter)
         << "--is_save" << QString::number(issave ? 1 : 0);

    QProcess process;

    // 日志捕获
    QObject::connect(&process, &QProcess::readyReadStandardError, [&process]() {
        QByteArray err = process.readAllStandardError();
        if (!err.isEmpty()) {
            QStringList lines = QString::fromLocal8Bit(err).split('\n');
            for (const QString& line : lines) {
                if (!line.trimmed().isEmpty())
                    Logger::info("Python", line.trimmed());
            }
        }
    });

    // 如需设置环境变量
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("PLAYWRIGHT_BROWSERS_PATH", "0");
    process.setProcessEnvironment(env);

    process.start(pythonPath, args);
    //5秒
    if (!process.waitForStarted(5000)) {
        Logger::error("Python", "Python启动失败");
        return;
    }
    //120秒
    if (!process.waitForFinished(120000)) {
        process.kill();
        Logger::error("Python", "Python执行超时");
        return;
    }

    // 异常退出捕获
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        Logger::error("Python", QString("Python进程异常退出，exitCode=%1，exitStatus=%2")
                                    .arg(process.exitCode()).arg(process.exitStatus()));
        return;
    }

    QByteArray output = process.readAllStandardOutput();
    // 这里不再单独处理error，因为stderr已用信号捕获

    // 你可以继续处理stdout的JSON输出
    qDebug() << "Python输出:" << QString::fromLocal8Bit(output);

    // 如果输出是JSON
    // QJsonDocument doc = QJsonDocument::fromJson(output);
    // QJsonObject obj = doc.object();
    // qDebug() << "标题:" << obj.value("title").toString();
}

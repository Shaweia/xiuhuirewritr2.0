#include "runpython.h"


QString getScriptPathForUrl(const QString& url) {
    if (url.contains("toutiao.com", Qt::CaseInsensitive)) {
        return QCoreApplication::applicationDirPath() + "/script/playwrightcrawler_tt.py";
    } else if (url.contains("163.com", Qt::CaseInsensitive)) {
        return QCoreApplication::applicationDirPath() + "/script/playwrightcrawler_wy.py";
    } else {
        return QCoreApplication::applicationDirPath() + "/script/playwrightcrawler_tt.py";
    }
}


//爬虫
//入参：原文链接，ip_api,字数，图片数， 是否存原文和图片
bool runPythonCrawler(TaskItem& item,const QString proxyApiUrl,const int wordCountFilter,const int imageCountFilter,const bool isuseproxyip,const bool issave) {
    QString pythonPath = QCoreApplication::applicationDirPath() + "/python/python.exe";
    QString scriptPath = getScriptPathForUrl(item.url);

    QStringList args;
    args << scriptPath
         << "--url" << item.url
         << "--proxy_api" << proxyApiUrl
         << "--word_filter" << QString::number(wordCountFilter)
         << "--img_filter" << QString::number(imageCountFilter)
         << "--is_useproxyip" << QString::number(isuseproxyip ? 1 : 0)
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
        process.kill(); // <-- 确保杀掉子进程
        item.status = "爬虫失败";
        item.remark = "Python启动失败";
        return false;
    }
    //120秒
    if (!process.waitForFinished(120000)) {
        process.kill(); // <-- 超时必须kill
        Logger::error("Python", "Python执行超时");
        item.status = "爬虫失败";
        item.remark = "Python执行超时";
        return false;
    }

    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        Logger::error("Python", QString("Python进程异常退出，exitCode=%1，exitStatus=%2")
                                    .arg(process.exitCode()).arg(process.exitStatus()));
        item.status = "爬虫失败";
        item.remark = "进程异常退出";
        return false;
    }

    QByteArray output = process.readAllStandardOutput();
    qDebug() << "Python输出:" << QString::fromLocal8Bit(output);

    // 解析JSON到TaskItem
    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(output, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        item.status = "爬虫失败";
        item.remark = "输出解析失败";
        Logger::error("Python", "Python输出JSON解析失败: " + parseError.errorString());
        return false;
    }
    QJsonObject obj = doc.object();

    // 填充TaskItem
    item.status = "爬虫完成";
    item.remark = "已抓取";
    item.title = obj.value("title").toString();
    item.content = obj.value("content").toString();

    // images
    item.images.clear();
    if (obj.contains("images") && obj.value("images").isArray()) {
        QJsonArray arr = obj.value("images").toArray();
        for (const QJsonValue& v : arr) {
            item.images << v.toString();
        }
    }

    return true;
}


// 生成Word文档
// 入参：TaskItem（已填充title/content/images）、输出路径
// 返回：true成功，false失败。填充item.remark/status
bool runPythonWord(TaskItem& item, const QString proxyApiUrl,const double cropPercent,const QString& outputDir, const bool isuseproxyip) {
    QString pythonPath = QCoreApplication::applicationDirPath() + "/python/python.exe";
    QString scriptPath = QCoreApplication::applicationDirPath() + "/script/word_processor.py";
    QStringList args;
    args << scriptPath;

    QProcess process;

    // 日志捕获
    QObject::connect(&process, &QProcess::readyReadStandardError, [&process]() {
        QByteArray err = process.readAllStandardError();
        if (!err.isEmpty()) {
            QStringList lines = QString::fromLocal8Bit(err).split('\n');
            for (const QString& line : lines) {
                if (!line.trimmed().isEmpty())
                    Logger::info("PythonWord", line.trimmed());
            }
        }
    });

    // 环境变量可选
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    process.setProcessEnvironment(env);

    process.start(pythonPath, args);
    if (!process.waitForStarted(5000)) {
        Logger::error("PythonWord", "Python启动失败");
        process.kill();
        item.status = "Word失败";
        item.remark = "Python启动失败";
        return false;
    }

    // 构造输入JSON
    QJsonObject obj;
    obj["title"] = item.title;
    obj["content"] = item.content;
    obj["images"] = QJsonArray::fromStringList(item.images);
    obj["proxy_api"] = proxyApiUrl;
    obj["crop_percent"] = cropPercent;
    obj["output_dir"] = outputDir;
    obj["is_useproxyip"] = QString::number(isuseproxyip ? 1 : 0);
    QByteArray inputJson = QJsonDocument(obj).toJson(QJsonDocument::Compact);

    process.write(inputJson);
    process.closeWriteChannel();

    if (!process.waitForFinished(60000)) { // 最多等60秒
        process.kill();
        Logger::error("PythonWord", "Python执行超时");
        item.status = "Word失败";
        item.remark = "Python执行超时";
        return false;
    }

    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        Logger::error("PythonWord", QString("Python进程异常退出，exitCode=%1，exitStatus=%2")
                                        .arg(process.exitCode()).arg(process.exitStatus()));
        item.status = "Word失败";
        item.remark = "进程异常退出";
        return false;
    }

    QByteArray output = process.readAllStandardOutput();
    qDebug() << "PythonWord输出:" << QString::fromUtf8(output);

    // 解析JSON
    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(output, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        item.status = "Word失败";
        item.remark = "输出解析失败";
        Logger::error("PythonWord", "Python输出JSON解析失败: " + parseError.errorString());
        return false;
    }
    QJsonObject respObj = doc.object();

    // 判断结果
    QString status = respObj.value("status").toString();
    if (status != "ok") {
        item.status = "Word失败";
        item.remark = respObj.value("error").toString();
        Logger::error("PythonWord", "Word生成失败: " + item.remark);
        return false;
    }

    // 成功
    item.status = "Word完成";
    item.remark = "已生成Word";
    // 可选：保存Word路径
    //item.wordFilePath = respObj.value("file_path").toString();

    return true;
}

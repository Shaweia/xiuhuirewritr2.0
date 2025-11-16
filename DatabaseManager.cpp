#include "DatabaseManager.h"
#include "Logger.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlDriver>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDebug>
#include <QCoreApplication>
#include <QProcess>

DatabaseManager::DatabaseManager(QObject *parent)
    : QObject(parent)
{
    // 不在这里创建连接，等到 initialize 时再创建
}

DatabaseManager::~DatabaseManager()
{
    close();
}

bool DatabaseManager::initialize(const DbConfig &config)
{
    close();
    currentConfig = config;  // 保存配置用于Python备选方案

    // 检查 MySQL 驱动是否可用
    QStringList drivers = QSqlDatabase::drivers();
    if (!drivers.contains("QMYSQL")) {
        Logger::info("Database", QString("MySQL驱动(QMYSQL)不可用，将使用Python脚本连接数据库。可用驱动: %1").arg(drivers.join(", ")));
        // 不返回false，允许使用Python脚本
        return true;  // 返回true表示可以使用Python脚本
    }

    db = QSqlDatabase::addDatabase("QMYSQL", "ArticleDb");
    db.setHostName(config.host);
    db.setPort(config.port);
    db.setDatabaseName(config.database);
    db.setUserName(config.username);
    db.setPassword(config.password);
    db.setConnectOptions("MYSQL_OPT_RECONNECT=1");

    if (!db.open()) {
        m_lastError = db.lastError().text();
        Logger::error("Database", QString("数据库连接失败: %1").arg(m_lastError));
        
        // 如果是驱动问题，给出更详细的提示
        if (m_lastError.contains("Driver not loaded", Qt::CaseInsensitive)) {
            m_lastError += "\n\n解决方案:\n"
                          "1. 下载 Qt MySQL 驱动插件 (qsqlmysql.dll)\n"
                          "2. 将驱动放到: " + QCoreApplication::applicationDirPath() + "/sqldrivers/\n"
                          "3. 或者使用 Python 脚本连接数据库";
        }
        return false;
    }

    // 确保表存在
    if (!ensureTableExists()) {
        m_lastError = "创建表失败";
        return false;
    }

    Logger::info("Database", "数据库连接成功");
    return true;
}

void DatabaseManager::close()
{
    if (db.isOpen()) {
        db.close();
    }
    QSqlDatabase::removeDatabase("ArticleDb");
}

bool DatabaseManager::isConnected() const
{
    // 如果使用Python脚本，总是返回true（只要配置有效）
    if (shouldUsePython()) {
        return !currentConfig.host.isEmpty() && !currentConfig.database.isEmpty();
    }
    return db.isOpen() && db.isValid();
}

bool DatabaseManager::shouldUsePython() const
{
    QStringList drivers = QSqlDatabase::drivers();
    return !drivers.contains("QMYSQL") || !db.isValid() || !db.isOpen();
}

bool DatabaseManager::ensureTableExists()
{
    return createTables();
}

bool DatabaseManager::createTables()
{
    QSqlQuery query(db);

    // 创建文章表
    QString createArticlesTable = R"(
        CREATE TABLE IF NOT EXISTS articles (
            id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT COMMENT '主键ID',
            url VARCHAR(500) NOT NULL COMMENT '原文链接',
            title VARCHAR(500) NOT NULL DEFAULT '' COMMENT '文章标题',
            author VARCHAR(100) NOT NULL DEFAULT '' COMMENT '作者',
            content TEXT NOT NULL COMMENT '文章正文内容',
            images JSON COMMENT '图片链接列表（JSON格式）',
            word_count INT UNSIGNED NOT NULL DEFAULT 0 COMMENT '字数统计',
            image_count INT UNSIGNED NOT NULL DEFAULT 0 COMMENT '图片数量',
            status VARCHAR(50) NOT NULL DEFAULT 'pending' COMMENT '处理状态',
            remark VARCHAR(500) DEFAULT '' COMMENT '备注信息',
            created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
            updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '更新时间',
            crawled_at TIMESTAMP NULL COMMENT '爬取时间',
            PRIMARY KEY (id),
            UNIQUE KEY uk_url (url(255)),
            KEY idx_author (author),
            KEY idx_status (status),
            KEY idx_created_at (created_at)
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='文章表';
    )";

    if (!query.exec(createArticlesTable)) {
        m_lastError = query.lastError().text();
        Logger::error("Database", QString("创建articles表失败: %1").arg(m_lastError));
        return false;
    }

    // 创建AI处理内容表（可选）
    QString createAiContentTable = R"(
        CREATE TABLE IF NOT EXISTS article_ai_content (
            id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT COMMENT '主键ID',
            article_id BIGINT UNSIGNED NOT NULL COMMENT '关联文章ID',
            ai_content TEXT NOT NULL COMMENT 'AI处理后的内容',
            ai_title VARCHAR(500) DEFAULT '' COMMENT 'AI处理后的标题',
            prompt_used VARCHAR(200) DEFAULT '' COMMENT '使用的指令名称',
            created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
            PRIMARY KEY (id),
            KEY idx_article_id (article_id),
            CONSTRAINT fk_article_ai FOREIGN KEY (article_id) REFERENCES articles(id) ON DELETE CASCADE
        ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='AI处理内容表';
    )";

    if (!query.exec(createAiContentTable)) {
        // AI内容表创建失败不影响主功能，只记录警告
        Logger::info("Database", QString("创建article_ai_content表失败: %1").arg(query.lastError().text()));
    }

    return true;
}

bool DatabaseManager::saveArticle(const QString &url, const QString &title, const QString &author,
                                   const QString &content, const QStringList &images,
                                   const QString &status, const QString &remark)
{
    // 如果应该使用Python脚本，则调用Python方法
    if (shouldUsePython()) {
        return saveArticleViaPython(currentConfig, url, title, author, content, images, status, remark);
    }

    if (!isConnected()) {
        m_lastError = "数据库未连接";
        return false;
    }

    QSqlQuery query(db);

    // 检查是否已存在
    query.prepare("SELECT id FROM articles WHERE url = ?");
    query.addBindValue(url);
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        Logger::error("Database", QString("查询文章失败: %1").arg(m_lastError));
        return false;
    }

    // 准备图片JSON数据
    QJsonArray imagesArray;
    for (const QString &img : images) {
        imagesArray.append(img);
    }
    QJsonDocument doc(imagesArray);
    QString imagesJson = doc.toJson(QJsonDocument::Compact);

    int wordCount = content.length();
    int imageCount = images.size();

    if (query.next()) {
        // 更新现有记录
        query.prepare(R"(
            UPDATE articles 
            SET title = ?, author = ?, content = ?, images = ?, 
                word_count = ?, image_count = ?, status = ?, remark = ?,
                crawled_at = NOW(), updated_at = NOW()
            WHERE url = ?
        )");
        query.addBindValue(title);
        query.addBindValue(author);
        query.addBindValue(content);
        query.addBindValue(imagesJson);
        query.addBindValue(wordCount);
        query.addBindValue(imageCount);
        query.addBindValue(status);
        query.addBindValue(remark);
        query.addBindValue(url);
    } else {
        // 插入新记录
        query.prepare(R"(
            INSERT INTO articles 
            (url, title, author, content, images, word_count, image_count, status, remark, crawled_at)
            VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, NOW())
        )");
        query.addBindValue(url);
        query.addBindValue(title);
        query.addBindValue(author);
        query.addBindValue(content);
        query.addBindValue(imagesJson);
        query.addBindValue(wordCount);
        query.addBindValue(imageCount);
        query.addBindValue(status);
        query.addBindValue(remark);
    }

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        Logger::error("Database", QString("保存文章失败: %1").arg(m_lastError));
        return false;
    }

    Logger::info("Database", QString("文章保存成功: %1").arg(url));
    return true;
}

bool DatabaseManager::updateArticleStatus(const QString &url, const QString &status, const QString &remark)
{
    if (!isConnected()) {
        m_lastError = "数据库未连接";
        return false;
    }

    QSqlQuery query(db);
    query.prepare("UPDATE articles SET status = ?, remark = ?, updated_at = NOW() WHERE url = ?");
    query.addBindValue(status);
    query.addBindValue(remark);
    query.addBindValue(url);

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        Logger::error("Database", QString("更新文章状态失败: %1").arg(m_lastError));
        return false;
    }

    return true;
}

bool DatabaseManager::articleExists(const QString &url)
{
    if (!isConnected()) {
        return false;
    }

    QSqlQuery query(db);
    query.prepare("SELECT COUNT(*) FROM articles WHERE url = ?");
    query.addBindValue(url);

    if (!query.exec() || !query.next()) {
        return false;
    }

    return query.value(0).toInt() > 0;
}

QString DatabaseManager::lastError() const
{
    return m_lastError;
}

bool DatabaseManager::testConnection(const DbConfig &config)
{
    // 先检查驱动是否可用
    QStringList drivers = QSqlDatabase::drivers();
    if (!drivers.contains("QMYSQL")) {
        return false;
    }

    QSqlDatabase testDb = QSqlDatabase::addDatabase("QMYSQL", "TestConnection");
    testDb.setHostName(config.host);
    testDb.setPort(config.port);
    testDb.setDatabaseName(config.database);
    testDb.setUserName(config.username);
    testDb.setPassword(config.password);
    testDb.setConnectOptions("MYSQL_OPT_RECONNECT=1");

    bool success = testDb.open();
    if (success) {
        testDb.close();
    }

    QSqlDatabase::removeDatabase("TestConnection");
    return success;
}

// 获取可用的数据库驱动列表
QStringList DatabaseManager::getAvailableDrivers()
{
    return QSqlDatabase::drivers();
}

// 使用Python脚本保存文章
bool DatabaseManager::saveArticleViaPython(const DbConfig &config, const QString &url, const QString &title,
                                            const QString &author, const QString &content, const QStringList &images,
                                            const QString &status, const QString &remark)
{
    QString pythonPath = QCoreApplication::applicationDirPath() + "/python/python.exe";
    QString scriptPath = QCoreApplication::applicationDirPath() + "/script/db_saver.py";

    QProcess process;
    
    // 日志捕获
    QObject::connect(&process, &QProcess::readyReadStandardError, [&process]() {
        QByteArray err = process.readAllStandardError();
        if (!err.isEmpty()) {
            QStringList lines = QString::fromLocal8Bit(err).split('\n');
            for (const QString& line : lines) {
                if (!line.trimmed().isEmpty())
                    Logger::info("PythonDB", line.trimmed());
            }
        }
    });

    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    process.setProcessEnvironment(env);

    process.start(pythonPath, QStringList() << scriptPath);
    if (!process.waitForStarted(5000)) {
        Logger::error("Database", "Python启动失败");
        m_lastError = "Python启动失败";
        return false;
    }

    // 构造输入JSON
    QJsonObject configObj;
    configObj["host"] = config.host;
    configObj["port"] = config.port;
    configObj["database"] = config.database;
    configObj["username"] = config.username;
    configObj["password"] = config.password;

    QJsonObject articleObj;
    articleObj["url"] = url;
    articleObj["title"] = title;
    articleObj["author"] = author;
    articleObj["content"] = content;
    articleObj["images"] = QJsonArray::fromStringList(images);
    articleObj["status"] = status;
    articleObj["remark"] = remark;

    QJsonObject inputObj;
    inputObj["config"] = configObj;
    inputObj["article"] = articleObj;

    QByteArray inputJson = QJsonDocument(inputObj).toJson(QJsonDocument::Compact);
    process.write(inputJson);
    process.closeWriteChannel();

    if (!process.waitForFinished(30000)) {  // 最多等30秒
        process.kill();
        Logger::error("Database", "Python执行超时");
        m_lastError = "Python执行超时";
        return false;
    }

    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        Logger::error("Database", QString("Python进程异常退出，exitCode=%1，exitStatus=%2")
                                    .arg(process.exitCode()).arg(process.exitStatus()));
        m_lastError = "Python进程异常退出";
        return false;
    }

    QByteArray output = process.readAllStandardOutput();
    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(output, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        Logger::error("Database", "Python输出JSON解析失败");
        m_lastError = "输出解析失败";
        return false;
    }

    QJsonObject respObj = doc.object();
    QString responseStatus = respObj.value("status").toString();
    if (responseStatus != "ok") {
        m_lastError = respObj.value("message").toString();
        Logger::error("Database", QString("保存失败: %1").arg(m_lastError));
        return false;
    }

    Logger::info("Database", QString("文章保存成功（通过Python）: %1").arg(url));
    return true;
}


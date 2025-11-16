#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QSqlError>
#include <QString>
#include <QStringList>
#include <QJsonObject>

class DatabaseManager : public QObject
{
    Q_OBJECT

public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager();

    // 数据库连接配置
    struct DbConfig {
        QString host;
        int port;
        QString database;
        QString username;
        QString password;
        QString charset = "utf8mb4";
    };

    // 初始化数据库连接
    bool initialize(const DbConfig &config);
    
    // 关闭数据库连接
    void close();

    // 检查数据库连接
    bool isConnected() const;

    // 保存文章到数据库（优先使用Qt驱动，失败则使用Python脚本）
    bool saveArticle(const QString &url, const QString &title, const QString &author,
                     const QString &content, const QStringList &images, 
                     const QString &status = "crawled", const QString &remark = "");
    
    // 使用Python脚本保存文章（当Qt驱动不可用时使用）
    bool saveArticleViaPython(const DbConfig &config, const QString &url, const QString &title,
                               const QString &author, const QString &content, const QStringList &images,
                               const QString &status = "crawled", const QString &remark = "");

    // 更新文章状态
    bool updateArticleStatus(const QString &url, const QString &status, const QString &remark = "");

    // 检查文章是否存在
    bool articleExists(const QString &url);

    // 获取最后的错误信息
    QString lastError() const;

    // 测试数据库连接
    static bool testConnection(const DbConfig &config);
    
    // 获取可用的数据库驱动列表
    static QStringList getAvailableDrivers();

private:
    QSqlDatabase db;
    QString m_lastError;
    DbConfig currentConfig;  // 保存当前配置，用于Python备选方案
    bool ensureTableExists();

    // 创建表结构
    bool createTables();
    
    // 检查是否应该使用Python脚本
    bool shouldUsePython() const;
};


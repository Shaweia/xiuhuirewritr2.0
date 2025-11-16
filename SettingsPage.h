#pragma once

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QButtonGroup>
#include <QCheckBox>
#include <QJsonObject>

class SettingsPage : public QWidget
{
    Q_OBJECT
public:
    explicit SettingsPage(QWidget *parent = nullptr);

    // 获取配置参数
    int getCrawlerThreadCount() const;
    int getAiThreadCount() const;
    int getWordThreadCount() const;
    int getWordCountFilter() const;
    int getImageCountFilter() const;
    double getImageCropRatio() const;
    bool isUseProxyIp() const;
    bool getWashTitle() const;
    bool isSettingsModified() const;
    QString getProxyApiUrl() const;
    QString getAiApiUrl() const;
    QString getAiModelName() const;
    QString getAiApiKey() const;
    QString getWordPath() const;
    QString getAuthorFilter() const;
    QString getPromptPosition() const;
    QJsonObject getCurrentSettingsObject() const;
    
    // 数据库配置
    QString getDbHost() const;
    int getDbPort() const;
    QString getDbDatabase() const;
    QString getDbUsername() const;
    QString getDbPassword() const;
    bool isDbEnabled() const;

    void loadSettings(); // 可被外部调用刷新配置

public slots:
    void onSaveConfig();

private:
    QString getSettingsPath() const;
    void saveSettingsToFile(const QJsonObject &obj);

    // 线程配置
    QLineEdit *editCrawlerThreads;
    QLineEdit *editAiThreads;
    QLineEdit *editWordThreads;

    // AI配置
    QRadioButton *radioLocalIp;
    QRadioButton *radioProxyIp;
    QButtonGroup *groupProxyIp;
    QLineEdit *editProxyApiUrl;
    QLineEdit *editAiApiUrl;
    QLineEdit *editAiModelName;
    QLineEdit *editAiApiKey;

    // 其他配置
    QLineEdit *editWordPath;
    QLineEdit *editAuthorFilter;
    QLineEdit *editWordCountFilter;
    QLineEdit *editImageCountFilter;
    QLineEdit *editImageCropRatio;

    // 洗标题
    QRadioButton *radioWashTitleYes;
    QRadioButton *radioWashTitleNo;
    QButtonGroup *groupWashTitle;

    // 指令位置
    QRadioButton *radioPromptBefore;
    QRadioButton *radioPromptAfter;
    QButtonGroup *groupPromptPosition;

    // 数据库配置
    QCheckBox *checkDbEnabled;
    QLineEdit *editDbHost;
    QLineEdit *editDbPort;
    QLineEdit *editDbDatabase;
    QLineEdit *editDbUsername;
    QLineEdit *editDbPassword;

    QPushButton *btnSave;

    // 缓存配置
    QJsonObject settings;
    QJsonObject originalSettings; // 保存原始配置

};

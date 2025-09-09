#include "SettingsPage.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QRadioButton>
#include <QButtonGroup>
#include <QPushButton>
#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QFrame>
#include <QFont>
#include <QCoreApplication>

SettingsPage::SettingsPage(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // 线程配置
    QGroupBox *threadGroup = new QGroupBox(tr("线程配置"));
    QFormLayout *threadLayout = new QFormLayout(threadGroup);
    editCrawlerThreads = new QLineEdit;
    editAiThreads = new QLineEdit;
    editWordThreads = new QLineEdit;
    threadLayout->addRow(tr("爬虫线程数"), editCrawlerThreads);
    threadLayout->addRow(tr("AI线程数"), editAiThreads);
    threadLayout->addRow(tr("Word线程数"), editWordThreads);

    // AI模型配置
    QGroupBox *aiGroup = new QGroupBox(tr("AI模型设置"));
    QFormLayout *aiLayout = new QFormLayout(aiGroup);
    editProxyApiUrl = new QLineEdit;
    editAiApiUrl = new QLineEdit;
    editAiModelName = new QLineEdit;
    editAiApiKey = new QLineEdit;
    aiLayout->addRow(tr("代理API地址"), editProxyApiUrl);
    aiLayout->addRow(tr("AI API地址"), editAiApiUrl);
    aiLayout->addRow(tr("AI模型名称"), editAiModelName);
    aiLayout->addRow(tr("AI API Key"), editAiApiKey);

    // 其他设置
    QGroupBox *otherGroup = new QGroupBox(tr("其他设置"));
    QFormLayout *otherLayout = new QFormLayout(otherGroup);
    editWordPath = new QLineEdit;
    editAuthorFilter = new QLineEdit;
    editWordCountFilter = new QLineEdit;
    editImageCountFilter = new QLineEdit;

    // 洗标题
    QHBoxLayout *washTitleLayout = new QHBoxLayout;
    QLabel *washTitleLabel = new QLabel(tr("洗标题:"));
    radioWashTitleYes = new QRadioButton(tr("是"));
    radioWashTitleNo = new QRadioButton(tr("否"));
    groupWashTitle = new QButtonGroup(this);
    groupWashTitle->addButton(radioWashTitleYes);
    groupWashTitle->addButton(radioWashTitleNo);
    washTitleLayout->addWidget(washTitleLabel);
    washTitleLayout->addWidget(radioWashTitleYes);
    washTitleLayout->addWidget(radioWashTitleNo);

    // 指令位置
    QHBoxLayout *promptPosLayout = new QHBoxLayout;
    QLabel *promptPosLabel = new QLabel(tr("指令放置于文章:"));
    radioPromptBefore = new QRadioButton(tr("前"));
    radioPromptAfter = new QRadioButton(tr("后"));
    groupPromptPosition = new QButtonGroup(this);
    groupPromptPosition->addButton(radioPromptBefore);
    groupPromptPosition->addButton(radioPromptAfter);
    promptPosLayout->addWidget(promptPosLabel);
    promptPosLayout->addWidget(radioPromptBefore);
    promptPosLayout->addWidget(radioPromptAfter);

    QHBoxLayout *rowLayout = new QHBoxLayout;
    rowLayout->addLayout(washTitleLayout);
    rowLayout->addSpacing(30);
    rowLayout->addLayout(promptPosLayout);
    rowLayout->addStretch();

    otherLayout->addRow(rowLayout);
    otherLayout->addRow(tr("Word路径"), editWordPath);
    otherLayout->addRow(tr("过滤作者"), editAuthorFilter);
    otherLayout->addRow(tr("过滤字数（字）"), editWordCountFilter);
    otherLayout->addRow(tr("过滤图片（张）"), editImageCountFilter);

    // 保存按钮
    btnSave = new QPushButton(tr("保存配置"));
    btnSave->setMinimumWidth(200);
    btnSave->setMinimumHeight(40);
    connect(btnSave, &QPushButton::clicked, this, &SettingsPage::onSaveConfig);

    mainLayout->addWidget(threadGroup);
    mainLayout->addWidget(aiGroup);
    mainLayout->addWidget(otherGroup);
    mainLayout->addStretch();
    mainLayout->addWidget(btnSave);

    setLayout(mainLayout);

    loadSettings();
}

QString SettingsPage::getSettingsPath() const
{
    QString appDir = QCoreApplication::applicationDirPath();
    QString confDir = appDir + "/conf";
    QDir().mkpath(confDir);
    return confDir + "/settings.json";
}

void SettingsPage::loadSettings()
{
    QFile file(getSettingsPath());
    if (file.open(QIODevice::ReadOnly)) {
        QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        if (doc.isObject())
            settings = doc.object();
        file.close();
    }

    editCrawlerThreads->setText(QString::number(settings.value("crawlerThreadCount").toInt(3)));
    editAiThreads->setText(QString::number(settings.value("aiThreadCount").toInt(2)));
    editWordThreads->setText(QString::number(settings.value("wordThreadCount").toInt(2)));
    editProxyApiUrl->setText(settings.value("proxyApiUrl").toString());
    editAiApiUrl->setText(settings.value("aiApiUrl").toString());
    editAiModelName->setText(settings.value("aiModelName").toString());
    editAiApiKey->setText(settings.value("aiApiKey").toString());
    editWordPath->setText(settings.value("wordPath").toString());
    editAuthorFilter->setText(settings.value("authorFilter").toString());
    editWordCountFilter->setText(QString::number(settings.value("wordCountFilter").toInt(0)));
    editImageCountFilter->setText(QString::number(settings.value("imageCountFilter").toInt(0)));

    bool washTitle = settings.value("washTitle").toBool(true);
    radioWashTitleYes->setChecked(washTitle);
    radioWashTitleNo->setChecked(!washTitle);

    QString promptPos = settings.value("promptPosition").toString("before");
    radioPromptBefore->setChecked(promptPos == "before");
    radioPromptAfter->setChecked(promptPos == "after");
}

void SettingsPage::saveSettingsToFile(const QJsonObject &obj)
{
    QFile file(getSettingsPath());
    if (file.open(QIODevice::WriteOnly)) {
        QJsonDocument doc(obj);
        file.write(doc.toJson(QJsonDocument::Indented));
        file.close();
    }
}

void SettingsPage::onSaveConfig()
{
    QJsonObject obj;
    obj["crawlerThreadCount"] = editCrawlerThreads->text().toInt();
    obj["aiThreadCount"] = editAiThreads->text().toInt();
    obj["wordThreadCount"] = editWordThreads->text().toInt();
    obj["proxyApiUrl"] = editProxyApiUrl->text();
    obj["aiApiUrl"] = editAiApiUrl->text();
    obj["aiModelName"] = editAiModelName->text();
    obj["aiApiKey"] = editAiApiKey->text();
    obj["wordPath"] = editWordPath->text();
    obj["authorFilter"] = editAuthorFilter->text();
    obj["wordCountFilter"] = editWordCountFilter->text().toInt();
    obj["imageCountFilter"] = editImageCountFilter->text().toInt();
    obj["washTitle"] = radioWashTitleYes->isChecked();
    obj["promptPosition"] = radioPromptBefore->isChecked() ? "before" : "after";

    saveSettingsToFile(obj);
    settings = obj;
    QMessageBox::information(this, tr("成功"), tr("配置保存成功！"));
}

// Getter实现
int SettingsPage::getCrawlerThreadCount() const
{
    return editCrawlerThreads->text().toInt();
}
int SettingsPage::getAiThreadCount() const
{
    return editAiThreads->text().toInt();
}
int SettingsPage::getWordThreadCount() const
{
    return editWordThreads->text().toInt();
}
QString SettingsPage::getProxyApiUrl() const
{
    return editProxyApiUrl->text();
}
QString SettingsPage::getAiApiUrl() const
{
    return editAiApiUrl->text();
}
QString SettingsPage::getAiModelName() const
{
    return editAiModelName->text();
}
QString SettingsPage::getAiApiKey() const
{
    return editAiApiKey->text();
}
QString SettingsPage::getWordPath() const
{
    return editWordPath->text();
}
QString SettingsPage::getAuthorFilter() const
{
    return editAuthorFilter->text();
}
int SettingsPage::getWordCountFilter() const
{
    return editWordCountFilter->text().toInt();
}
int SettingsPage::getImageCountFilter() const
{
    return editImageCountFilter->text().toInt();
}
bool SettingsPage::getWashTitle() const
{
    return radioWashTitleYes->isChecked();
}
QString SettingsPage::getPromptPosition() const
{
    return radioPromptBefore->isChecked() ? "before" : "after";
}

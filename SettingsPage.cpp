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
    // 左侧：线程配置和AI模型配置
    QVBoxLayout *leftLayout = new QVBoxLayout;
    QGroupBox *threadGroup = new QGroupBox(tr("线程设置"));
    QFormLayout *threadLayout = new QFormLayout(threadGroup);
    editCrawlerThreads = new QLineEdit;
    editAiThreads = new QLineEdit;
    editWordThreads = new QLineEdit;
    threadLayout->addRow(tr("爬虫线程数"), editCrawlerThreads);
    threadLayout->addRow(tr("AI线程数"), editAiThreads);
    threadLayout->addRow(tr("Word线程数"), editWordThreads);

    QGroupBox *aiGroup = new QGroupBox(tr("模型设置"));
    QFormLayout *aiLayout = new QFormLayout(aiGroup);
    editProxyApiUrl = new QLineEdit;
    editAiApiUrl = new QLineEdit;
    editAiModelName = new QLineEdit;
    editAiApiKey = new QLineEdit;

    // 代理IP选择（单选按钮分组）
    QHBoxLayout *proxyIpLayout = new QHBoxLayout;
    QLabel *proxyIpLabel = new QLabel(tr("IP类型:"));
    radioLocalIp = new QRadioButton(tr("使用本地IP"));
    radioProxyIp = new QRadioButton(tr("使用代理IP"));
    groupProxyIp = new QButtonGroup(this);
    groupProxyIp->addButton(radioLocalIp);
    groupProxyIp->addButton(radioProxyIp);
    proxyIpLayout->addWidget(proxyIpLabel);
    proxyIpLayout->addWidget(radioLocalIp);
    proxyIpLayout->addWidget(radioProxyIp);
    proxyIpLayout->addStretch();

    aiLayout->addRow(proxyIpLayout);
    aiLayout->addRow(tr("代理API地址"), editProxyApiUrl);
    aiLayout->addRow(tr("AI API地址"), editAiApiUrl);
    aiLayout->addRow(tr("AI模型名称"), editAiModelName);
    aiLayout->addRow(tr("AI API Key"), editAiApiKey);

    leftLayout->addWidget(threadGroup);
    leftLayout->addWidget(aiGroup);
    leftLayout->addStretch();

    // 右侧：其他设置
    QVBoxLayout *rightLayout = new QVBoxLayout;
    QGroupBox *otherGroup = new QGroupBox(tr("其他设置"));
    QFormLayout *otherLayout = new QFormLayout(otherGroup);
    editWordPath = new QLineEdit;
    editAuthorFilter = new QLineEdit;
    editWordCountFilter = new QLineEdit;
    editImageCountFilter = new QLineEdit;
    editImageCropRatio = new QLineEdit;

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
    otherLayout->addRow(tr("输出路径"), editWordPath);
    otherLayout->addRow(tr("过滤作者"), editAuthorFilter);
    otherLayout->addRow(tr("过滤字数（字）"), editWordCountFilter);
    otherLayout->addRow(tr("过滤图片（张）"), editImageCountFilter);
    otherLayout->addRow(tr("裁剪图片比例(%)"), editImageCropRatio);

    rightLayout->addWidget(otherGroup);
    rightLayout->addStretch();

    // 分界线
    QFrame *line = new QFrame;
    line->setFrameShape(QFrame::VLine);
    line->setFrameShadow(QFrame::Sunken);
    line->setLineWidth(2);
    line->setMidLineWidth(1);
    line->setMinimumWidth(2);
    line->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Expanding);

    // 保存按钮（居中）
    btnSave = new QPushButton(tr("保存配置"));
    btnSave->setMinimumWidth(200);
    btnSave->setMinimumHeight(40);
    connect(btnSave, &QPushButton::clicked, this, &SettingsPage::onSaveConfig);

    QHBoxLayout *btnLayout = new QHBoxLayout;
    btnLayout->addStretch();
    btnLayout->addWidget(btnSave);
    btnLayout->addStretch();

    // 主横向布局
    QHBoxLayout *mainLayout = new QHBoxLayout;
    mainLayout->addLayout(leftLayout, 2);
    mainLayout->addWidget(line);
    mainLayout->addLayout(rightLayout, 2);

    // 外层纵向布局
    QVBoxLayout *outerLayout = new QVBoxLayout(this);
    outerLayout->addLayout(mainLayout, 1);
    outerLayout->addLayout(btnLayout);
    outerLayout->addStretch();

    setLayout(outerLayout);

    // 默认选中本地IP
    radioLocalIp->setChecked(true);
    editProxyApiUrl->setEnabled(false);

    connect(radioLocalIp, &QRadioButton::toggled, this, [=](bool checked){
        editProxyApiUrl->setEnabled(!checked); // 选本地IP时不可填写
    });
    connect(radioProxyIp, &QRadioButton::toggled, this, [=](bool checked){
        editProxyApiUrl->setEnabled(checked); // 选代理IP时可填写
    });

    loadSettings();
}


QJsonObject SettingsPage::getCurrentSettingsObject() const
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
    obj["imageCropRatio"] = editImageCropRatio->text().toInt();
    obj["UseProxyIp"] = radioProxyIp->isChecked();
    obj["washTitle"] = radioWashTitleYes->isChecked();
    obj["promptPosition"] = radioPromptBefore->isChecked() ? "before" : "after";
    return obj;
}

bool SettingsPage::isSettingsModified() const
{
    return getCurrentSettingsObject() != originalSettings;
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
    editImageCropRatio->setText(QString::number(settings.value("imageCropRatio").toInt(0)));

    bool washTitle = settings.value("washTitle").toBool(true);
    radioWashTitleYes->setChecked(washTitle);
    radioWashTitleNo->setChecked(!washTitle);

    QString promptPos = settings.value("promptPosition").toString("before");
    radioPromptBefore->setChecked(promptPos == "before");
    radioPromptAfter->setChecked(promptPos == "after");


    bool useProxyIp = settings.contains("UseProxyIp") ? settings.value("UseProxyIp").toBool() : false;
    radioProxyIp->setChecked(useProxyIp);
    radioLocalIp->setChecked(!useProxyIp);
    editProxyApiUrl->setEnabled(useProxyIp);

    // 保存原始配置
    originalSettings = getCurrentSettingsObject();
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
    QString wordPath = editWordPath->text().trimmed();

    if (!wordPath.isEmpty()) {
        QDir dir(wordPath);
        if (!dir.exists()) {
            QMessageBox::warning(this, tr("错误"), tr("Word路径不存在，请填写有效的输出目录！"));
            return;
        }
        if (!QFileInfo(wordPath).isDir()) {
            QMessageBox::warning(this, tr("错误"), tr("Word路径必须是一个文件夹！"));
            return;
        }
        // 可选：判断是否可写
        QFile testFile(wordPath + "/_test.tmp");
        if (!testFile.open(QIODevice::WriteOnly)) {
            QMessageBox::warning(this, tr("错误"), tr("Word路径不可写，请检查权限！"));
            return;
        }
        testFile.remove();
    }

    QJsonObject obj = getCurrentSettingsObject();
    saveSettingsToFile(obj);
    settings = obj;
    QMessageBox::information(this, tr("成功"), tr("配置保存成功！"));

    // 这里一定要同步更新原始配置缓存！
    originalSettings = obj;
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
double SettingsPage::getImageCropRatio() const
{
    bool ok = false;
    double val = editImageCropRatio->text().toDouble(&ok);
    if (!ok || val < 0) return 0.0; // 非法输入返回0
    return val / 100.0;
}

bool SettingsPage::getWashTitle() const
{
    return radioWashTitleYes->isChecked();
}
QString SettingsPage::getPromptPosition() const
{
    return radioPromptBefore->isChecked() ? "before" : "after";
}
bool SettingsPage::isUseProxyIp() const
{
    return radioProxyIp->isChecked();
}
QString SettingsPage::getProxyApiUrl() const
{
    return editProxyApiUrl->text().trimmed();
}

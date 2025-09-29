#include "commandmanagepage.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMessageBox>
#include <QLabel>
#include <QCoreApplication>
#include <QFont>
#include <QSizePolicy>

// Base64 工具
static QString base64Encode(const QString &str) {
    return QString::fromUtf8(str.toUtf8().toBase64());
}
static QString base64Decode(const QString &b64) {
    return QString::fromUtf8(QByteArray::fromBase64(b64.toUtf8()));
}

CommandManagePage::CommandManagePage(QWidget *parent)
    : QWidget(parent)
{
    commandsDir = QCoreApplication::applicationDirPath() + "/commands";
    contentDir = commandsDir + "/内容指令";
    titleDir = commandsDir + "/标题指令";
    QDir().mkpath(contentDir);
    QDir().mkpath(titleDir);

    // 左侧列表
    contentListWidget = new QListWidget(this);
    titleListWidget = new QListWidget(this);
    btnAddContent = new QPushButton(tr("新增内容指令"), this);
    btnAddTitle = new QPushButton(tr("新增标题指令"), this);

    QFont btnFont;
    btnFont.setPointSize(12);
    btnAddContent->setFont(btnFont);
    btnAddTitle->setFont(btnFont);
    btnAddContent->setMinimumHeight(32);
    btnAddTitle->setMinimumHeight(32);

    QHBoxLayout *contentLabelLayout = new QHBoxLayout;
    contentLabelLayout->addWidget(new QLabel(tr("内容指令：")));
    contentLabelLayout->addWidget(btnAddContent);

    QHBoxLayout *titleLabelLayout = new QHBoxLayout;
    titleLabelLayout->addWidget(new QLabel(tr("标题指令：")));
    titleLabelLayout->addWidget(btnAddTitle);

    QVBoxLayout *leftLayout = new QVBoxLayout;
    leftLayout->addLayout(contentLabelLayout);
    leftLayout->addWidget(contentListWidget, 1);
    leftLayout->addLayout(titleLabelLayout);
    leftLayout->addWidget(titleListWidget, 1);

    // 右侧输入区
    editName = new QLineEdit(this);

    QVBoxLayout *editLayout = new QVBoxLayout;
    editLayout->addWidget(new QLabel(tr("指令名：")));
    editLayout->addWidget(editName);

    for (int i = 0; i < 4; ++i) {
        editContent[i] = new QTextEdit(this);
        editContent[i]->setPlaceholderText(QString("第%1次内容").arg(i+1));
        editContent[i]->setMinimumHeight(80);
        editLayout->addWidget(new QLabel(tr("第%1次内容：").arg(i+1)));
        editLayout->addWidget(editContent[i]);
    }

    btnSave = new QPushButton(tr("保存修改"), this);
    btnDelete = new QPushButton(tr("删除指令"), this);

    btnSave->setFont(btnFont);
    btnDelete->setFont(btnFont);
    btnSave->setMinimumHeight(40);
    btnDelete->setMinimumHeight(40);
    btnSave->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    btnDelete->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    QHBoxLayout *btnLayout = new QHBoxLayout;
    btnLayout->addWidget(btnSave);
    btnLayout->addWidget(btnDelete);
    editLayout->addLayout(btnLayout);
    editLayout->addStretch();

    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->addLayout(leftLayout, 2);
    mainLayout->addLayout(editLayout, 4);
    setLayout(mainLayout);

    loadCommandList();

    // 信号连接
    connect(contentListWidget, &QListWidget::itemClicked, this, [this]() {
        currentType = "content";
        onCommandSelected();
    });
    connect(titleListWidget, &QListWidget::itemClicked, this, [this]() {
        currentType = "title";
        onCommandSelected();
    });
    connect(btnSave, &QPushButton::clicked, this, &CommandManagePage::onSaveCommand);
    connect(btnDelete, &QPushButton::clicked, this, &CommandManagePage::onDeleteCommand);

    // 新增指令弹窗
    connect(btnAddContent, &QPushButton::clicked, this, [this]() {
        NewCommandDialog dlg(true, this);
        if (dlg.exec() == QDialog::Accepted) {
            QString name = dlg.getCommandName();
            QStringList contents = dlg.getContents();
            if (name.isEmpty()) {
                QMessageBox::warning(this, tr("提示"), tr("请输入指令名！"));
                return;
            }
            QString dirPath = contentDir + "/" + name;
            if (QDir(dirPath).exists()) {
                QMessageBox::warning(this, tr("提示"), tr("指令已存在！"));
                return;
            }
            QDir().mkpath(dirPath);
            bool hasContent = false;
            for (int i = 0; i < 4; ++i) {
                QString content = contents[i];
                if (!content.isEmpty()) {
                    hasContent = true;
                    QString filePath = dirPath + QString("/%1.txt").arg(i+1);
                    QFile file(filePath);
                    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                        file.write(base64Encode(content).toUtf8());
                        file.close();
                    }
                }
            }
            if (hasContent) {
                QMessageBox::information(this, tr("提示"), tr("新增成功！"));
                loadCommandList();
                emit commandListChanged();
            } else {
                QDir(dirPath).removeRecursively();
                QMessageBox::warning(this, tr("提示"), tr("内容不能为空！"));
            }
        }
    });

    connect(btnAddTitle, &QPushButton::clicked, this, [this]() {
        NewCommandDialog dlg(false, this);
        if (dlg.exec() == QDialog::Accepted) {
            QString name = dlg.getCommandName();
            QString content = dlg.getContents().value(0);
            if (name.isEmpty()) {
                QMessageBox::warning(this, tr("提示"), tr("请输入指令名！"));
                return;
            }
            QString filePath = titleDir + "/" + name + ".txt";
            if (QFile::exists(filePath)) {
                QMessageBox::warning(this, tr("提示"), tr("指令已存在！"));
                return;
            }
            if (content.isEmpty()) {
                QMessageBox::warning(this, tr("提示"), tr("内容不能为空！"));
                return;
            }
            QFile file(filePath);
            if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                file.write(base64Encode(content).toUtf8());
                file.close();
                QMessageBox::information(this, tr("提示"), tr("新增成功！"));
                loadCommandList();
                emit commandListChanged();
            } else {
                QMessageBox::warning(this, tr("错误"), tr("保存失败！"));
            }
        }
    });
}

void CommandManagePage::loadCommandList()
{
    contentListWidget->clear();
    titleListWidget->clear();

    QDir cdir(contentDir);
    QStringList contentFolders = cdir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &folder : contentFolders) {
        contentListWidget->addItem(folder);
    }

    QDir tdir(titleDir);
    QStringList titleFiles = tdir.entryList(QStringList() << "*.txt", QDir::Files);
    for (const QString &file : titleFiles) {
        titleListWidget->addItem(file.left(file.length() - 4)); // 去掉.txt
    }
}

void CommandManagePage::onCommandSelected()
{
    QListWidget *listWidget = (currentType == "content") ? contentListWidget : titleListWidget;
    if (!listWidget->currentItem()) return;
    QString name = listWidget->currentItem()->text();
    editName->setText(name);
    for (int i = 0; i < 4; ++i) editContent[i]->clear();

    if (currentType == "content") {
        QString dirPath = contentDir + "/" + name;
        for (int i = 0; i < 4; ++i) {
            QString filePath = dirPath + QString("/%1.txt").arg(i+1);
            QFile file(filePath);
            if (file.open(QIODevice::ReadOnly)) {
                QString b64 = QString::fromUtf8(file.readAll());
                editContent[i]->setPlainText(base64Decode(b64));
            }
        }
    } else {
        QString filePath = titleDir + "/" + name + ".txt";
        QFile file(filePath);
        if (file.open(QIODevice::ReadOnly)) {
            QString b64 = QString::fromUtf8(file.readAll());
            editContent[0]->setPlainText(base64Decode(b64));
        }
        for (int i = 1; i < 4; ++i) editContent[i]->clear();
    }
    currentName = name;
}

void CommandManagePage::onSaveCommand()
{
    QString name = editName->text().trimmed();
    if (name.isEmpty()) {
        QMessageBox::warning(this, tr("提示"), tr("请输入指令名！"));
        return;
    }

    if (currentType == "content") {
        QString dirPath = contentDir + "/" + name;
        QDir().mkpath(dirPath);
        bool hasContent = false;
        for (int i = 0; i < 4; ++i) {
            QString content = editContent[i]->toPlainText().trimmed();
            QString filePath = dirPath + QString("/%1.txt").arg(i+1);
            QFile file(filePath);
            if (!content.isEmpty()) {
                hasContent = true;
                if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                    file.write(base64Encode(content).toUtf8());
                    file.close();
                }
            } else {
                if (QFile::exists(filePath)) QFile::remove(filePath);
            }
        }
        if (hasContent) {
            QMessageBox::information(this, tr("提示"), tr("保存成功！"));
            loadCommandList();
            emit commandListChanged();
            currentName = name;
        } else {
            QMessageBox::warning(this, tr("提示"), tr("内容不能为空！"));
        }
    } else {
        QString content = editContent[0]->toPlainText().trimmed();
        if (content.isEmpty()) {
            QMessageBox::warning(this, tr("提示"), tr("内容不能为空！"));
            return;
        }
        QString filePath = titleDir + "/" + name + ".txt";
        QFile file(filePath);
        if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            file.write(base64Encode(content).toUtf8());
            file.close();
            QMessageBox::information(this, tr("提示"), tr("保存成功！"));
            loadCommandList();
            emit commandListChanged();
            currentName = name;
        } else {
            QMessageBox::warning(this, tr("错误"), tr("保存失败！"));
        }
    }
}

void CommandManagePage::onDeleteCommand()
{
    QString name = editName->text().trimmed();
    if (name.isEmpty()) return;
    if (QMessageBox::question(this, tr("删除指令"), tr("确定要删除该指令吗？")) != QMessageBox::Yes) return;

    if (currentType == "content") {
        QString dirPath = contentDir + "/" + name;
        QDir dir(dirPath);
        dir.removeRecursively();
        loadCommandList();
        emit commandListChanged();
        editName->clear();
        for (int i = 0; i < 4; ++i) editContent[i]->clear();
    } else {
        QString filePath = titleDir + "/" + name + ".txt";
        QFile::remove(filePath);
        loadCommandList();
        emit commandListChanged();
        editName->clear();
        for (int i = 0; i < 4; ++i) editContent[i]->clear();
    }
}

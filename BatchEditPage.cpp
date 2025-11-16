#include "BatchEditPage.h"
#include "SettingsPage.h"
#include "runpython.h"
#include "Logger.h"
#include "DatabaseManager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QHeaderView>
#include <QMessageBox>
#include <QDir>
#include <QCoreApplication>
#include <QFile>
#include <QSettings>
#include <xlsxdocument.h>

QStringList getContentCommandText(const QString& commandName)
{
    QString cmdDir = QCoreApplication::applicationDirPath() + "/commands/内容指令/" + commandName;
    QStringList texts;
    for (int i = 1; i <= 4; ++i) {
        QString filePath = cmdDir + QString("/%1.txt").arg(i);
        QFile file(filePath);
        if (file.exists() && file.open(QIODevice::ReadOnly)) {
            QString b64 = QString::fromUtf8(file.readAll());
            QString text = QString::fromUtf8(QByteArray::fromBase64(b64.toUtf8()));
            if (!text.trimmed().isEmpty())
                texts << text;
        }
    }
    return texts; // 返回每段prompt的QStringList
}

QString getTitleCommandText(const QString& commandName)
{
    QString filePath = QCoreApplication::applicationDirPath() + "/commands/标题指令/" + commandName + ".txt";
    QFile file(filePath);
    if (file.exists() && file.open(QIODevice::ReadOnly)) {
        QString b64 = QString::fromUtf8(file.readAll());
        return QString::fromUtf8(QByteArray::fromBase64(b64.toUtf8()));
    }
    return "";
}


BatchEditPage::BatchEditPage(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QWidget *topBar = setupTopBar();
    setupTable();

    mainLayout->addWidget(topBar);
    mainLayout->addWidget(table);
    setLayout(mainLayout);

    btnPause->setEnabled(false);
    btnStart->setEnabled(true);

    globalManager = new QNetworkAccessManager(this); // 全局manager
    qRegisterMetaType<TaskItem*>("TaskItem*");
    connect(this, &BatchEditPage::requestOpenAI, this, &BatchEditPage::onRequestOpenAI);
}

BatchEditPage::~BatchEditPage()
{
    stopPipeline();
}

void BatchEditPage::setSettingsPage(SettingsPage *settings)
{
    settingsPage = settings;
}

QWidget* BatchEditPage::setupTopBar()
{
    QHBoxLayout *topLayout = new QHBoxLayout;

    btnImportLinks = new QPushButton(tr("导入链接"), this);
    btnImportLinks->setFixedWidth(100);

    comboCommand = new QComboBox(this);
    comboCommand->setFixedWidth(120);

    comboTitleCommand = new QComboBox(this);
    comboTitleCommand->setFixedWidth(120);

    // 洗标题选项：下拉框
    comboWashTitle = new QComboBox(this);
    comboWashTitle->addItem(tr("依据原文"));
    comboWashTitle->addItem(tr("依据原标题"));
    comboWashTitle->setFixedWidth(120);

    // 不洗标题：勾选框
    checkNoWashTitle = new QCheckBox(tr("不洗标题"), this);

    btnOutputPath = new QPushButton(tr("打开输出路径"), this);
    btnOutputPath->setFixedWidth(120);
    outputPathLabel = new QLabel(this);

    btnPause = new QPushButton(tr("暂停"), this);
    btnPause->setFixedWidth(80);

    btnStart = new QPushButton(tr("启动"), this);
    btnStart->setFixedWidth(80);

    topLayout->addWidget(btnImportLinks);
    topLayout->addSpacing(10);
    topLayout->addWidget(new QLabel(tr("指令:")));
    topLayout->addWidget(comboCommand);
    topLayout->addSpacing(10);
    topLayout->addWidget(new QLabel(tr("标题指令:")));
    topLayout->addWidget(comboTitleCommand);
    topLayout->addSpacing(10);

    topLayout->addWidget(new QLabel(tr("洗标题:")));
    topLayout->addWidget(comboWashTitle);
    topLayout->addWidget(checkNoWashTitle);

    topLayout->addSpacing(10);
    topLayout->addWidget(btnOutputPath);
    topLayout->addWidget(outputPathLabel);
    topLayout->addSpacing(10);
    topLayout->addWidget(btnPause);
    topLayout->addWidget(btnStart);
    topLayout->addStretch();

    QWidget *topBar = new QWidget(this);
    topBar->setLayout(topLayout);

    connect(btnImportLinks, &QPushButton::clicked, this, &BatchEditPage::onImportLinks);
    connect(btnOutputPath, &QPushButton::clicked, this, &BatchEditPage::onSelectOutputPath);
    connect(btnStart, &QPushButton::clicked, this, &BatchEditPage::onStart);
    connect(btnPause, &QPushButton::clicked, this, &BatchEditPage::onPause);
    //connect(comboWashTitle, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &BatchEditPage::onWashTitleChanged);
    connect(checkNoWashTitle, &QCheckBox::toggled, this, &BatchEditPage::onNoWashTitleChanged);

    // 页面加载时立即刷新指令下拉框
    refreshCommandCombos();

    // 加载上次选项
    loadWashTitleSettings();

    return topBar;
}

// 保存/加载洗标题设置
void BatchEditPage::loadWashTitleSettings()
{
    QSettings settings("YourCompany", "YourAppxiuhu");
    int washIndex = settings.value("WashTitleIndex", 0).toInt();
    bool noWashChecked = settings.value("NoWashTitleChecked", false).toBool();

    comboWashTitle->setCurrentIndex(washIndex);
    checkNoWashTitle->setChecked(noWashChecked);

    // 设置控件状态
    updateWashTitleUi();
}

void BatchEditPage::saveWashTitleSettings()
{
    QSettings settings("YourCompany", "YourAppxiuhu");
    settings.setValue("WashTitleIndex", comboWashTitle->currentIndex());
    settings.setValue("NoWashTitleChecked", checkNoWashTitle->isChecked());
}

// 控件状态联动
void BatchEditPage::updateWashTitleUi()
{
    bool noWash = checkNoWashTitle->isChecked();
    comboWashTitle->setEnabled(!noWash);
    comboWashTitle->setCurrentIndex(noWash ? -1 : comboWashTitle->currentIndex());
    comboTitleCommand->setEnabled(!noWash);
    if (noWash) {
        comboWashTitle->setCurrentIndex(-1); // 展示为空
    } else {
        if (comboWashTitle->currentIndex() == -1)
            comboWashTitle->setCurrentIndex(0);
    }
}

// 信号槽
void BatchEditPage::onWashTitleChanged(int index)
{
    saveWashTitleSettings();
    updateWashTitleUi();
}

void BatchEditPage::onNoWashTitleChanged(bool checked)
{
    saveWashTitleSettings();
    updateWashTitleUi();
}


void BatchEditPage::refreshCommandCombos()
{
    // 内容指令
    comboCommand->clear();
    QString contentDir = QCoreApplication::applicationDirPath() + "/commands/内容指令";
    QDir cdir(contentDir);
    QStringList contentFolders = cdir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);

    if (contentFolders.isEmpty()) {
        comboCommand->addItem(tr("无内容指令"));
        comboCommand->setEnabled(false);
    } else {
        comboCommand->addItems(contentFolders);
        comboCommand->setEnabled(true);
        comboCommand->setCurrentIndex(0);
    }

    // 标题指令
    comboTitleCommand->clear();
    QString titleDir = QCoreApplication::applicationDirPath() + "/commands/标题指令";
    QDir tdir(titleDir);
    QStringList titleFiles = tdir.entryList(QStringList() << "*.txt", QDir::Files);

    if (titleFiles.isEmpty()) {
        comboTitleCommand->addItem(tr("无标题指令"));
        comboTitleCommand->setEnabled(false);
    } else {
        for (const QString &file : titleFiles) {
            comboTitleCommand->addItem(file.left(file.length() - 4));
        }
        comboTitleCommand->setEnabled(true);
        comboTitleCommand->setCurrentIndex(0);
    }
}



void BatchEditPage::setupTable()
{
    table = new QTableWidget(0, 6, this);
    table->setHorizontalHeaderLabels({"ID", "原文链接", "原文标题", "原文作者", "状态", "备注"});
    table->verticalHeader()->setVisible(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    table->setColumnWidth(0, 70); // ID
    table->setColumnWidth(1, 600); // 链接
    table->setColumnWidth(2, 800); // 标题
    table->setColumnWidth(3, 200); // 作者
    table->setColumnWidth(4, 180); // 状态
    table->setColumnWidth(5, 360); // 备注
    table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch);
}

void BatchEditPage::onImportLinks()
{
    QString fileName = QFileDialog::getOpenFileName(
        this, tr("选择链接文件"), QDir::homePath(), tr("Excel文件 (*.xlsx)")
        );
    if (fileName.isEmpty()) return;

    // 读取Excel并缓存
    QXlsx::Document xlsx(fileName);

    QMap<QString, int> colMap;
    int firstRow = 1;
    int colCount = 1;
    while (true) {
        QString colName = xlsx.read(firstRow, colCount).toString().trimmed();
        if (colName.isEmpty()) break;
        colMap[colName] = colCount;
        ++colCount;
    }
    int idxTitle = colMap.value("标题", -1);
    int idxAuthor = colMap.value("作者", -1);
    int idxLink = colMap.value("链接", -1);

    if (idxTitle == -1 || idxAuthor == -1 || idxLink == -1) {
        QMessageBox::warning(this, tr("表头错误"), tr("表头必须包含“标题”“作者”“链接”三列！"));
        return;
    }

    table->clearContents();
    table->setRowCount(0);
    allTasks.clear();

    int row = 2;
    int id = 1;
    while (true) {
        QString title = xlsx.read(row, idxTitle).toString().trimmed();
        QString author = xlsx.read(row, idxAuthor).toString().trimmed();
        QString link = xlsx.read(row, idxLink).toString().trimmed();
        if (title.isEmpty() && author.isEmpty() && link.isEmpty())
            break;

        int newRow = table->rowCount();
        table->insertRow(newRow);
        table->setItem(newRow, 0, new QTableWidgetItem(QString::number(id)));
        table->setItem(newRow, 1, new QTableWidgetItem(link));
        table->setItem(newRow, 2, new QTableWidgetItem(title));
        table->setItem(newRow, 3, new QTableWidgetItem(author));
        table->setItem(newRow, 4, new QTableWidgetItem(""));
        table->setItem(newRow, 5, new QTableWidgetItem(""));

        TaskItem task;
        task.row = newRow;
        task.url = link;
        task.title = title;
        task.author = author;
        task.needAI = true;
        allTasks.push_back(task);

        ++row; ++id;
    }

    finishedCount = 0;
    totalCount = allTasks.size();
    emit progressChanged(finishedCount, totalCount);
}

void BatchEditPage::onRequestOpenAI(TaskItem* item, const QStringList& prompts, QString titlePrompt, bool washTitle, int washTitleMode)
{
    qDebug() << "onRequestOpenAI1: " ;
    QString apiKey = settingsPage ? settingsPage->getAiApiKey() : "";
    QString apiUrl = settingsPage ? settingsPage->getAiApiUrl() : "";
    QString model = settingsPage ? settingsPage->getAiModelName() : "gpt-3.5-turbo";

    QUrl url(apiUrl);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("Authorization", QString("Bearer %1").arg(apiKey).toUtf8());

    QString input = item->content;
    QString status = "AI完成";
    QString remark = "已推理";
    QString newTitle;

    // 链式多轮推理
    for (int i = 0; i < prompts.size(); ++i) {
        qDebug() << "链式多轮推理 " ;
        QString currPrompt = prompts[i];
        QJsonObject msgObj;
        msgObj["role"] = "user";
        msgObj["content"] = input + "\n" + currPrompt;
        QJsonArray messages;
        messages.append(msgObj);
        QJsonObject reqObj;
        reqObj["model"] = model;
        reqObj["messages"] = messages;
        reqObj["stream"] = false;

        QByteArray body = QJsonDocument(reqObj).toJson();
        QEventLoop loop;
        QNetworkReply* reply = globalManager->post(request, body);
        connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
        loop.exec();

        QString aiOutput;
        if (reply->error() == QNetworkReply::NoError) {
            QByteArray respData = reply->readAll();
            QJsonParseError err;
            QJsonDocument respDoc = QJsonDocument::fromJson(respData, &err);
            if (err.error == QJsonParseError::NoError) {
                auto obj = respDoc.object();
                if (obj.contains("choices")) {
                    auto choices = obj["choices"].toArray();
                    if (!choices.isEmpty()) {
                        auto msg = choices[0].toObject()["message"].toObject();
                        aiOutput = msg["content"].toString().trimmed();
                    }
                }
            }
        } else {
            status = "AI失败";
            remark = reply->errorString();
            qDebug() << "AI失败云雾返回的错误: " << remark;
            reply->deleteLater();
            break; // 失败直接跳出
        }
        reply->deleteLater();
        input = aiOutput; // 下一轮用本轮输出
        qDebug() << "onRequestOpenAI : " << i << "==" << input;
    }

    QString newContent = input;
    QString promptSource;

    // 洗标题（如需）
    if (washTitle && !titlePrompt.isEmpty() && !newContent.isEmpty()) {
        // 判断洗标题模式
        if (washTitleMode == 0) {
            // 依据原文洗
            promptSource = newContent; // 原文内容
        } else if (washTitleMode == 1) {
            // 依据原标题洗
            promptSource = newTitle; // 已经原标题
        } else {
            // 其它模式，默认用原文
            promptSource = newContent;
        }

        QJsonObject msgObj2;
        msgObj2["role"] = "user";
        msgObj2["content"] = promptSource + " " + titlePrompt;
        QJsonArray messages2;
        messages2.append(msgObj2);
        QJsonObject reqObj2;
        reqObj2["model"] = model;
        reqObj2["messages"] = messages2;
        reqObj2["stream"] = false;

        QByteArray body2 = QJsonDocument(reqObj2).toJson();
        QEventLoop loop2;
        QNetworkReply* reply2 = globalManager->post(request, body2);
        connect(reply2, &QNetworkReply::finished, &loop2, &QEventLoop::quit);
        loop2.exec();

        if (reply2->error() == QNetworkReply::NoError) {
            QByteArray respData2 = reply2->readAll();
            QJsonParseError err2;
            QJsonDocument respDoc2 = QJsonDocument::fromJson(respData2, &err2);
            if (err2.error == QJsonParseError::NoError) {
                auto obj2 = respDoc2.object();
                if (obj2.contains("choices")) {
                    auto choices2 = obj2["choices"].toArray();
                    if (!choices2.isEmpty()) {
                        auto msg2 = choices2[0].toObject()["message"].toObject();
                        newTitle = msg2["content"].toString().trimmed();
                    }
                }
            }
        }
        reply2->deleteLater();
    }

    // 更新TaskItem内容
    if (!newContent.isEmpty()) item->content = newContent;
    if (!newTitle.isEmpty()) item->title = newTitle;

    QMutexLocker locker(&wordLock);
    wordQueue.enqueue(item);
    wordCond.wakeOne();

    // 更新表格
    QMetaObject::invokeMethod(table, [item, status, remark, newContent, newTitle, this]() {
        table->item(item->row, 4)->setText(status);
        table->item(item->row, 5)->setText(remark);
        //if (!newContent.isEmpty()) table->item(item->row, 2)->setText(newContent);
        //if (!newTitle.isEmpty()) table->item(item->row, 2)->setText(newTitle); // 或其它列
    }, Qt::QueuedConnection);
}



void BatchEditPage::onSelectOutputPath()
{
    QString dir = QFileDialog::getExistingDirectory(
        this, tr("选择输出路径"), QCoreApplication::applicationDirPath()
        );
    if (!dir.isEmpty()) {
        outputPath = dir;
        outputPathLabel->setText(dir);
    }
}

void BatchEditPage::onWashTitleChanged(bool checked)
{
    if (checked) {
        checkNoWashTitle->setChecked(false);
        comboTitleCommand->setEnabled(true);
    } else {
        if (!checkNoWashTitle->isChecked())
            checkNoWashTitle->setChecked(true);
    }
}


void BatchEditPage::onStart()
{
    if (pipelineRunning) return;
    if (allTasks.isEmpty()) {
        QMessageBox::warning(this, tr("提示"), tr("请先导入任务！"));
        return;
    }
    pipelineRunning = true;
    btnStart->setEnabled(false);
    btnPause->setEnabled(true);

    // 从 settingsPage 读取线程数（如未设置则用默认）
    int crawlerThreads = settingsPage ? settingsPage->getCrawlerThreadCount() : 3;
    int aiThreads = settingsPage ? settingsPage->getAiThreadCount() : 2;
    int wordThreads = settingsPage ? settingsPage->getWordThreadCount() : 2;
    initThreadPools(crawlerThreads, aiThreads, wordThreads);
    startPipeline();
}

void BatchEditPage::onPause()
{
    if (!pipelineRunning) return;
    pipelineRunning = false;
    btnStart->setEnabled(true);
    btnPause->setEnabled(false);
    stopPipeline();
}

void BatchEditPage::initThreadPools(int crawlerThreads, int aiThreads, int wordThreads)
{
    stopPipeline();
    crawlerPool = std::make_unique<SimpleThreadPool>(crawlerThreads);
    aiPool = std::make_unique<SimpleThreadPool>(aiThreads);
    wordPool = std::make_unique<SimpleThreadPool>(wordThreads);
    crawlerPool->start();
    aiPool->start();
    wordPool->start();
}


void BatchEditPage::launchCrawlerThreads(const QString& proxyApiUrl, int wordCountFilter, int imageCountFilter,bool isuseproxyip ,bool issave)
{
    int crawlerThreads = settingsPage ? settingsPage->getCrawlerThreadCount() : 3;
    for (int i = 0; i < crawlerThreads; ++i) {
        crawlerPool->addTask([=]() {
            while (true) {
                if (isStopping) break;
                TaskItem* item = nullptr;
                {
                    QMutexLocker locker(&crawlerLock);
                    while (crawlerQueue.isEmpty()) {
                        crawlerCond.wait(&crawlerLock); // 空队列时等待
                    }
                    item = crawlerQueue.dequeue();
                }
                if (isStopping) break;
                item->status = "爬虫处理中";
                item->remark = "";
                QMetaObject::invokeMethod(table, [row=item->row, status=item->status, remark=item->remark, this]() {
                    table->item(row, 4)->setText(status);
                    table->item(row, 5)->setText(remark);
                }, Qt::QueuedConnection);
                Logger::info("DEBUG", QString("Row %1: 爬虫开始 %2").arg(item->row).arg(item->url));

                bool crawlerok = runPythonCrawler(*item, proxyApiUrl, wordCountFilter, imageCountFilter, isuseproxyip , issave);

                Logger::info("DEBUG", QString("Row %1: 爬虫结束").arg(item->row));

                if (crawlerok) {
                    // 保存到数据库（如果启用）
                    if (settingsPage && settingsPage->isDbEnabled()) {
                        if (!dbManager || !dbManager->isConnected()) {
                            initDatabase();
                        }
                        if (dbManager && dbManager->isConnected()) {
                            dbManager->saveArticle(
                                item->url,
                                item->title,
                                item->author,
                                item->content,
                                item->images,
                                "crawled",
                                "已爬取"
                            );
                        }
                    }
                    
                    //if (item.needAI) {
                    if (1) {
                        QMutexLocker locker(&aiLock);
                        aiQueue.enqueue(item);
                        aiCond.wakeOne();
                    } else {
                        QMutexLocker locker(&wordLock);
                        wordQueue.enqueue(item);
                        wordCond.wakeOne();
                    }
                } else {
                    // 爬取失败，直接标记为不符合条件，不入队列
                    item->status = "× 失败";
                    if (item->remark.isEmpty()) {
                        item->remark = "不符合条件";
                    }
                    QMetaObject::invokeMethod(table, [row=item->row, status=item->status, remark=item->remark, this]() {
                        QTableWidgetItem* statusItem = table->item(row, 4);
                        if (!statusItem) {
                            statusItem = new QTableWidgetItem;
                            table->setItem(row, 4, statusItem);
                        }
                        statusItem->setText(status);
                        statusItem->setForeground(QBrush(Qt::red));
                        QTableWidgetItem* remarkItem = table->item(row, 5);
                        if (!remarkItem) {
                            remarkItem = new QTableWidgetItem;
                            table->setItem(row, 5, remarkItem);
                        }
                        remarkItem->setText(remark);
                        finishedCount++;
                        emit progressChanged(finishedCount, totalCount);
                    }, Qt::QueuedConnection);
                }
            }
        });
    }
}

void BatchEditPage::launchAIThreads()
{
    int aiThreads = settingsPage ? settingsPage->getAiThreadCount() : 2;
    for (int i = 0; i < aiThreads; ++i) {
        aiPool->addTask([=]() {
            while (true) {
                if (isStopping) break;
                TaskItem* item = nullptr;
                {
                    QMutexLocker locker(&aiLock);
                    while (aiQueue.isEmpty()) {
                        aiCond.wait(&aiLock); // 空队列时等待
                    }
                    item = aiQueue.dequeue();
                }
                if (isStopping) break;
                item->status = "AI处理中";
                item->remark = "";
                QMetaObject::invokeMethod(table, [row=item->row, status=item->status, remark=item->remark, this]() {
                    table->item(row, 4)->setText(status);
                    table->item(row, 5)->setText(remark);
                }, Qt::QueuedConnection);
                Logger::info("DEBUG", QString("Row %1: AI开始").arg(item->row));

                // 获取洗标题参数
                bool noWashTitle = checkNoWashTitle->isChecked();
                int washTitleMode = comboWashTitle->currentIndex(); // 0=原文，1=原标题

                // 你可以把参数打日志
                qDebug() << "AI线程参数: noWashTitle=" << noWashTitle << ", washTitleMode=" << washTitleMode;

                // 发信号给主线程，由主线程发起网络请求
                emit requestOpenAI(item, currentPrompts, currentTitlePrompt, noWashTitle, washTitleMode);

                Logger::info("DEBUG", QString("Row %1: AI结束").arg(item->row));
            }
        });
    }
}

void BatchEditPage::launchWordThreads(const QString& proxyApiUrl, double cropPercent,bool isuseproxyip)
{
    int wordThreads = settingsPage ? settingsPage->getWordThreadCount() : 2;
    for (int i = 0; i < wordThreads; ++i) {
        wordPool->addTask([=]() {
            while (true) {
                if (isStopping) break;
                TaskItem* item = nullptr;
                {
                    QMutexLocker locker(&wordLock);
                    while (wordQueue.isEmpty()) {
                        wordCond.wait(&wordLock); // 空队列时等待
                    }
                    item = wordQueue.dequeue();
                }
                if (isStopping) break;
                item->status = "Word处理中";
                item->remark = "";
                QMetaObject::invokeMethod(table, [row=item->row, status=item->status, remark=item->remark, this]() {
                    table->item(row, 4)->setText(status);
                    table->item(row, 5)->setText(remark);
                }, Qt::QueuedConnection);

                Logger::info("DEBUG", QString("Row %1: Word生成内容 %2").arg(item->row).arg(item->content));
                Logger::info("DEBUG", QString("Row %1: Word生成开始").arg(item->row));

                QString outputPath = this->outputPath; // 你的输出路径变量
                bool wordOk = runPythonWord(*item, proxyApiUrl,cropPercent,outputPath,isuseproxyip);

                if (wordOk) {
                    item->status = "Word完成";
                    item->remark = "已生成Word";
                    Logger::info("DEBUG", QString("Row %1: Word生成成功").arg(item->row));
                } else {
                    item->status = "Word失败";
                    // runPythonWord内部已设置item->remark为失败原因
                    Logger::error("DEBUG", QString("Row %1: Word生成失败 %2").arg(item->row).arg(item->remark));
                }

                QMetaObject::invokeMethod(table, [row=item->row, status=item->status, remark=item->remark, this]() {
                    table->item(row, 4)->setText(status);
                    table->item(row, 5)->setText(remark);
                    finishedCount++;
                    emit progressChanged(finishedCount, totalCount);
                }, Qt::QueuedConnection);

                Logger::info("DEBUG", QString("Row %1: Word生成结束").arg(item->row));
            }
        });
    }
}

void BatchEditPage::startPipeline()
{
    isStopping = false;
    finishedCount = 0;
    // 每次启动前都重新读取最新指令
    QString contentCommandName = comboCommand->currentText();
    QString titleCommandName = comboTitleCommand->currentText();

    currentPrompts = getContentCommandText(contentCommandName);
    currentTitlePrompt = getTitleCommandText(titleCommandName);

    // if (currentPrompts.isEmpty() || currentTitlePrompt.isEmpty()) {
    if (currentPrompts.isEmpty()) {
        QMessageBox::warning(this, tr("提示"), tr("指令为空，请检查指令设置！"));
        return;
    }
    emit progressChanged(finishedCount, totalCount);

    // 清空队列
    {
        QMutexLocker locker(&crawlerLock);
        crawlerQueue.clear();
    }
    {
        QMutexLocker locker(&aiLock);
        aiQueue.clear();
    }
    {
        QMutexLocker locker(&wordLock);
        wordQueue.clear();
    }

    // 获取配置
    const int wordCountFilter = settingsPage ? settingsPage->getWordCountFilter() : 300;
    const int imageCountFilter = settingsPage ? settingsPage->getImageCountFilter() : 3;
    bool isuseproxyip = false;
    if (settingsPage->isUseProxyIp()) {
        // 使用代理
        isuseproxyip = true;
    }
    QString proxyApiUrl = settingsPage ? settingsPage->getProxyApiUrl() : "";
    QString authorFilter = settingsPage ? settingsPage->getAuthorFilter() : "";
    const double  cropPercent = settingsPage ? settingsPage->getImageCropRatio() : 0.15;
    QStringList filterList = authorFilter.split("|", Qt::SkipEmptyParts);
    bool issave = false;

    for (TaskItem& item : allTasks) {
        // 判断是否在过滤名单
        bool skip = false;
        for (const QString& filter : filterList) {
            if (item.author.trimmed() == filter.trimmed()) {
                skip = true;
                break;
            }
        }

        if (skip) {
            item.status = "× 失败";
            item.remark = "作者不符合条件";
            QMetaObject::invokeMethod(table, [row=item.row, status=item.status, remark=item.remark, this]() {
                QTableWidgetItem* statusItem = table->item(row, 4);
                if (!statusItem) {
                    statusItem = new QTableWidgetItem;
                    table->setItem(row, 4, statusItem);
                }
                statusItem->setText(status);
                statusItem->setForeground(QBrush(Qt::red));
                QTableWidgetItem* remarkItem = table->item(row, 5);
                if (!remarkItem) {
                    remarkItem = new QTableWidgetItem;
                    table->setItem(row, 5, remarkItem);
                }
                remarkItem->setText(remark);
                finishedCount++;
                emit progressChanged(finishedCount, totalCount);
            }, Qt::QueuedConnection);
            continue; // 跳过流水线
        }
        QMutexLocker locker(&crawlerLock);
        crawlerQueue.enqueue(&item);
    }
    crawlerCond.wakeAll(); // 唤醒所有爬虫线程

    // 初始化数据库连接（如果启用）
    if (settingsPage && settingsPage->isDbEnabled()) {
        initDatabase();
    }

    launchCrawlerThreads(proxyApiUrl, wordCountFilter, imageCountFilter, isuseproxyip,issave);
    launchAIThreads();
    launchWordThreads(proxyApiUrl,cropPercent,isuseproxyip);
}

bool BatchEditPage::initDatabase()
{
    if (!settingsPage || !settingsPage->isDbEnabled()) {
        return false;
    }

    if (dbManager && dbManager->isConnected()) {
        return true;
    }

    DatabaseManager::DbConfig config;
    config.host = settingsPage->getDbHost();
    config.port = settingsPage->getDbPort();
    config.database = settingsPage->getDbDatabase();
    config.username = settingsPage->getDbUsername();
    config.password = settingsPage->getDbPassword();
    config.charset = "utf8mb4";

    if (config.host.isEmpty() || config.database.isEmpty() || config.username.isEmpty()) {
        Logger::error("Database", "数据库配置不完整，无法连接");
        return false;
    }

    if (!dbManager) {
        dbManager = std::make_unique<DatabaseManager>(this);
    }

    if (dbManager->initialize(config)) {
        Logger::info("Database", "数据库连接成功");
        return true;
    } else {
        Logger::error("Database", QString("数据库连接失败: %1").arg(dbManager->lastError()));
        return false;
    }
}


void BatchEditPage::stopPipeline()
{
    isStopping = true;
    crawlerCond.wakeAll();
    aiCond.wakeAll();
    wordCond.wakeAll();

    if (crawlerPool) crawlerPool->stop();
    if (aiPool) aiPool->stop();
    if (wordPool) wordPool->stop();
    crawlerPool.reset();
    aiPool.reset();
    wordPool.reset();
}

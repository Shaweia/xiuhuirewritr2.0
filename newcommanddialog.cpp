#include "newcommanddialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>

NewCommandDialog::NewCommandDialog(bool isContentType, QWidget *parent)
    : QDialog(parent), isContentType(isContentType)
{
    setWindowTitle(isContentType ? tr("新增内容指令") : tr("新增标题指令"));
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    mainLayout->addWidget(new QLabel(tr("指令名：")));
    editName = new QLineEdit(this);
    mainLayout->addWidget(editName);

    for (int i = 0; i < 4; ++i) {
        editContent[i] = new QTextEdit(this);
        editContent[i]->setPlaceholderText(QString("第%1次内容").arg(i+1));
        mainLayout->addWidget(new QLabel(QString("第%1次内容：").arg(i+1)));
        mainLayout->addWidget(editContent[i]);
        if (!isContentType && i > 0) { // 标题指令只用第一个输入框
            editContent[i]->setDisabled(true);
        }
    }

    QHBoxLayout *btnLayout = new QHBoxLayout;
    QPushButton *btnOk = new QPushButton(tr("确定"), this);
    QPushButton *btnCancel = new QPushButton(tr("取消"), this);
    btnLayout->addStretch();
    btnLayout->addWidget(btnOk);
    btnLayout->addWidget(btnCancel);
    mainLayout->addLayout(btnLayout);

    connect(btnOk, &QPushButton::clicked, this, &QDialog::accept);
    connect(btnCancel, &QPushButton::clicked, this, &QDialog::reject);

    setLayout(mainLayout);
    resize(400, 500);
}

QString NewCommandDialog::getCommandName() const
{
    return editName->text().trimmed();
}

QStringList NewCommandDialog::getContents() const
{
    QStringList list;
    for (int i = 0; i < 4; ++i)
        list << editContent[i]->toPlainText().trimmed();
    return list;
}

#include "loginwindow.h"


LoginWindow::LoginWindow(QWidget *parent) : QDialog(parent) {

    // 设置窗口基础样式
    // setStyleSheet(R"(
    //     QDialog {
    //         background-color: #FFFFE0;
    //     }
    //     QLabel {
    //         color: #8B4513;  /* 棕色文字 */
    //         font-size: 18px;
    //     }
    //     QLineEdit {
    //         background-color: #FFFFFF;
    //         border: 1px solid #DAA520;
    //         padding: 8px;
    //     }
    //     QPushButton {
    //         background-color: #DAA520;
    //         color: white;
    //         border: none;
    //         padding: 10px;
    //         font-size: 16px;
    //     }
    // )");

    setWindowTitle(tr("绣虎AI"));
    // 设置图标（测试资源路径）
    if (QIcon(":/resources/icons/xiuhu.ico").isNull()) {
        qDebug() << "Error: Icon path is invalid!";
    } else {
        setWindowIcon(QIcon(":/resources/icons/xiuhu.ico"));
    }
    setFixedSize(400, 300);  // 适当增加窗口高度以适应新布局

    QLabel *titleLabel = new QLabel(tr("欢迎登录"), this);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 18px;");  // 可选：增大标题字体

    // 卡密输入框（高度40px）
    usernameEdit = new QLineEdit(this);
    usernameEdit->setPlaceholderText(tr("卡密"));
    usernameEdit->setFixedHeight(40);
    usernameEdit->setStyleSheet("QLineEdit { padding: 8px; }");  // 可选：增加内部边距

    // 卡密按钮（高度45px）
    loginButton = new QPushButton(tr("卡密验证"), this);
    loginButton->setFixedHeight(45);
    loginButton->setStyleSheet("QPushButton { font-size: 16px; }");  // 可选：增大按钮文字
    connect(loginButton, &QPushButton::clicked, this, &LoginWindow::attemptLogin);

    // 布局设置（输入框和按钮之间间距30px）
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(40, 20, 40, 20);  // 可选：设置布局外边缘边距（左,上,右,下）
    layout->addWidget(titleLabel);
    layout->addSpacing(20);           // 标题和输入框之间的间距
    layout->addWidget(usernameEdit);
    layout->addSpacing(30);           // 输入框和按钮之间的间距
    layout->addWidget(loginButton);
}

void LoginWindow::attemptLogin()
{
    // 简单验证逻辑，实际项目中应加密验证
    if(usernameEdit->text() == "1") {
        emit loginSuccess();
        accept();  // 关闭登录窗口
    } else {
        QMessageBox::warning(this, tr("错误"), tr("卡密错误，请联系软件作者"));
    }
}

LoginWindow::~LoginWindow() {}

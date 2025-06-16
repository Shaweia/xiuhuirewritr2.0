#include "mainwindow.h"
#include <QLabel>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{

    setWindowTitle(tr("绣虎AI"));

    // 设置图标
    if (QIcon(":/resources/icons/xiuhu.ico").isNull()) {
        qDebug() << "Error: Icon path is invalid!";
    } else {
        setWindowIcon(QIcon(":/resources/icons/xiuhu.ico"));
    }

    // 设置默认大小（建议尺寸）
    resize(1280, 800);

    // 允许窗口缩放（关键设置）
    setMinimumSize(800, 600);  // 设置最小尺寸限制
    setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX); // 取消最大尺寸限制

    // 启用最大化按钮（默认已启用，无需额外设置）
    // Qt::WindowMaximizeButtonHint 是默认包含的

    QLabel *welcomeLabel = new QLabel(tr("欢迎进入主程序"), this);
    welcomeLabel->setAlignment(Qt::AlignCenter);
    setCentralWidget(welcomeLabel);
}

MainWindow::~MainWindow() {}

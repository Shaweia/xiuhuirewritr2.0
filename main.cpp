#include "mainwindow.h"
#include "loginwindow.h"
#include <QApplication>
#include <QTranslator>
#include <QLocale>

int main(int argc, char *argv[])
{

    QApplication a(argc, argv);

    // 国际化设置
    QTranslator translator;
    const QStringList uiLanguages = QLocale::system().uiLanguages();
    for (const QString &locale : uiLanguages) {
        const QString baseName = "xiuhurewrite_" + QLocale(locale).name();
        if (translator.load(":/i18n/" + baseName)) {
            a.installTranslator(&translator);
            break;
        }
    }

    // 先显示登录窗口
    LoginWindow loginWindow;
    MainWindow mainWindow;

    // 连接登录成功信号
    QObject::connect(&loginWindow, &LoginWindow::loginSuccess, [&](){
        mainWindow.show();
    });

    loginWindow.show();

    return a.exec();
}

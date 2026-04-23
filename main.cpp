#include <QApplication>
#include "DesktopClock.h"

int main(int argc, char *argv[])
{
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication a(argc, argv);

    // 防止关闭最后一个窗口导致程序退出（托盘程序必备）
    QApplication::setQuitOnLastWindowClosed(false);

    DesktopClock w;
    w.show();

    return a.exec();
}
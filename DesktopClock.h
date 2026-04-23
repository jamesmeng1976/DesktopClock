#ifndef DESKTOPCLOCK_H
#define DESKTOPCLOCK_H

#include <QWidget>
#include <QLabel>
#include <QTimer>
#include <QDateTime>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QSettings>
#include <QPainter>

#ifdef Q_OS_WIN
#include <winsock2.h>
#include <windows.h>
#include <iphlpapi.h>
#include <netioapi.h>
#endif

class DesktopClock : public QWidget
{
    Q_OBJECT

public:
    DesktopClock(QWidget *parent = nullptr);
    ~DesktopClock();

    void applySettings();
    void loadSettings();
    void saveWindowGeometry();
    // 暴露部分属性给设置界面实现实时预览
    int getWidth() const { return m_windowWidth; }
    void setWidth(int w) { m_windowWidth = w; applySettings(); }

    // 配置数据
    QSettings *settings;

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void enterEvent(QEvent *event) override;
    void moveEvent(QMoveEvent *event) override;

private slots:
    void updateData();
    void showSettings();
    void showAbout();
    void checkDocking();

private:
    void initUI();
    void initTray();
    void updateSystemInfo();
    void updateNetworkSpeed();

    // UI 组件
    QWidget *resWidget;
    QLabel *labelTime, *labelDate;
    QLabel *labelCPU, *labelMem, *labelNetDown, *labelNetUp;

    QSystemTrayIcon *trayIcon;
    QTimer *refreshTimer;
    QTimer *dockTimer;
    QPoint m_dragPosition;


    QString m_fontFamily;
    int m_fontSize;      // 这是基准字号（对应300px宽时的大小）
    QString m_color;
    double m_opacity;
    bool m_stayOnTop;
    bool m_autoStart;     // 新增：自启动状态
    int m_netInterfaceIndex;
    int m_windowWidth;
    bool m_isCollapsed;

    // 贴边隐藏状态
    enum DockSide { None, Left, Right, Top };
    DockSide m_dockSide;
    bool m_isDocked;

    long long lastTotalTick = 0, lastIdleTick = 0;
    long long lastNetRecv = 0, lastNetSend = 0;

    double calculateCPUUsage();
};

#endif
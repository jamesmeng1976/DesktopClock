#include "DesktopClock.h"
#include "SettingsDialog.h"
#include <QPainter>
#include <QStyleOption>
#include <QApplication>
#include <QMessageBox>
#include <QScreen>
#include <QtMath>

DesktopClock::DesktopClock(QWidget *parent) : QWidget(parent)
{
    settings = new QSettings("MyCompany", "DesktopClock", this);
    m_dockSide = None;
    m_isDocked = false;

    loadSettings();
    initUI();
    initTray();

    refreshTimer = new QTimer(this);
    connect(refreshTimer, &QTimer::timeout, this, &DesktopClock::updateData);
    refreshTimer->start(1000);

    dockTimer = new QTimer(this);
    connect(dockTimer, &QTimer::timeout, this, &DesktopClock::checkDocking);
    dockTimer->start(200);

    applySettings();
    updateData();
}

DesktopClock::~DesktopClock() {
    saveWindowGeometry();
}

void DesktopClock::loadSettings() {
    m_fontFamily = settings->value("font", "Microsoft YaHei").toString();
    m_fontSize = settings->value("fontSize", 48).toInt();
    m_color = settings->value("color", "#E0E0E0").toString();
    m_opacity = settings->value("opacity", 0.9).toDouble();
    m_stayOnTop = settings->value("stayOnTop", true).toBool();
    m_autoStart = settings->value("autoStart", false).toBool(); // 加载自启动配置
    m_netInterfaceIndex = settings->value("netIndex", -1).toInt();
    m_windowWidth = settings->value("windowWidth", 300).toInt();
    m_isCollapsed = settings->value("isCollapsed", false).toBool();

    QPoint savedPos = settings->value("pos", QPoint(200, 200)).toPoint();
    this->move(savedPos);
}

void DesktopClock::saveWindowGeometry() {
    settings->setValue("pos", this->pos());
    settings->setValue("isCollapsed", m_isCollapsed);
    settings->setValue("windowWidth", m_windowWidth);
    settings->setValue("autoStart", m_autoStart);
}

void DesktopClock::applySettings() {
    // 1. 记录当前位置和屏幕信息
    QPoint oldPos = this->pos();
    QRect screen = QGuiApplication::primaryScreen()->geometry();

    // 2. 设置透明度和置顶（防止 setWindowFlags 导致位置丢失）
    setWindowOpacity(m_opacity);
    Qt::WindowFlags flags = Qt::FramelessWindowHint | Qt::Tool;
    if (m_stayOnTop) flags |= Qt::WindowStaysOnTopHint;

    if (this->windowFlags() != flags) {
        this->setWindowFlags(flags);
    }

    // 3. 计算缩放
    double ratio = (double)m_windowWidth / 300.0;
    int baseHeight = m_isCollapsed ? 80 : 180;
    int scaledHeight = qRound(baseHeight * ratio);

    // 执行缩放
    this->setFixedSize(m_windowWidth, scaledHeight);
    resWidget->setVisible(!m_isCollapsed);

    // 4. 修正位置（核心：防止缩放时窗口乱跳）
    if (m_isDocked) {
        // 如果已经贴边隐藏，根据新尺寸重新计算隐藏位置
        int hideStep = 5;
        if (m_dockSide == Left) oldPos.setX(hideStep - m_windowWidth);
        else if (m_dockSide == Right) oldPos.setX(screen.width() - hideStep);
        else if (m_dockSide == Top) oldPos.setY(hideStep - scaledHeight);
    } else {
        // 如果在正常状态下缩放，确保不超出屏幕右侧和底部
        if (oldPos.x() + m_windowWidth > screen.width())
            oldPos.setX(screen.width() - m_windowWidth);
        if (oldPos.y() + scaledHeight > screen.height())
            oldPos.setY(screen.height() - scaledHeight);
    }

    this->move(oldPos);
    this->show();

    // 5. 更新样式
    int timeFs = qRound(m_fontSize * ratio);
    int dateFs = qRound(16 * ratio);
    int infoFs = qRound(12 * ratio);
    int margin = qRound(10 * ratio);

    QString qss = QString(
                      "QWidget { background-color: rgba(45, 65, 68, 220); border-radius: %1px; color: %2; font-family: '%3'; }"
                      "QLabel#Time { font-size: %4px; font-weight: bold; color: white; }"
                      "QLabel#Date { font-size: %5px; }"
                      "QLabel#Info { font-size: %6px; color: %2; font-family: 'Microsoft YaHei'; }"
                      ).arg(qRound(15 * ratio)).arg(m_color).arg(m_fontFamily)
                      .arg(m_isCollapsed ? qRound(timeFs * 0.8) : timeFs).arg(dateFs).arg(infoFs);

    this->setStyleSheet(qss);
    if (this->layout()) this->layout()->setContentsMargins(margin, margin, margin, margin);
}

void DesktopClock::initUI() {
    setAttribute(Qt::WA_TranslucentBackground);
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    labelTime = new QLabel("00:00:00", this);
    labelTime->setObjectName("Time");
    labelTime->setAlignment(Qt::AlignCenter);

    labelDate = new QLabel("2026/04/22 周三", this);
    labelDate->setObjectName("Date");
    labelDate->setAlignment(Qt::AlignCenter);

    mainLayout->addWidget(labelTime);
    mainLayout->addWidget(labelDate);

    resWidget = new QWidget(this);
    resWidget->setStyleSheet("background: transparent;");
    QVBoxLayout *resLayout = new QVBoxLayout(resWidget);
    resLayout->setContentsMargins(0, 5, 0, 0);

    QHBoxLayout *cpuMemLayout = new QHBoxLayout();
    labelCPU = new QLabel("CPU: 0%", this);
    labelMem = new QLabel("MEM: 0%", this);
    labelCPU->setObjectName("Info");
    labelMem->setObjectName("Info");
    cpuMemLayout->addWidget(labelCPU);
    cpuMemLayout->addWidget(labelMem);

    QHBoxLayout *netLayout = new QHBoxLayout();
    labelNetDown = new QLabel("↓ 0B/s", this);
    labelNetUp = new QLabel("↑ 0B/s", this);
    labelNetDown->setObjectName("Info");
    labelNetUp->setObjectName("Info");
    netLayout->addWidget(labelNetDown);
    netLayout->addWidget(labelNetUp);

    resLayout->addLayout(cpuMemLayout);
    resLayout->addLayout(netLayout);
    mainLayout->addWidget(resWidget);
}

void DesktopClock::mouseDoubleClickEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        m_isCollapsed = !m_isCollapsed;
        applySettings();
    }
}

void DesktopClock::moveEvent(QMoveEvent *event) {
    if (!m_isDocked) {
        QPoint p = event->pos();
        QRect screen = QGuiApplication::primaryScreen()->geometry();
        // 判定贴边范围
        if (p.x() <= 5) m_dockSide = Left;
        else if (p.x() >= screen.width() - this->width() - 5) m_dockSide = Right;
        else if (p.y() <= 5) m_dockSide = Top;
        else m_dockSide = None;
    }
}

void DesktopClock::enterEvent(QEvent *event) {
    if (m_isDocked && m_dockSide != None) {
        m_isDocked = false;
        QRect screen = QGuiApplication::primaryScreen()->geometry();
        if (m_dockSide == Left) move(0, y());
        else if (m_dockSide == Right) move(screen.width() - width(), y());
        else if (m_dockSide == Top) move(x(), 0);
    }
    QWidget::enterEvent(event);
}

void DesktopClock::leaveEvent(QEvent *event) {
    if (m_dockSide != None) m_isDocked = true;
    QWidget::leaveEvent(event);
}

void DesktopClock::checkDocking() {
    if (!m_isDocked || m_dockSide == None) return;
    if (this->rect().contains(mapFromGlobal(QCursor::pos()))) return;

    QRect screen = QGuiApplication::primaryScreen()->geometry();
    int hideStep = 5;
    if (m_dockSide == Left) move(hideStep - width(), y());
    else if (m_dockSide == Right) move(screen.width() - hideStep, y());
    else if (m_dockSide == Top) move(x(), hideStep - height());
}

void DesktopClock::initTray() {
    trayIcon = new QSystemTrayIcon(this);
    QPixmap pixmap(32, 32); pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setBrush(QColor(0, 150, 136)); painter.setPen(Qt::white);
    painter.drawEllipse(4, 4, 24, 24);
    painter.drawText(pixmap.rect(), Qt::AlignCenter, "C");
    trayIcon->setIcon(QIcon(pixmap));

    QMenu *menu = new QMenu(this);
    menu->addAction("设置", this, &DesktopClock::showSettings);
    menu->addAction("关于", this, &DesktopClock::showAbout);
    menu->addSeparator();
    menu->addAction("退出", qApp, &QApplication::quit);
    trayIcon->setContextMenu(menu);
    trayIcon->show();

    connect(trayIcon, &QSystemTrayIcon::activated, [this](QSystemTrayIcon::ActivationReason reason){
        if(reason == QSystemTrayIcon::Trigger) { this->show(); this->raise(); this->activateWindow(); }
    });
}

void DesktopClock::updateData() {
    QDateTime now = QDateTime::currentDateTime();
    labelTime->setText(now.toString("HH:mm:ss"));
    labelDate->setText(now.toString("yyyy/MM/dd ddd"));
    if (!m_isCollapsed && !m_isDocked) updateSystemInfo();
}

void DesktopClock::showSettings() { SettingsDialog dlg(this, this); dlg.exec(); }

void DesktopClock::showAbout() {
    QMessageBox::about(this, "关于 DesktopClock", "<h3>桌面时钟 V5.1</h3><p>修复了缩放时位置偏移和贴边丢失的Bug。</p>");
}

void DesktopClock::updateSystemInfo() {
#ifdef Q_OS_WIN
    MEMORYSTATUSEX memStat; memStat.dwLength = sizeof(memStat);
    if (GlobalMemoryStatusEx(&memStat)) labelMem->setText(QString("MEM: %1%").arg(memStat.dwMemoryLoad));
    labelCPU->setText(QString("CPU: %1%").arg(calculateCPUUsage(), 0, 'f', 1));
    updateNetworkSpeed();
#endif
}

double DesktopClock::calculateCPUUsage() {
#ifdef Q_OS_WIN
    FILETIME idleTime, kernelTime, userTime;
    if (!GetSystemTimes(&idleTime, &kernelTime, &userTime)) return 0;
    auto FT2Q = [](FILETIME ft) { return (((unsigned long long)ft.dwHighDateTime) << 32) | ft.dwLowDateTime; };
    long long idle = FT2Q(idleTime), kernel = FT2Q(kernelTime), user = FT2Q(userTime);
    long long total = kernel + user;
    double percent = 0;
    if (lastTotalTick > 0) {
        long long tDelta = total - lastTotalTick, iDelta = idle - lastIdleTick;
        if (tDelta > 0) percent = (double)(tDelta - iDelta) * 100.0 / tDelta;
    }
    lastTotalTick = total; lastIdleTick = idle;
    return percent < 0 ? 0 : (percent > 100 ? 100 : percent);
#else
    return 0;
#endif
}

void DesktopClock::updateNetworkSpeed() {
#ifdef Q_OS_WIN
    DWORD dwSize = 0;
    if (GetIfTable(NULL, &dwSize, FALSE) == ERROR_INSUFFICIENT_BUFFER) {
        MIB_IFTABLE *pIfTable = (MIB_IFTABLE *)malloc(dwSize);
        if (GetIfTable(pIfTable, &dwSize, FALSE) == NO_ERROR) {
            long long curRecv = 0, curSend = 0;
            for (DWORD i = 0; i < pIfTable->dwNumEntries; i++) {
                if (m_netInterfaceIndex != -1) {
                    if ((int)pIfTable->table[i].dwIndex == m_netInterfaceIndex) {
                        curRecv = pIfTable->table[i].dwInOctets; curSend = pIfTable->table[i].dwOutOctets; break;
                    }
                } else {
                    if (pIfTable->table[i].dwType != 24 && pIfTable->table[i].dwOperStatus == 1) {
                        curRecv += pIfTable->table[i].dwInOctets; curSend += pIfTable->table[i].dwOutOctets;
                    }
                }
            }
            if (lastNetRecv > 0) {
                auto fmt = [](double s) { return s > 1024 ? QString("%1MB/s").arg(s/1024.0, 0, 'f', 1) : QString("%1KB/s").arg(s, 0, 'f', 1); };
                labelNetDown->setText("↓ " + fmt((curRecv - lastNetRecv)/1024.0));
                labelNetUp->setText("↑ " + fmt((curSend - lastNetSend)/1024.0));
            }
            lastNetRecv = curRecv; lastNetSend = curSend;
        }
        free(pIfTable);
    }
#endif
}

void DesktopClock::mousePressEvent(QMouseEvent *event) { m_dragPosition = event->globalPos() - frameGeometry().topLeft(); }
void DesktopClock::mouseMoveEvent(QMouseEvent *event) { if (event->buttons() & Qt::LeftButton) move(event->globalPos() - m_dragPosition); }
void DesktopClock::paintEvent(QPaintEvent *) { QStyleOption opt; opt.init(this); QPainter p(this); style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this); }
#include "SettingsDialog.h"
#include "DesktopClock.h"
#include <QFormLayout>
#include <QColorDialog>
#include <QFontDialog>
#include <QSettings>
#include <QCoreApplication>
#include <QDir>

SettingsDialog::SettingsDialog(DesktopClock *mainClock, QWidget *parent)
    : QDialog(parent), m_mainClock(mainClock)
{
    setWindowTitle("详细设置");
    setFixedSize(400, 250);
    QFormLayout *layout = new QFormLayout(this);

    QSettings s("MyCompany", "DesktopClock");

    // 1. 网卡选择
    comboNet = new QComboBox(this);
    comboNet->addItem("全部活跃网卡", -1);
#ifdef Q_OS_WIN
    ULONG outBufLen = 15000;
    PIP_ADAPTER_ADDRESSES pAddresses = (IP_ADAPTER_ADDRESSES *) malloc(outBufLen);
    if (GetAdaptersAddresses(AF_UNSPEC, GAA_FLAG_SKIP_ANYCAST, NULL, pAddresses, &outBufLen) == NO_ERROR) {
        for (PIP_ADAPTER_ADDRESSES pCurr = pAddresses; pCurr != NULL; pCurr = pCurr->Next) {
            if (pCurr->OperStatus == IfOperStatusUp && (pCurr->IfType == 6 || pCurr->IfType == 71)) {
                QString desc = QString::fromWCharArray(pCurr->Description);
                QString friendlyName = QString::fromWCharArray(pCurr->FriendlyName);
                if (!desc.contains("Filter") && !desc.contains("VMware")){
                    // comboNet->addItem(QString::fromWCharArray(pCurr->FriendlyName), (int)pCurr->IfIndex);
                    // 【修改这里】：将 FriendlyName 和 Description 组合起来显示
                    // 效果例如：WLAN (Intel(R) Wi-Fi 6 AX201)
                    QString displayName = QString("%1 (%2)").arg(friendlyName).arg(desc);
                // 如果你觉得还是太长，可以只截取 Description 的前一部分
                // QString displayName = QString("%1 (%2)").arg(friendlyName).arg(desc.left(20) + "...");
                comboNet->addItem(displayName, (int)pCurr->IfIndex);
                }
            }
        }
    }
    free(pAddresses);
#endif
    comboNet->setCurrentIndex(comboNet->findData(s.value("netIndex", -1).toInt()));

    // 2. 窗口宽度滑动条
    QHBoxLayout *widthLayout = new QHBoxLayout();
    sliderWidth = new QSlider(Qt::Horizontal, this);
    sliderWidth->setRange(200, 600); // 最小200px，最大600px
    // sliderWidth->setValue(s.value("windowWidth", 300).toInt());
    sliderWidth->setValue(m_mainClock->getWidth()); // 获取实时宽度
    labelWidthVal = new QLabel(QString("%1 px").arg(sliderWidth->value()), this);
    widthLayout->addWidget(sliderWidth);
    widthLayout->addWidget(labelWidthVal);
    connect(sliderWidth, &QSlider::valueChanged, this, &SettingsDialog::onWidthChanged);

    // 3. 不透明度
    sliderOpacity = new QSlider(Qt::Horizontal, this);
    sliderOpacity->setRange(20, 100);
    sliderOpacity->setValue(s.value("opacity", 0.9).toDouble() * 100);

    QPushButton *btnColor = new QPushButton("选择界面颜色", this);
    connect(btnColor, &QPushButton::clicked, this, &SettingsDialog::onColorPick);
    QPushButton *btnFont = new QPushButton("选择时钟字体", this);
    connect(btnFont, &QPushButton::clicked, this, &SettingsDialog::onFontPick);

    checkTop = new QCheckBox("窗口始终置顶", this);
    checkTop->setChecked(s.value("stayOnTop", true).toBool());

    checkAutoStart = new QCheckBox("随系统启动", this);
    checkAutoStart->setChecked(s.value("autoStart", false).toBool());

    layout->addRow("网络接口:", comboNet);
    layout->addRow("窗体宽度:", widthLayout);
    layout->addRow("透明度:", sliderOpacity);
    layout->addRow("配色方案:", btnColor);
    layout->addRow("字体设置:", btnFont);
    layout->addRow(checkTop);
    layout->addRow(checkAutoStart);

    QPushButton *btnSave = new QPushButton("保存并应用", this);
    btnSave->setFixedHeight(40);
    btnSave->setStyleSheet("background-color: #009688; color: white; font-weight: bold;");
    connect(btnSave, &QPushButton::clicked, this, &SettingsDialog::onSave);
    layout->addRow(btnSave);

    currentFont = s.value("font", "Microsoft YaHei").toString();
    currentColor = s.value("color", "#E0E0E0").toString();
}

void SettingsDialog::onWidthChanged(int val) {
    labelWidthVal->setText(QString("%1 px").arg(val));
    // // 如果想实时看到缩放效果，可以开启下面这一行，但可能会有轻微闪烁
    // m_mainClock->settings->setValue("windowWidth", val);
    // m_mainClock->loadSettings();
    // m_mainClock->applySettings();
    // 实时更新主窗体宽度
    m_mainClock->setWidth(val);
}

void SettingsDialog::onColorPick() {
    QColor color = QColorDialog::getColor(QColor(currentColor), this);
    if (color.isValid()) currentColor = color.name();
    // 实时应用预览
    m_mainClock->applySettings();
}

void SettingsDialog::onFontPick() {
    bool ok; QFont font = QFontDialog::getFont(&ok, QFont(currentFont), this);
    if (ok) currentFont = font.family();
    // 实时应用预览
    m_mainClock->applySettings();
}

// 核心自启动逻辑：操作注册表
void SettingsDialog::updateAutoStartRegistry(bool active) {
#ifdef Q_OS_WIN
    // 注册表路径：HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run
    QSettings bootSettings("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run", QSettings::NativeFormat);

    QString appName = "DesktopClockWidget"; // 注册表键名
    QString appPath = QDir::toNativeSeparators(QCoreApplication::applicationFilePath());

    if (active) {
        bootSettings.setValue(appName, "\"" + appPath + "\"");
    } else {
        bootSettings.remove(appName);
    }
#endif
}

void SettingsDialog::onSave() {
    QSettings s("MyCompany", "DesktopClock");
    s.setValue("netIndex", comboNet->currentData().toInt());
    s.setValue("windowWidth", sliderWidth->value());
    s.setValue("opacity", sliderOpacity->value() / 100.0);
    s.setValue("stayOnTop", checkTop->isChecked());
    s.setValue("autoStart", checkAutoStart->isChecked());
    s.setValue("font", currentFont);
    s.setValue("color", currentColor);

    m_mainClock->loadSettings();
    m_mainClock->applySettings();
    accept();
}
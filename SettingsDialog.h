#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>
#include <QComboBox>
#include <QPushButton>
#include <QSlider>
#include <QCheckBox>
#include <QLabel>

class DesktopClock;

class SettingsDialog : public QDialog
{
    Q_OBJECT
public:
    SettingsDialog(DesktopClock *mainClock, QWidget *parent = nullptr);

private slots:
    void onColorPick();
    void onFontPick();
    void onSave();
    void onWidthChanged(int val); // 响应滑动条变化

private:
    DesktopClock *m_mainClock;
    QComboBox *comboNet;
    QSlider *sliderOpacity;
    QSlider *sliderWidth; // 替换为滑动条
    QLabel *labelWidthVal; // 显示当前宽度值
    QCheckBox *checkTop;
    QCheckBox *checkAutoStart; // 新增：自启动复选框

    QString currentFont;
    QString currentColor;

    void updateAutoStartRegistry(bool active); // 更新注册表逻辑
};

#endif
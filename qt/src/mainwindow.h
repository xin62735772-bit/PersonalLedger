#pragma once

#include <QMainWindow>
#include <QString>

class DashboardPage;
class RecordPage;
class StatisticPage;
class SettingsPage;

class QStackedWidget;
class QLabel;
class QDateEdit;
class QButtonGroup;
class QComboBox;
class QPushButton;
class QDate;

// ============================================================
// 主窗口：侧边栏导航 + 顶栏（月份切换 / 语言 / 主题 / 快速记账）+ 页面栈
// ============================================================
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void switchPage(int index);
    void shiftMonth(int delta);
    void onMonthChanged(const QDate &d);
    void onQuickAdd();
    void refreshAll();
    void setLanguage(const QString &code);
    void setTheme(const QString &mode);

private:
    void buildUi();
    void rebuildUi();

    QString m_ym;
    int m_pageIndex = 0;

    QStackedWidget *m_stack = nullptr;
    QLabel *m_title = nullptr;
    QLabel *m_hint = nullptr;
    QDateEdit *m_month = nullptr;
    QButtonGroup *m_navGroup = nullptr;
    QComboBox *m_langCombo = nullptr;
    QPushButton *m_themeBtn = nullptr;

    DashboardPage *m_dashboard = nullptr;
    RecordPage *m_record = nullptr;
    StatisticPage *m_statistic = nullptr;
    SettingsPage *m_settings = nullptr;
};

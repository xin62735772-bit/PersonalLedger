#pragma once

#include <QWidget>
#include <QDialog>
#include "models.h"

class QComboBox;
class QLineEdit;
class QLabel;
class QDateEdit;
class QDoubleSpinBox;
class QPushButton;
class QTableWidget;
class QProgressBar;
class QGridLayout;
class QVBoxLayout;

class StatCard;
class DonutChart;
class BarChart;
class LineChart;
class LegendList;

// ============================================================
// 新增 / 编辑记录对话框
// ============================================================
class RecordDialog : public QDialog
{
    Q_OBJECT
public:
    explicit RecordDialog(QWidget *parent = nullptr);
    void setRecord(const Record &r);   // 进入编辑模式
    Record record() const;             // 收集表单结果

private slots:
    void setTypeExpense();
    void setTypeIncome();
    void onSave();

private:
    void reloadCategories(const QString &keep = QString());

    bool m_edit = false;
    int m_id = 0;
    QString m_type = "expense";

    QPushButton *m_btnExpense;
    QPushButton *m_btnIncome;
    QDoubleSpinBox *m_amount;
    QDateEdit *m_date;
    QComboBox *m_category;
    QLineEdit *m_note;
};

// ============================================================
// 首页
// ============================================================
class DashboardPage : public QWidget
{
    Q_OBJECT
public:
    explicit DashboardPage(QWidget *parent = nullptr);
    void refresh(const QString &ym);

private:
    StatCard *m_income;
    StatCard *m_expense;
    StatCard *m_balance;

    DonutChart *m_donut;
    LegendList *m_legend;
    QLabel *m_donutMonth;

    QLabel *m_budgetUsed;
    QLabel *m_budgetTotal;
    QLabel *m_budgetNote;
    QProgressBar *m_budgetBar;

    QVBoxLayout *m_recentLayout;
};

// ============================================================
// 记账明细
// ============================================================
class RecordPage : public QWidget
{
    Q_OBJECT
public:
    explicit RecordPage(QWidget *parent = nullptr);
    void refresh();

private slots:
    void onTypeChanged();
    void resetFilters();
    void addRecord();
    void editRecord(int id);
    void deleteRecord(int id);

private:
    void reloadMonths();
    void reloadCategories();
    QWidget *makeRowActions(int id);

    QComboBox *m_month;
    QComboBox *m_type;
    QComboBox *m_category;
    QLineEdit *m_search;
    QComboBox *m_sort;
    QTableWidget *m_table;
};

// ============================================================
// 统计分析
// ============================================================
class StatisticPage : public QWidget
{
    Q_OBJECT
public:
    explicit StatisticPage(QWidget *parent = nullptr);
    void refresh(const QString &ym);

private:
    BarChart *m_bar;
    QLabel *m_barMonth;

    DonutChart *m_donut;
    LegendList *m_donutLegend;
    QLabel *m_donutMonth;

    LineChart *m_line;
    QLabel *m_lineMonth;

    QTableWidget *m_catTable;
};

// ============================================================
// 设置
// ============================================================
class SettingsPage : public QWidget
{
    Q_OBJECT
public:
    explicit SettingsPage(QWidget *parent = nullptr);
    void refresh(const QString &ym);

signals:
    void languageChanged(const QString &code);
    void themeChanged(const QString &mode);

private slots:
    void addCategory();
    void removeCategory(const Category &c);
    void saveBudget();
    void exportCsv();
    void backupJson();
    void restoreJson();
    void clearAll();

private:
    QWidget *makeChip(const Category &c);

    QGridLayout *m_expGrid;
    QGridLayout *m_incGrid;
    QComboBox *m_newType;
    QComboBox *m_newIcon;
    QLineEdit *m_newName;
    QDoubleSpinBox *m_budget;
    QComboBox *m_langCombo;
    QComboBox *m_themeCombo;
    QString m_ym;
};

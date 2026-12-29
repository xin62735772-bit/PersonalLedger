#pragma once

#include <QString>
#include <QStringList>
#include <QVector>
#include <QPair>

// ============================================================
// 数据结构定义（对应报告第 7 章）
// ============================================================

struct Record
{
    int id = 0;
    QString type = "expense";   // income / expense
    double amount = 0.0;
    QString category;
    QString date;               // yyyy-MM-dd
    QString note;
    QString createdAt;
};

struct Category
{
    int id = 0;
    QString name;
    QString type;               // income / expense
    QString icon = "other";     // 分类图标 id
};

struct MonthlyStat
{
    QString ym;                 // yyyy-MM
    double income = 0.0;
    double expense = 0.0;
};

// 金额格式化：1234.5 -> "¥1,234.50"
QString formatMoney(double v);

// ============================================================
// 业务逻辑层：账单调 DAO
// ============================================================
namespace RecordDao
{
    // 多条件筛选 + 排序
    QVector<Record> filter(const QString &month, const QString &type,
                           const QString &category, const QString &keyword,
                           const QString &sort);

    bool add(Record &r);
    bool update(const Record &r);
    bool remove(int id);

    double incomeOfMonth(const QString &ym);
    double expenseOfMonth(const QString &ym);
    int countInMonth(const QString &ym, const QString &type);

    // 分类汇总：按金额降序返回「分类, 金额」列表
    QVector<QPair<QString, double>> expenseByCategory(const QString &ym);
    QVector<QPair<QString, double>> incomeByCategory(const QString &ym);

    // 某月每日支出，长度为该月天数
    QVector<double> dailyExpense(const QString &ym);

    // 截止 endYm 的前 n 个月收支汇总（用于柱状图）
    QVector<MonthlyStat> monthlySummary(int n, const QString &endYm);

    // 返回全部记录中出现过的月份（去重、降序）
    QStringList distinctMonths();
}

// ============================================================
// 业务逻辑层：分类 DAO
// ============================================================
namespace CategoryDao
{
    QVector<Category> all(const QString &type = QString());
    QStringList names(const QString &type);
    bool add(const QString &name, const QString &type, const QString &icon = "other");
    bool remove(const QString &name, const QString &type);
    bool isUsed(const QString &name, const QString &type);
    QString iconOf(const QString &name);              // 找不到时返回 "other"
    int seedDefaults();  // 首次运行写入默认分类（并补默认图标）
}

// ============================================================
// 业务逻辑层：预算 DAO
// ============================================================
namespace BudgetDao
{
    double get(const QString &ym);                 // 返回该月总预算，无则 0
    bool set(const QString &ym, double amount);    // 新增或覆盖
}

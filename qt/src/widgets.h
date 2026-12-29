#pragma once

#include <QWidget>
#include <QColor>
#include <QString>
#include <QStringList>
#include <QVector>

class QVBoxLayout;

// ============================================================
// 界面层自定义控件（全部用 QPainter 手绘，无需 Qt Charts 模块）
// ============================================================

// 统计卡片：图标 + 标签 + 大数字 + 说明
class StatCard : public QWidget
{
    Q_OBJECT
public:
    enum Kind { Income, Expense, Balance };
    explicit StatCard(Kind kind, QWidget *parent = nullptr);

    void setValue(const QString &value);
    void setSub(const QString &sub);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    Kind m_kind;
    QString m_value;
    QString m_sub;
};

// 环形图切片
struct Slice
{
    QString label;
    double value = 0.0;
    QColor color;
    QString icon;          // 分类图标 id
};

// 环形图（分类占比）
class DonutChart : public QWidget
{
    Q_OBJECT
public:
    explicit DonutChart(QWidget *parent = nullptr);
    void setData(const QVector<Slice> &slices, const QString &center, const QString &centerSub);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QVector<Slice> m_slices;
    QString m_center;
    QString m_centerSub;
};

// 分组柱状图（近 N 个月收入 vs 支出）
class BarChart : public QWidget
{
    Q_OBJECT
public:
    explicit BarChart(QWidget *parent = nullptr);
    void setData(const QStringList &labels,
                 const QVector<double> &income,
                 const QVector<double> &expense);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QStringList m_labels;
    QVector<double> m_income;
    QVector<double> m_expense;
};

// 面积折线图（本月每日支出趋势）
class LineChart : public QWidget
{
    Q_OBJECT
public:
    explicit LineChart(QWidget *parent = nullptr);
    void setData(const QVector<double> &values);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QVector<double> m_values;
};

// 分类图例（带分类图标）：用于首页占比、统计分析
class LegendList : public QWidget
{
public:
    explicit LegendList(QWidget *parent = nullptr);
    void setData(const QVector<Slice> &slices, double total, const QString &emptyText);

private:
    QVBoxLayout *m_layout;
};

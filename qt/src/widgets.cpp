#include "widgets.h"
#include "extras.h"

#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QFont>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLayoutItem>
#include <cmath>

// ============================================================
// 分类图标绘制（24x24 坐标系，内联矢量，无需外部图片）
// ============================================================
static void paintIcon(QPainter &p, const QString &id)
{
    if (id == "food") {
        p.drawLine(QPointF(4, 13), QPointF(20, 13));
        p.drawArc(QRectF(4, 6, 16, 14), 180 * 16, 180 * 16);
        p.drawLine(QPointF(9, 3), QPointF(9, 7));
        p.drawLine(QPointF(15, 3), QPointF(15, 7));
    } else if (id == "transport") {
        p.drawRoundedRect(QRectF(3, 11, 18, 6), 2, 2);
        QPainterPath roof;
        roof.moveTo(6, 11);
        roof.lineTo(9, 6);
        roof.lineTo(15, 6);
        roof.lineTo(18, 11);
        p.drawPath(roof);
        p.drawEllipse(QPointF(7.5, 17), 2, 2);
        p.drawEllipse(QPointF(16.5, 17), 2, 2);
    } else if (id == "shopping") {
        p.drawRoundedRect(QRectF(5, 8, 14, 12), 2, 2);
        p.drawArc(QRectF(8, 3, 8, 9), 0, 180 * 16);
    } else if (id == "study") {
        p.drawRoundedRect(QRectF(4, 4, 16, 16), 2, 2);
        p.drawLine(QPointF(12, 4), QPointF(12, 20));
    } else if (id == "entertainment") {
        p.drawRoundedRect(QRectF(3, 6, 18, 12), 2, 2);
        QPainterPath tri;
        tri.moveTo(10, 9);
        tri.lineTo(15, 12);
        tri.lineTo(10, 15);
        tri.closeSubpath();
        p.drawPath(tri);
    } else if (id == "medical") {
        p.drawRoundedRect(QRectF(3, 3, 18, 18), 4, 4);
        p.drawLine(QPointF(12, 7), QPointF(12, 17));
        p.drawLine(QPointF(7, 12), QPointF(17, 12));
    } else if (id == "salary") {
        p.drawRoundedRect(QRectF(2, 6, 20, 12), 2, 2);
        p.drawEllipse(QPointF(12, 12), 2.5, 2.5);
        p.drawLine(QPointF(6, 12), QPointF(6.01, 12));
        p.drawLine(QPointF(18, 12), QPointF(18.01, 12));
    } else if (id == "home") {
        QPainterPath house;
        house.moveTo(4, 11);
        house.lineTo(12, 3);
        house.lineTo(20, 11);
        p.drawPath(house);
        p.drawRoundedRect(QRectF(6, 11, 12, 9), 1, 1);
    } else if (id == "coins") {
        p.drawEllipse(QPointF(9, 9), 6, 6);
        p.drawEllipse(QPointF(14, 14), 5, 5);
    } else { // other
        QPainterPath folder;
        folder.moveTo(3, 6);
        folder.lineTo(9, 6);
        folder.lineTo(11, 8);
        folder.lineTo(21, 8);
        folder.lineTo(21, 19);
        folder.lineTo(3, 19);
        folder.closeSubpath();
        p.drawPath(folder);
    }
}

QPixmap IconPainter::pixmap(const QString &id, const QColor &color, int size)
{
    QPixmap pm(size, size);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(size / 24.0, size / 24.0);
    p.setPen(QPen(color, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    paintIcon(p, id.isEmpty() ? QString::fromUtf8("other") : id);
    return pm;
}

QIcon IconPainter::icon(const QString &id, const QColor &color, int size)
{
    return QIcon(pixmap(id, color, size));
}

QStringList IconPainter::allIds()
{
    return QStringList{
        "food", "transport", "shopping", "study", "entertainment",
        "medical", "salary", "home", "coins", "other"
    };
}

// ------------------------------------------------------------
// StatCard
// ------------------------------------------------------------
StatCard::StatCard(Kind kind, QWidget *parent)
    : QWidget(parent), m_kind(kind)
{
    setMinimumHeight(120);
}

void StatCard::setValue(const QString &value) { m_value = value; update(); }
void StatCard::setSub(const QString &sub)     { m_sub = sub;     update(); }

void StatCard::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    QRectF r = QRectF(rect()).adjusted(1, 1, -1, -1);
    p.setPen(QPen(Theme::border(), 1));
    p.setBrush(Theme::surface());
    p.drawRoundedRect(r, 16, 16);

    QColor accent;
    QString label, icon;
    switch (m_kind) {
    case Income:  accent = Theme::income();  label = I18n::t(QString::fromUtf8("stat.income"));  icon = QString::fromUtf8("↓"); break;
    case Expense: accent = Theme::expense(); label = I18n::t(QString::fromUtf8("stat.expense")); icon = QString::fromUtf8("↑"); break;
    default:      accent = Theme::accentText(); label = I18n::t(QString::fromUtf8("stat.balance")); icon = QString::fromUtf8("＝"); break;
    }

    // 图标圆角方块
    QRectF ic(22, 22, 32, 32);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(accent.red(), accent.green(), accent.blue(), 36));
    p.drawRoundedRect(ic, 9, 9);
    p.setPen(accent);
    QFont fi = font(); fi.setPointSize(15); p.setFont(fi);
    p.drawText(ic, Qt::AlignCenter, icon);

    // 标签
    p.setPen(Theme::muted());
    QFont fl = font(); fl.setPointSize(9); p.setFont(fl);
    p.drawText(QRectF(62, 24, width() - 78, 16), Qt::AlignLeft | Qt::AlignVCenter, label);

    // 大数字
    p.setPen(accent);
    QFont fv = font(); fv.setPointSize(19); fv.setBold(true); p.setFont(fv);
    p.drawText(QRectF(22, 52, width() - 44, 32), Qt::AlignLeft | Qt::AlignVCenter, m_value);

    // 说明
    p.setPen(Theme::faint());
    QFont fs = font(); fs.setPointSize(8); p.setFont(fs);
    p.drawText(QRectF(22, 84, width() - 44, 16), Qt::AlignLeft | Qt::AlignVCenter, m_sub);
}

// ------------------------------------------------------------
// DonutChart
// ------------------------------------------------------------
DonutChart::DonutChart(QWidget *parent) : QWidget(parent)
{
    setMinimumSize(170, 170);
}

void DonutChart::setData(const QVector<Slice> &slices, const QString &center, const QString &centerSub)
{
    m_slices = slices;
    m_center = center;
    m_centerSub = centerSub;
    update();
}

void DonutChart::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    double total = 0.0;
    for (const Slice &s : m_slices) total += s.value;

    int side = qMin(width(), height());
    QRectF area((width() - side) / 2.0 + 8, (height() - side) / 2.0 + 8,
                side - 16, side - 16);
    const double thickness = 24.0;
    QRectF ring = area.adjusted(thickness / 2, thickness / 2,
                                -thickness / 2, -thickness / 2);

    if (total <= 0.0) {
        p.setPen(QPen(Theme::border(), thickness));
        p.drawArc(ring, 0, 360 * 16);
    } else {
        int start = 90 * 16;  // 从 12 点方向开始，顺时针
        for (int i = 0; i < m_slices.size(); ++i) {
            const Slice &s = m_slices[i];
            int span = -int(s.value / total * 360.0 * 16.0);
            p.setPen(QPen(s.color, thickness));
            p.drawArc(ring, start, span);
            start += span;
        }
    }

    // 中心文字
    QFont fv = font(); fv.setPointSize(15); fv.setBold(true); p.setFont(fv);
    p.setPen(Theme::text());
    p.drawText(QRectF(area.left(), area.center().y() - 22, area.width(), 22),
               Qt::AlignHCenter | Qt::AlignVCenter, m_center);

    QFont fs = font(); fs.setPointSize(8); p.setFont(fs);
    p.setPen(Theme::muted());
    p.drawText(QRectF(area.left(), area.center().y() + 2, area.width(), 16),
               Qt::AlignHCenter | Qt::AlignVCenter, m_centerSub);
}

// ------------------------------------------------------------
// BarChart
// ------------------------------------------------------------
BarChart::BarChart(QWidget *parent) : QWidget(parent)
{
    setMinimumHeight(220);
}

void BarChart::setData(const QStringList &labels,
                       const QVector<double> &income,
                       const QVector<double> &expense)
{
    m_labels = labels;
    m_income = income;
    m_expense = expense;
    update();
}

void BarChart::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const int padL = 10, padB = 30, padT = 16, padR = 8;
    double plotW = width() - padL - padR;
    double plotH = height() - padT - padB;

    double maxV = 1.0;
    for (double v : m_income) maxV = qMax(maxV, v);
    for (double v : m_expense) maxV = qMax(maxV, v);
    maxV *= 1.15;

    // 网格与 Y 轴刻度
    QFont f = font(); f.setPointSize(8); p.setFont(f);
    for (int i = 0; i <= 4; ++i) {
        double y = padT + plotH - plotH * i / 4.0;
        p.setPen(QPen(Theme::grid(), 1));
        p.drawLine(QPointF(padL, y), QPointF(width() - padR, y));
        double v = maxV * i / 4.0;
        p.setPen(Theme::faint());
        p.drawText(QRectF(0, y - 8, padL - 3, 16), Qt::AlignRight | Qt::AlignVCenter,
                   v >= 1000 ? QString::number(v / 1000.0, 'f', 1) + "k" : QString::number(int(v)));
    }

    int n = m_labels.size();
    if (n == 0) return;
    double groupW = plotW / n;
    double bw = qMin(16.0, groupW / 3.4);

    for (int i = 0; i < n; ++i) {
        double cx = padL + groupW * i + groupW / 2.0;
        double ih = m_income[i] / maxV * plotH;
        double eh = m_expense[i] / maxV * plotH;

        QPainterPath pi;
        pi.addRoundedRect(QRectF(cx - bw - 2, padT + plotH - ih, bw, ih), 3, 3);
        p.fillPath(pi, Theme::income());
        QPainterPath pe;
        pe.addRoundedRect(QRectF(cx + 2, padT + plotH - eh, bw, eh), 3, 3);
        p.fillPath(pe, Theme::expense());

        p.setPen(Theme::faint());
        p.drawText(QRectF(cx - groupW / 2, height() - padB + 6, groupW, 16),
                   Qt::AlignHCenter | Qt::AlignTop, m_labels[i]);
    }

    // 图例
    f.setPointSize(8); p.setFont(f);
    p.setPen(Qt::NoPen);
    p.setBrush(Theme::income());   p.drawRect(QRectF(width() - padR - 120, 4, 10, 10));
    p.setPen(Theme::muted());      p.drawText(QRectF(width() - padR - 106, 2, 60, 14), Qt::AlignVCenter, I18n::t(QString::fromUtf8("common.income")));
    p.setBrush(Theme::expense());  p.drawRect(QRectF(width() - padR - 62, 4, 10, 10));
    p.setPen(Theme::muted());      p.drawText(QRectF(width() - padR - 48, 2, 60, 14), Qt::AlignVCenter, I18n::t(QString::fromUtf8("common.expense")));
}

// ------------------------------------------------------------
// LineChart
// ------------------------------------------------------------
LineChart::LineChart(QWidget *parent) : QWidget(parent)
{
    setMinimumHeight(180);
}

void LineChart::setData(const QVector<double> &values)
{
    m_values = values;
    update();
}

void LineChart::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const int padL = 40, padB = 24, padT = 14, padR = 10;
    double plotW = width() - padL - padR;
    double plotH = height() - padT - padB;

    double maxV = 1.0;
    for (double v : m_values) maxV = qMax(maxV, v);
    maxV *= 1.2;

    // 网格与 Y 轴
    QFont f = font(); f.setPointSize(8); p.setFont(f);
    for (int i = 0; i <= 4; ++i) {
        double y = padT + plotH - plotH * i / 4.0;
        p.setPen(QPen(Theme::grid(), 1));
        p.drawLine(QPointF(padL, y), QPointF(width() - padR, y));
        double v = maxV * i / 4.0;
        p.setPen(Theme::faint());
        p.drawText(QRectF(0, y - 8, padL - 4, 16), Qt::AlignRight | Qt::AlignVCenter,
                   v >= 1000 ? QString::number(v / 1000.0, 'f', 1) + "k" : QString::number(int(v)));
    }

    int n = m_values.size();
    if (n == 0) return;

    auto xOf = [&](int i) {
        return padL + plotW * (n == 1 ? 0 : double(i) / (n - 1));
    };
    auto yOf = [&](double v) {
        return padT + plotH - v / maxV * plotH;
    };

    // 面积
    QPainterPath area;
    area.moveTo(xOf(0), padT + plotH);
    for (int i = 0; i < n; ++i) area.lineTo(xOf(i), yOf(m_values[i]));
    area.lineTo(xOf(n - 1), padT + plotH);
    area.closeSubpath();
    QLinearGradient g(0, padT, 0, padT + plotH);
    QColor c0 = Theme::accent(); c0.setAlpha(70);
    QColor c1 = Theme::accent(); c1.setAlpha(0);
    g.setColorAt(0, c0);
    g.setColorAt(1, c1);
    p.fillPath(area, g);

    // 折线
    QPainterPath line;
    line.moveTo(xOf(0), yOf(m_values[0]));
    for (int i = 1; i < n; ++i) line.lineTo(xOf(i), yOf(m_values[i]));
    p.setPen(QPen(Theme::accent(), 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    p.drawPath(line);

    // X 轴刻度（每约 7 天一个）
    int step = qMax(1, n / 7);
    for (int i = 0; i < n; i += step) {
        p.setPen(Theme::faint());
        p.drawText(QRectF(xOf(i) - 20, height() - padB + 6, 40, 16),
                   Qt::AlignHCenter | Qt::AlignTop, QString::number(i + 1));
    }
}

// ------------------------------------------------------------
// LegendList（带分类图标的图例）
// ------------------------------------------------------------
LegendList::LegendList(QWidget *parent) : QWidget(parent)
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(4);
    m_layout->setAlignment(Qt::AlignTop);
}

void LegendList::setData(const QVector<Slice> &slices, double total, const QString &emptyText)
{
    while (QLayoutItem *item = m_layout->takeAt(0)) {
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    if (total <= 0.0) {
        auto *e = new QLabel(emptyText);
        e->setObjectName("Muted");
        m_layout->addWidget(e);
        return;
    }

    for (const Slice &s : slices) {
        auto *row = new QWidget;
        auto *h = new QHBoxLayout(row);
        h->setContentsMargins(0, 2, 0, 2);
        h->setSpacing(8);

        auto *icon = new QLabel;
        icon->setFixedSize(18, 18);
        icon->setPixmap(IconPainter::pixmap(s.icon, s.color, 18));
        h->addWidget(icon);

        auto *name = new QLabel(I18n::catName(s.label));
        name->setObjectName("Muted");
        h->addWidget(name, 1);

        auto *val = new QLabel(I18n::money(s.value));
        val->setObjectName("Bold");
        h->addWidget(val);

        auto *pct = new QLabel(QString::number(total > 0 ? s.value / total * 100.0 : 0.0, 'f', 1) + "%");
        pct->setObjectName("Muted");
        pct->setFixedWidth(46);
        pct->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        h->addWidget(pct);

        m_layout->addWidget(row);
    }
}

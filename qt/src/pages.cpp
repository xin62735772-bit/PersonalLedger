#include "pages.h"
#include "widgets.h"
#include "database.h"
#include "extras.h"

#include <QComboBox>
#include <QLineEdit>
#include <QLabel>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QTableWidget>
#include <QHeaderView>
#include <QProgressBar>
#include <QFrame>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QDate>
#include <QStyle>
#include <QAbstractItemView>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonParseError>
#include <QSqlQuery>
#include <QHash>

// ------------------------------------------------------------
// 小工具
// ------------------------------------------------------------
static QFrame *makeCard(QWidget *parent = nullptr)
{
    auto *f = new QFrame(parent);
    f->setObjectName("Card");
    return f;
}

static QLabel *sectionTitle(const QString &text)
{
    auto *l = new QLabel(text);
    l->setObjectName("SectionTitle");
    return l;
}

static QLabel *muted(const QString &text = QString())
{
    auto *l = new QLabel(text);
    l->setObjectName("Muted");
    return l;
}

static QWidget *makeRecentRow(const Record &r)
{
    auto *w = new QFrame;
    w->setObjectName("RecentRow");
    auto *h = new QHBoxLayout(w);
    h->setContentsMargins(4, 9, 4, 9);
    h->setSpacing(12);

    bool in = (r.type == "income");
    const QString c = (in ? Theme::income() : Theme::expense()).name();
    const QString bg = in ? Theme::incomeSoftCss() : Theme::expenseSoftCss();

    auto *icon = new QLabel(in ? QString::fromUtf8("↓") : QString::fromUtf8("↑"));
    icon->setAlignment(Qt::AlignCenter);
    icon->setFixedSize(38, 38);
    icon->setStyleSheet(QString("background:%1;color:%2;border-radius:11px;font-size:16px;").arg(bg, c));
    h->addWidget(icon);

    auto *col = new QVBoxLayout;
    col->setSpacing(2);
    auto *cat = new QLabel(I18n::catName(r.category));
    cat->setObjectName("Bold");
    auto *note = new QLabel(r.note.isEmpty() ? I18n::t(QString::fromUtf8("common.noNote")) : r.note);
    note->setObjectName("Muted");
    col->addWidget(cat);
    col->addWidget(note);
    h->addLayout(col, 1);

    auto *date = new QLabel(I18n::dateShort(r.date));
    date->setObjectName("Muted");
    h->addWidget(date);

    auto *amt = new QLabel((in ? "+" : "-") + I18n::number(r.amount));
    amt->setStyleSheet(QString("color:%1;font-weight:bold;font-size:15px;").arg(c));
    h->addWidget(amt);
    return w;
}

// ============================================================
// RecordDialog
// ============================================================
RecordDialog::RecordDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(I18n::t(QString::fromUtf8("modal.add")));
    setModal(true);
    setMinimumWidth(400);

    auto *v = new QVBoxLayout(this);
    v->setSpacing(14);

    // 类型分段按钮
    auto *seg = new QHBoxLayout;
    seg->setSpacing(4);
    m_btnExpense = new QPushButton(I18n::t(QString::fromUtf8("common.expense")));
    m_btnIncome = new QPushButton(I18n::t(QString::fromUtf8("common.income")));
    for (QPushButton *b : {m_btnExpense, m_btnIncome}) {
        b->setObjectName("SegButton");
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        b->setMinimumHeight(34);
    }
    m_btnExpense->setProperty("segtype", "expense");
    m_btnIncome->setProperty("segtype", "income");
    m_btnExpense->setChecked(true);
    connect(m_btnExpense, &QPushButton::clicked, this, &RecordDialog::setTypeExpense);
    connect(m_btnIncome, &QPushButton::clicked, this, &RecordDialog::setTypeIncome);
    seg->addWidget(m_btnExpense);
    seg->addWidget(m_btnIncome);
    v->addLayout(seg);

    // 表单
    auto *form = new QFormLayout;
    form->setSpacing(10);

    m_amount = new QDoubleSpinBox;
    m_amount->setRange(0.0, 999999999.0);
    m_amount->setDecimals(2);
    m_amount->setSingleStep(10.0);
    m_amount->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_amount->setSuffix(I18n::t(QString::fromUtf8("form.unit")));
    form->addRow(I18n::t(QString::fromUtf8("form.amount")), m_amount);

    m_date = new QDateEdit(QDate::currentDate());
    m_date->setCalendarPopup(true);
    m_date->setDisplayFormat("yyyy-MM-dd");
    form->addRow(I18n::t(QString::fromUtf8("form.date")), m_date);

    m_category = new QComboBox;
    form->addRow(I18n::t(QString::fromUtf8("form.category")), m_category);

    m_note = new QLineEdit;
    m_note->setPlaceholderText(I18n::t(QString::fromUtf8("form.notePh")));
    form->addRow(I18n::t(QString::fromUtf8("form.note")), m_note);
    v->addLayout(form);

    // 按钮
    auto *btns = new QHBoxLayout;
    auto *cancel = new QPushButton(I18n::t(QString::fromUtf8("btn.cancel")));
    cancel->setObjectName("GhostButton");
    auto *save = new QPushButton(I18n::t(QString::fromUtf8("btn.save")));
    save->setObjectName("PrimaryButton");
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(save, &QPushButton::clicked, this, &RecordDialog::onSave);
    btns->addStretch();
    btns->addWidget(cancel);
    btns->addWidget(save);
    v->addLayout(btns);

    reloadCategories();
}

void RecordDialog::setTypeExpense()
{
    m_type = "expense";
    m_btnExpense->setChecked(true);
    m_btnIncome->setChecked(false);
    reloadCategories();
}

void RecordDialog::setTypeIncome()
{
    m_type = "income";
    m_btnIncome->setChecked(true);
    m_btnExpense->setChecked(false);
    reloadCategories();
}

void RecordDialog::reloadCategories(const QString &keep)
{
    m_category->clear();
    for (const Category &c : CategoryDao::all(m_type)) {
        m_category->addItem(IconPainter::icon(c.icon, Theme::muted(), 16),
                            I18n::catName(c.name), c.name);
    }
    if (!keep.isEmpty()) {
        int i = m_category->findData(keep);
        if (i >= 0) m_category->setCurrentIndex(i);
    }
}

void RecordDialog::setRecord(const Record &r)
{
    m_edit = true;
    m_id = r.id;
    setWindowTitle(I18n::t(QString::fromUtf8("modal.edit")));
    if (r.type == "income") {
        m_type = "income";
        m_btnIncome->setChecked(true);
        m_btnExpense->setChecked(false);
    } else {
        m_type = "expense";
        m_btnExpense->setChecked(true);
        m_btnIncome->setChecked(false);
    }
    m_amount->setValue(r.amount);
    m_date->setDate(QDate::fromString(r.date, "yyyy-MM-dd"));
    m_note->setText(r.note);
    reloadCategories(r.category);
}

Record RecordDialog::record() const
{
    Record r;
    r.id = m_id;
    r.type = m_type;
    r.amount = m_amount->value();
    r.category = m_category->currentData().toString();
    if (r.category.isEmpty()) r.category = m_category->currentText();
    r.date = m_date->date().toString("yyyy-MM-dd");
    r.note = m_note->text().trimmed();
    return r;
}

void RecordDialog::onSave()
{
    if (m_amount->value() <= 0.0) {
        QMessageBox::warning(this, I18n::t(QString::fromUtf8("msg.hint")),
                             I18n::t(QString::fromUtf8("err.amount")));
        return;
    }
    if (m_category->count() == 0 || m_category->currentIndex() < 0) {
        QMessageBox::warning(this, I18n::t(QString::fromUtf8("msg.hint")),
                             I18n::t(QString::fromUtf8("err.category")));
        return;
    }
    accept();
}

// ============================================================
// DashboardPage
// ============================================================
DashboardPage::DashboardPage(QWidget *parent) : QWidget(parent)
{
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(16);

    auto *cards = new QHBoxLayout;
    cards->setSpacing(16);
    m_income = new StatCard(StatCard::Income);
    m_expense = new StatCard(StatCard::Expense);
    m_balance = new StatCard(StatCard::Balance);
    cards->addWidget(m_income);
    cards->addWidget(m_expense);
    cards->addWidget(m_balance);
    outer->addLayout(cards);

    auto *mid = new QHBoxLayout;
    mid->setSpacing(16);

    auto *donutCard = makeCard();
    auto *donutLayout = new QVBoxLayout(donutCard);
    donutLayout->setContentsMargins(18, 18, 18, 18);
    donutLayout->setSpacing(12);
    m_donutMonth = sectionTitle(I18n::t(QString::fromUtf8("dash.donut")));
    donutLayout->addWidget(m_donutMonth);
    auto *donutRow = new QHBoxLayout;
    m_donut = new DonutChart;
    m_donut->setFixedSize(180, 180);
    m_legend = new LegendList;
    donutRow->addWidget(m_donut);
    donutRow->addSpacing(8);
    donutRow->addWidget(m_legend, 1);
    donutLayout->addLayout(donutRow);
    mid->addWidget(donutCard, 3);

    auto *budgetCard = makeCard();
    auto *budgetLayout = new QVBoxLayout(budgetCard);
    budgetLayout->setContentsMargins(18, 18, 18, 18);
    budgetLayout->setSpacing(12);
    budgetLayout->addWidget(sectionTitle(I18n::t(QString::fromUtf8("dash.budget"))));

    auto *usedRow = new QHBoxLayout;
    usedRow->addWidget(muted(I18n::t(QString::fromUtf8("dash.budgetUsed"))));
    m_budgetUsed = new QLabel;
    m_budgetUsed->setAlignment(Qt::AlignRight);
    m_budgetUsed->setObjectName("Bold");
    usedRow->addWidget(m_budgetUsed);
    budgetLayout->addLayout(usedRow);

    m_budgetBar = new QProgressBar;
    m_budgetBar->setTextVisible(false);
    m_budgetBar->setFixedHeight(10);
    m_budgetBar->setRange(0, 100);
    budgetLayout->addWidget(m_budgetBar);

    auto *totalRow = new QHBoxLayout;
    totalRow->addWidget(muted(I18n::t(QString::fromUtf8("dash.budgetTotal"))));
    m_budgetTotal = new QLabel;
    m_budgetTotal->setAlignment(Qt::AlignRight);
    m_budgetTotal->setObjectName("Bold");
    totalRow->addWidget(m_budgetTotal);
    budgetLayout->addLayout(totalRow);

    m_budgetNote = muted();
    m_budgetNote->setWordWrap(true);
    budgetLayout->addWidget(m_budgetNote);
    budgetLayout->addStretch();
    mid->addWidget(budgetCard, 2);
    outer->addLayout(mid);

    auto *recentCard = makeCard();
    auto *recentLayout = new QVBoxLayout(recentCard);
    recentLayout->setContentsMargins(18, 18, 18, 18);
    recentLayout->setSpacing(12);
    recentLayout->addWidget(sectionTitle(I18n::t(QString::fromUtf8("dash.recent"))));
    m_recentLayout = new QVBoxLayout;
    m_recentLayout->setSpacing(0);
    recentLayout->addLayout(m_recentLayout);
    outer->addWidget(recentCard, 1);
}

void DashboardPage::refresh(const QString &ym)
{
    double income = RecordDao::incomeOfMonth(ym);
    double expense = RecordDao::expenseOfMonth(ym);
    double balance = income - expense;

    m_income->setValue(formatMoney(income));
    m_expense->setValue(formatMoney(expense));
    m_balance->setValue(formatMoney(balance));
    m_income->setSub(I18n::t(QString::fromUtf8("stat.count"),
                             QString::number(RecordDao::countInMonth(ym, "income"))));
    m_expense->setSub(I18n::t(QString::fromUtf8("stat.count"),
                              QString::number(RecordDao::countInMonth(ym, "expense"))));
    m_balance->setSub(balance >= 0 ? I18n::t(QString::fromUtf8("stat.balanceOk"))
                                   : I18n::t(QString::fromUtf8("stat.balanceOver")));

    // 环形图
    auto expByCat = RecordDao::expenseByCategory(ym);
    QVector<Slice> slices;
    double total = 0.0;
    int idx = 0;
    for (const auto &kv : expByCat) {
        total += kv.second;
        Slice s;
        s.label = kv.first;
        s.value = kv.second;
        s.color = Theme::palette(idx++);
        s.icon = CategoryDao::iconOf(kv.first);
        slices.append(s);
    }
    m_donut->setData(slices, total > 0 ? formatMoney(total) : I18n::money(0),
                     I18n::t(QString::fromUtf8("dash.donutCenter")));
    m_legend->setData(slices, total, I18n::t(QString::fromUtf8("empty.noExpense")));
    m_donutMonth->setText(I18n::t(QString::fromUtf8("dash.donut")) + QString::fromUtf8(" · ") + ym);

    // 预算
    double budget = BudgetDao::get(ym);
    m_budgetUsed->setText(formatMoney(expense));
    m_budgetTotal->setText(formatMoney(budget));
    double pct = budget > 0.0 ? expense / budget * 100.0 : 0.0;
    m_budgetBar->setValue(int(qMin(100.0, pct)));
    m_budgetBar->setProperty("over", pct > 100.0);
    m_budgetBar->style()->unpolish(m_budgetBar);
    m_budgetBar->style()->polish(m_budgetBar);

    if (budget <= 0.0)
        m_budgetNote->setText(I18n::t(QString::fromUtf8("dash.budgetNone")));
    else if (pct > 100.0)
        m_budgetNote->setText(I18n::t(QString::fromUtf8("dash.budgetOver"),
                                      formatMoney(expense - budget),
                                      QString::number(pct, 'f', 1) + "%"));
    else
        m_budgetNote->setText(I18n::t(QString::fromUtf8("dash.budgetUsed2"),
                                      QString::number(pct, 'f', 1) + "%",
                                      formatMoney(budget - expense)));

    // 最近记录
    while (QLayoutItem *item = m_recentLayout->takeAt(0)) {
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }
    auto recs = RecordDao::filter(ym, QString(), QString(), QString(), "date-desc");
    int count = 0;
    for (const Record &r : recs) {
        if (count++ >= 8) break;
        m_recentLayout->addWidget(makeRecentRow(r));
    }
    if (recs.isEmpty()) {
        auto *e = muted(I18n::t(QString::fromUtf8("empty.noRecord")));
        e->setAlignment(Qt::AlignCenter);
        e->setMinimumHeight(60);
        m_recentLayout->addWidget(e);
    }
    m_recentLayout->addStretch();
}

// ============================================================
// RecordPage
// ============================================================
RecordPage::RecordPage(QWidget *parent) : QWidget(parent)
{
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    auto *card = makeCard();
    auto *v = new QVBoxLayout(card);
    v->setContentsMargins(18, 18, 18, 18);
    v->setSpacing(14);

    // 筛选栏
    auto *bar = new QHBoxLayout;
    bar->setSpacing(10);

    m_month = new QComboBox;
    m_month->setMinimumWidth(120);
    m_type = new QComboBox;
    m_type->addItems({I18n::t(QString::fromUtf8("common.all")),
                      I18n::t(QString::fromUtf8("common.income")),
                      I18n::t(QString::fromUtf8("common.expense"))});
    m_type->setMinimumWidth(90);
    m_category = new QComboBox;
    m_category->setMinimumWidth(130);
    m_search = new QLineEdit;
    m_search->setPlaceholderText(I18n::t(QString::fromUtf8("filter.searchPh")));
    m_search->setMinimumWidth(160);
    m_sort = new QComboBox;
    m_sort->addItems({I18n::t(QString::fromUtf8("sort.dateDesc")),
                      I18n::t(QString::fromUtf8("sort.dateAsc")),
                      I18n::t(QString::fromUtf8("sort.amountDesc")),
                      I18n::t(QString::fromUtf8("sort.amountAsc"))});
    m_sort->setMinimumWidth(120);
    auto *reset = new QPushButton(I18n::t(QString::fromUtf8("btn.reset")));
    reset->setObjectName("GhostButton");

    bar->addWidget(m_month);
    bar->addWidget(m_type);
    bar->addWidget(m_category);
    bar->addWidget(m_search, 1);
    bar->addWidget(m_sort);
    bar->addWidget(reset);
    v->addLayout(bar);

    // 表格
    m_table = new QTableWidget(0, 6);
    m_table->setHorizontalHeaderLabels({I18n::t(QString::fromUtf8("th.date")),
                                        I18n::t(QString::fromUtf8("th.type")),
                                        I18n::t(QString::fromUtf8("th.category")),
                                        I18n::t(QString::fromUtf8("th.note")),
                                        I18n::t(QString::fromUtf8("th.amount")),
                                        I18n::t(QString::fromUtf8("th.actions"))});
    m_table->verticalHeader()->setVisible(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setShowGrid(false);
    QHeaderView *hh = m_table->horizontalHeader();
    hh->setSectionResizeMode(QHeaderView::ResizeToContents);
    hh->setSectionResizeMode(3, QHeaderView::Stretch);
    hh->setStretchLastSection(false);
    v->addWidget(m_table);

    outer->addWidget(card);

    connect(m_month, &QComboBox::currentIndexChanged, this, [this] { refresh(); });
    connect(m_type, &QComboBox::currentIndexChanged, this, &RecordPage::onTypeChanged);
    connect(m_category, &QComboBox::currentIndexChanged, this, [this] { refresh(); });
    connect(m_search, &QLineEdit::textChanged, this, [this] { refresh(); });
    connect(m_sort, &QComboBox::currentIndexChanged, this, [this] { refresh(); });
    connect(reset, &QPushButton::clicked, this, &RecordPage::resetFilters);

    reloadCategories();
}

void RecordPage::reloadMonths()
{
    int curIdx = m_month->currentIndex();
    QString cur = m_month->currentText();
    m_month->blockSignals(true);
    m_month->clear();
    m_month->addItem(I18n::t(QString::fromUtf8("filter.allMonths")));
    m_month->addItems(RecordDao::distinctMonths());
    int i = m_month->findText(cur);
    if (i >= 0) m_month->setCurrentIndex(i);
    else if (curIdx == 0) m_month->setCurrentIndex(0);
    m_month->blockSignals(false);
}

void RecordPage::reloadCategories()
{
    int t = m_type->currentIndex();
    QString type = (t == 1 ? "income" : (t == 2 ? "expense" : QString()));
    QString cur = m_category->currentData().toString();

    m_category->blockSignals(true);
    m_category->clear();
    m_category->addItem(I18n::t(QString::fromUtf8("filter.allCategories")));
    if (!type.isEmpty()) {
        for (const Category &c : CategoryDao::all(type))
            m_category->addItem(IconPainter::icon(c.icon, Theme::muted(), 16), I18n::catName(c.name), c.name);
    } else {
        for (const Category &c : CategoryDao::all("income"))
            m_category->addItem(IconPainter::icon(c.icon, Theme::muted(), 16), I18n::catName(c.name), c.name);
        for (const Category &c : CategoryDao::all("expense"))
            m_category->addItem(IconPainter::icon(c.icon, Theme::muted(), 16), I18n::catName(c.name), c.name);
    }
    if (cur.isEmpty()) {
        m_category->setCurrentIndex(0);
    } else {
        int i = m_category->findData(cur);
        m_category->setCurrentIndex(i >= 0 ? i : 0);
    }
    m_category->blockSignals(false);
}

void RecordPage::onTypeChanged()
{
    reloadCategories();
    refresh();
}

void RecordPage::resetFilters()
{
    m_month->setCurrentIndex(0);
    m_type->setCurrentIndex(0);
    m_search->clear();
    m_sort->setCurrentIndex(0);
    reloadCategories();
}

QWidget *RecordPage::makeRowActions(int id)
{
    auto *w = new QWidget;
    auto *h = new QHBoxLayout(w);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(6);
    auto *edit = new QPushButton(I18n::t(QString::fromUtf8("btn.edit")));
    edit->setObjectName("GhostButton");
    edit->setProperty("small", true);
    auto *del = new QPushButton(I18n::t(QString::fromUtf8("btn.delete")));
    del->setObjectName("DangerButton");
    del->setProperty("small", true);
    connect(edit, &QPushButton::clicked, this, [this, id] { editRecord(id); });
    connect(del, &QPushButton::clicked, this, [this, id] { deleteRecord(id); });
    h->addWidget(edit);
    h->addWidget(del);
    return w;
}

void RecordPage::refresh()
{
    reloadMonths();

    QString month = m_month->currentIndex() == 0 ? QString() : m_month->currentText();
    int t = m_type->currentIndex();
    QString type = (t == 1 ? "income" : (t == 2 ? "expense" : QString()));
    QString cat = m_category->currentIndex() == 0 ? QString() : m_category->currentData().toString();
    QString kw = m_search->text().trimmed();
    QString sort;
    switch (m_sort->currentIndex()) {
    case 0: sort = "date-desc"; break;
    case 1: sort = "date-asc"; break;
    case 2: sort = "amount-desc"; break;
    case 3: sort = "amount-asc"; break;
    default: sort = "date-desc"; break;
    }

    auto recs = RecordDao::filter(month, type, cat, kw, sort);
    m_table->setRowCount(recs.size());
    for (int row = 0; row < recs.size(); ++row) {
        const Record &r = recs[row];
        bool in = (r.type == "income");
        const QColor c = in ? Theme::income() : Theme::expense();
        const QString sign = in ? "+" : "-";

        auto *date = new QTableWidgetItem(I18n::dateFull(r.date));
        date->setForeground(Theme::muted());
        m_table->setItem(row, 0, date);

        auto *titem = new QTableWidgetItem(in ? I18n::t(QString::fromUtf8("common.income"))
                                              : I18n::t(QString::fromUtf8("common.expense")));
        titem->setForeground(c);
        titem->setTextAlignment(Qt::AlignCenter);
        m_table->setItem(row, 1, titem);

        auto *catItem = new QTableWidgetItem(I18n::catName(r.category));
        catItem->setIcon(IconPainter::icon(CategoryDao::iconOf(r.category), Theme::muted(), 16));
        catItem->setForeground(Theme::muted());
        m_table->setItem(row, 2, catItem);

        auto *noteItem = new QTableWidgetItem(r.note.isEmpty() ? QString::fromUtf8("—") : r.note);
        noteItem->setForeground(Theme::muted());
        m_table->setItem(row, 3, noteItem);

        auto *amtItem = new QTableWidgetItem(sign + I18n::number(r.amount));
        amtItem->setForeground(c);
        amtItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        QFont bf = amtItem->font();
        bf.setBold(true);
        amtItem->setFont(bf);
        m_table->setItem(row, 4, amtItem);

        m_table->setCellWidget(row, 5, makeRowActions(r.id));
    }
}

void RecordPage::addRecord()
{
    RecordDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        Record r = dlg.record();
        if (RecordDao::add(r))
            refresh();
    }
}

void RecordPage::editRecord(int id)
{
    Record target;
    bool found = false;
    const auto all = RecordDao::filter(QString(), QString(), QString(), QString(), "date-desc");
    for (const Record &r : all) {
        if (r.id == id) { target = r; found = true; break; }
    }
    if (!found) return;

    RecordDialog dlg(this);
    dlg.setRecord(target);
    if (dlg.exec() == QDialog::Accepted) {
        Record nr = dlg.record();
        nr.id = id;
        if (RecordDao::update(nr))
            refresh();
    }
}

void RecordPage::deleteRecord(int id)
{
    auto res = QMessageBox::question(this, I18n::t(QString::fromUtf8("confirm.title")),
                                     I18n::t(QString::fromUtf8("confirm.delete")),
                                     QMessageBox::Yes | QMessageBox::No);
    if (res == QMessageBox::Yes) {
        RecordDao::remove(id);
        refresh();
    }
}

// ============================================================
// StatisticPage
// ============================================================
StatisticPage::StatisticPage(QWidget *parent) : QWidget(parent)
{
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(16);

    auto *top = new QHBoxLayout;
    top->setSpacing(16);

    auto *barCard = makeCard();
    auto *barLayout = new QVBoxLayout(barCard);
    barLayout->setContentsMargins(18, 18, 18, 18);
    barLayout->setSpacing(12);
    m_barMonth = sectionTitle(I18n::t(QString::fromUtf8("stats.bar")));
    barLayout->addWidget(m_barMonth);
    m_bar = new BarChart;
    barLayout->addWidget(m_bar, 1);
    top->addWidget(barCard, 3);

    auto *donutCard = makeCard();
    auto *donutLayout = new QVBoxLayout(donutCard);
    donutLayout->setContentsMargins(18, 18, 18, 18);
    donutLayout->setSpacing(12);
    m_donutMonth = sectionTitle(I18n::t(QString::fromUtf8("stats.donut")));
    donutLayout->addWidget(m_donutMonth);
    auto *donutRow = new QHBoxLayout;
    m_donut = new DonutChart;
    m_donut->setFixedSize(180, 180);
    m_donutLegend = new LegendList;
    donutRow->addWidget(m_donut);
    donutRow->addSpacing(8);
    donutRow->addWidget(m_donutLegend, 1);
    donutLayout->addLayout(donutRow);
    top->addWidget(donutCard, 2);

    outer->addLayout(top);

    auto *lineCard = makeCard();
    auto *lineLayout = new QVBoxLayout(lineCard);
    lineLayout->setContentsMargins(18, 18, 18, 18);
    lineLayout->setSpacing(12);
    m_lineMonth = sectionTitle(I18n::t(QString::fromUtf8("stats.line")));
    lineLayout->addWidget(m_lineMonth);
    m_line = new LineChart;
    lineLayout->addWidget(m_line);
    outer->addWidget(lineCard);

    auto *catCard = makeCard();
    auto *catLayout = new QVBoxLayout(catCard);
    catLayout->setContentsMargins(18, 18, 18, 18);
    catLayout->setSpacing(12);
    catLayout->addWidget(sectionTitle(I18n::t(QString::fromUtf8("stats.detail"))));
    m_catTable = new QTableWidget(0, 4);
    m_catTable->setHorizontalHeaderLabels({I18n::t(QString::fromUtf8("th.category")),
                                           I18n::t(QString::fromUtf8("th.count")),
                                           I18n::t(QString::fromUtf8("th.amount")),
                                           I18n::t(QString::fromUtf8("th.percent"))});
    m_catTable->verticalHeader()->setVisible(false);
    m_catTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_catTable->setShowGrid(false);
    m_catTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    catLayout->addWidget(m_catTable);
    outer->addWidget(catCard);
}

void StatisticPage::refresh(const QString &ym)
{
    m_barMonth->setText(I18n::t(QString::fromUtf8("stats.bar")) + QString::fromUtf8(" · ") + ym);
    m_donutMonth->setText(I18n::t(QString::fromUtf8("stats.donut")) + QString::fromUtf8(" · ") + ym);
    m_lineMonth->setText(I18n::t(QString::fromUtf8("stats.line")) + QString::fromUtf8(" · ") + ym);

    // 柱状图
    auto ms = RecordDao::monthlySummary(6, ym);
    QStringList labels;
    QVector<double> inc, exp;
    for (const MonthlyStat &m : ms) {
        labels << m.ym.mid(2).replace("-", "/");
        inc << m.income;
        exp << m.expense;
    }
    m_bar->setData(labels, inc, exp);

    // 环形图
    auto expByCat = RecordDao::expenseByCategory(ym);
    QVector<Slice> slices;
    double total = 0.0;
    int idx = 0;
    for (const auto &kv : expByCat) {
        total += kv.second;
        Slice s;
        s.label = kv.first;
        s.value = kv.second;
        s.color = Theme::palette(idx++);
        s.icon = CategoryDao::iconOf(kv.first);
        slices.append(s);
    }
    m_donut->setData(slices, total > 0 ? formatMoney(total) : I18n::money(0),
                     I18n::t(QString::fromUtf8("dash.donutCenter")));
    m_donutLegend->setData(slices, total, I18n::t(QString::fromUtf8("empty.noExpense")));

    // 折线图
    m_line->setData(RecordDao::dailyExpense(ym));

    // 分类明细（含笔数）
    QHash<QString, int> counts;
    for (const Record &r : RecordDao::filter(ym, "expense", QString(), QString(), QString()))
        counts[r.category]++;

    m_catTable->setRowCount(expByCat.size());
    for (int i = 0; i < expByCat.size(); ++i) {
        const auto &kv = expByCat[i];
        double pct = total > 0 ? kv.second / total * 100.0 : 0.0;

        auto *name = new QTableWidgetItem(I18n::catName(kv.first));
        name->setIcon(IconPainter::icon(CategoryDao::iconOf(kv.first), Theme::muted(), 16));
        name->setForeground(Theme::text());
        m_catTable->setItem(i, 0, name);

        auto *cnt = new QTableWidgetItem(QString("%1 %2")
                                         .arg(counts.value(kv.first))
                                         .arg(I18n::t(QString::fromUtf8("stats.times"))));
        cnt->setForeground(Theme::muted());
        cnt->setTextAlignment(Qt::AlignCenter);
        m_catTable->setItem(i, 1, cnt);

        auto *amt = new QTableWidgetItem(formatMoney(kv.second));
        amt->setForeground(Theme::expense());
        amt->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_catTable->setItem(i, 2, amt);

        auto *pctItem = new QTableWidgetItem(QString::number(pct, 'f', 1) + "%");
        pctItem->setForeground(Theme::muted());
        pctItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_catTable->setItem(i, 3, pctItem);
    }
}

// ============================================================
// SettingsPage
// ============================================================
static void clearGrid(QGridLayout *grid)
{
    while (QLayoutItem *item = grid->takeAt(0)) {
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }
}

SettingsPage::SettingsPage(QWidget *parent) : QWidget(parent)
{
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(16);

    auto *row = new QHBoxLayout;
    row->setSpacing(16);
    row->setAlignment(Qt::AlignTop);

    // ---------- 分类管理 ----------
    auto *catCard = makeCard();
    auto *catLayout = new QVBoxLayout(catCard);
    catLayout->setContentsMargins(18, 18, 18, 18);
    catLayout->setSpacing(12);
    catLayout->addWidget(sectionTitle(I18n::t(QString::fromUtf8("settings.categories"))));

    auto *addRow = new QHBoxLayout;
    addRow->setSpacing(8);
    m_newType = new QComboBox;
    m_newType->addItems({I18n::t(QString::fromUtf8("common.expense")),
                         I18n::t(QString::fromUtf8("common.income"))});
    m_newType->setFixedWidth(80);
    m_newName = new QLineEdit;
    m_newName->setPlaceholderText(I18n::t(QString::fromUtf8("settings.catPh")));
    m_newIcon = new QComboBox;
    m_newIcon->setFixedWidth(62);
    for (const QString &id : IconPainter::allIds())
        m_newIcon->addItem(IconPainter::icon(id, Theme::muted(), 16), QString(), id);
    m_newIcon->setCurrentIndex(qMax(0, m_newIcon->findData(QString::fromUtf8("other"))));
    auto *addBtn = new QPushButton(I18n::t(QString::fromUtf8("btn.add")));
    addBtn->setObjectName("PrimaryButton");
    connect(addBtn, &QPushButton::clicked, this, &SettingsPage::addCategory);
    addRow->addWidget(m_newType);
    addRow->addWidget(m_newName, 1);
    addRow->addWidget(m_newIcon);
    addRow->addWidget(addBtn);
    catLayout->addLayout(addRow);

    catLayout->addWidget(muted(I18n::t(QString::fromUtf8("settings.expenseCats"))));
    m_expGrid = new QGridLayout;
    m_expGrid->setSpacing(8);
    catLayout->addLayout(m_expGrid);

    catLayout->addWidget(muted(I18n::t(QString::fromUtf8("settings.incomeCats"))));
    m_incGrid = new QGridLayout;
    m_incGrid->setSpacing(8);
    catLayout->addLayout(m_incGrid);
    catLayout->addStretch();
    row->addWidget(catCard, 1);

    // ---------- 右侧：外观与语言 + 预算 + 数据管理 ----------
    auto *right = new QVBoxLayout;
    right->setSpacing(16);

    auto *appearanceCard = makeCard();
    auto *apprLayout = new QVBoxLayout(appearanceCard);
    apprLayout->setContentsMargins(18, 18, 18, 18);
    apprLayout->setSpacing(12);
    apprLayout->addWidget(sectionTitle(I18n::t(QString::fromUtf8("settings.appearance"))));
    auto *apprForm = new QFormLayout;
    apprForm->setSpacing(10);

    m_langCombo = new QComboBox;
    m_langCombo->addItem(QString::fromUtf8("简体中文"), QString::fromUtf8("zh-CN"));
    m_langCombo->addItem(QString::fromUtf8("繁體中文"), QString::fromUtf8("zh-TW"));
    m_langCombo->addItem(QString::fromUtf8("English"), QString::fromUtf8("en"));
    m_langCombo->setCurrentIndex(qMax(0, m_langCombo->findData(I18n::lang())));
    apprForm->addRow(I18n::t(QString::fromUtf8("settings.language")), m_langCombo);

    m_themeCombo = new QComboBox;
    m_themeCombo->addItem(I18n::t(QString::fromUtf8("theme.dark")), QString::fromUtf8("dark"));
    m_themeCombo->addItem(I18n::t(QString::fromUtf8("theme.light")), QString::fromUtf8("light"));
    m_themeCombo->addItem(I18n::t(QString::fromUtf8("theme.auto")), QString::fromUtf8("auto"));
    m_themeCombo->setCurrentIndex(qMax(0, m_themeCombo->findData(Theme::mode())));
    apprForm->addRow(I18n::t(QString::fromUtf8("settings.theme")), m_themeCombo);

    apprLayout->addLayout(apprForm);
    right->addWidget(appearanceCard);

    connect(m_langCombo, static_cast<void(QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [this](int) { emit languageChanged(m_langCombo->currentData().toString()); });
    connect(m_themeCombo, static_cast<void(QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [this](int) { emit themeChanged(m_themeCombo->currentData().toString()); });

    auto *budgetCard = makeCard();
    auto *budgetLayout = new QVBoxLayout(budgetCard);
    budgetLayout->setContentsMargins(18, 18, 18, 18);
    budgetLayout->setSpacing(12);
    budgetLayout->addWidget(sectionTitle(I18n::t(QString::fromUtf8("settings.budget"))));
    auto *budgetRow = new QHBoxLayout;
    budgetRow->setSpacing(8);
    m_budget = new QDoubleSpinBox;
    m_budget->setRange(0.0, 999999999.0);
    m_budget->setDecimals(2);
    m_budget->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_budget->setSuffix(I18n::t(QString::fromUtf8("form.unit")));
    auto *saveBudget = new QPushButton(I18n::t(QString::fromUtf8("btn.save")));
    saveBudget->setObjectName("PrimaryButton");
    connect(saveBudget, &QPushButton::clicked, this, &SettingsPage::saveBudget);
    budgetRow->addWidget(m_budget, 1);
    budgetRow->addWidget(saveBudget);
    budgetLayout->addLayout(budgetRow);
    auto *budgetNote = muted(I18n::t(QString::fromUtf8("settings.budgetNote")));
    budgetNote->setWordWrap(true);
    budgetLayout->addWidget(budgetNote);
    right->addWidget(budgetCard);

    auto *dataCard = makeCard();
    auto *dataLayout = new QVBoxLayout(dataCard);
    dataLayout->setContentsMargins(18, 18, 18, 18);
    dataLayout->setSpacing(10);
    dataLayout->addWidget(sectionTitle(I18n::t(QString::fromUtf8("settings.data"))));

    auto makeBtn = [](const QString &text, const QString &obj) {
        auto *b = new QPushButton(text);
        b->setObjectName(obj);
        return b;
    };
    auto *b1 = makeBtn(I18n::t(QString::fromUtf8("settings.exportCsv")), "GhostButton");
    auto *b2 = makeBtn(I18n::t(QString::fromUtf8("settings.backup")), "GhostButton");
    auto *b3 = makeBtn(I18n::t(QString::fromUtf8("settings.restore")), "GhostButton");
    auto *b4 = makeBtn(I18n::t(QString::fromUtf8("settings.clear")), "DangerButton");
    connect(b1, &QPushButton::clicked, this, &SettingsPage::exportCsv);
    connect(b2, &QPushButton::clicked, this, &SettingsPage::backupJson);
    connect(b3, &QPushButton::clicked, this, &SettingsPage::restoreJson);
    connect(b4, &QPushButton::clicked, this, &SettingsPage::clearAll);
    dataLayout->addWidget(b1);
    dataLayout->addWidget(b2);
    dataLayout->addWidget(b3);
    dataLayout->addWidget(b4);
    right->addWidget(dataCard);

    row->addLayout(right, 1);
    outer->addLayout(row);
}

QWidget *SettingsPage::makeChip(const Category &c)
{
    auto *w = new QFrame;
    w->setObjectName("CatChip");
    auto *h = new QHBoxLayout(w);
    h->setContentsMargins(10, 5, 10, 5);
    h->setSpacing(6);

    auto *icon = new QLabel;
    icon->setFixedSize(18, 18);
    icon->setPixmap(IconPainter::pixmap(c.icon, Theme::muted(), 18));
    h->addWidget(icon);

    auto *name = new QLabel(I18n::catName(c.name));
    h->addWidget(name);
    auto *rm = new QPushButton(QString::fromUtf8("×"));
    rm->setObjectName("ChipRemove");
    rm->setCursor(Qt::PointingHandCursor);
    connect(rm, &QPushButton::clicked, this, [this, c] { removeCategory(c); });
    h->addWidget(rm);
    return w;
}

void SettingsPage::refresh(const QString &ym)
{
    m_ym = ym;

    clearGrid(m_expGrid);
    clearGrid(m_incGrid);

    int i = 0;
    for (const Category &c : CategoryDao::all("expense")) {
        m_expGrid->addWidget(makeChip(c), i / 3, i % 3);
        ++i;
    }
    i = 0;
    for (const Category &c : CategoryDao::all("income")) {
        m_incGrid->addWidget(makeChip(c), i / 3, i % 3);
        ++i;
    }

    m_budget->setValue(BudgetDao::get(ym));
}

void SettingsPage::addCategory()
{
    QString name = m_newName->text().trimmed();
    if (name.isEmpty()) {
        QMessageBox::warning(this, I18n::t(QString::fromUtf8("msg.hint")),
                             I18n::t(QString::fromUtf8("err.catName")));
        return;
    }
    QString type = m_newType->currentIndex() == 0 ? "expense" : "income";
    if (CategoryDao::names(type).contains(name)) {
        QMessageBox::warning(this, I18n::t(QString::fromUtf8("msg.hint")),
                             I18n::t(QString::fromUtf8("err.catExists")));
        return;
    }
    QString icon = m_newIcon->currentData().toString();
    if (CategoryDao::add(name, type, icon)) {
        m_newName->clear();
        refresh(m_ym);
    }
}

void SettingsPage::removeCategory(const Category &c)
{
    if (CategoryDao::isUsed(c.name, c.type)) {
        QMessageBox::warning(this, I18n::t(QString::fromUtf8("msg.hint")),
                             I18n::t(QString::fromUtf8("err.catUsed"), I18n::catName(c.name)));
        return;
    }
    if (CategoryDao::names(c.type).size() <= 1) {
        QMessageBox::warning(this, I18n::t(QString::fromUtf8("msg.hint")),
                             I18n::t(QString::fromUtf8("err.catLast")));
        return;
    }
    CategoryDao::remove(c.name, c.type);
    refresh(m_ym);
}

void SettingsPage::saveBudget()
{
    BudgetDao::set(m_ym, m_budget->value());
    QMessageBox::information(this, I18n::t(QString::fromUtf8("msg.done")),
                             I18n::t(QString::fromUtf8("msg.budgetSaved")));
}

void SettingsPage::exportCsv()
{
    QString path = QFileDialog::getSaveFileName(this, I18n::t(QString::fromUtf8("dlg.exportCsv")),
                                                I18n::t(QString::fromUtf8("csv.filePrefix")) + "_" + m_ym + ".csv",
                                                I18n::t(QString::fromUtf8("dlg.fileCsv")));
    if (path.isEmpty()) return;

    QString csv;
    csv += QString::fromUtf8("\uFEFF");  // BOM，方便 Excel 识别中文
    csv += I18n::t(QString::fromUtf8("csv.header")) + "\n";
    const auto recs = RecordDao::filter(QString(), QString(), QString(), QString(), "date-asc");
    for (const Record &r : recs) {
        QString note = r.note;
        note.replace("\"", "\"\"");
        if (note.contains(',') || note.contains('"') || note.contains('\n'))
            note = "\"" + note + "\"";
        csv += QString("%1,%2,%3,%4,%5,%6\n")
                   .arg(r.id)
                   .arg(r.type == "income" ? I18n::t(QString::fromUtf8("common.income"))
                                           : I18n::t(QString::fromUtf8("common.expense")))
                   .arg(QString::number(r.amount, 'f', 2))
                   .arg(r.category)
                   .arg(r.date)
                   .arg(note);
    }

    QFile f(path);
    if (f.open(QIODevice::WriteOnly)) {
        f.write(csv.toUtf8());
        f.close();
        QMessageBox::information(this, I18n::t(QString::fromUtf8("msg.done")),
                                 I18n::t(QString::fromUtf8("msg.exported"),
                                         QString::number(recs.size())));
    } else {
        QMessageBox::warning(this, I18n::t(QString::fromUtf8("msg.failed")),
                             I18n::t(QString::fromUtf8("msg.couldNotWrite")));
    }
}

void SettingsPage::backupJson()
{
    QString path = QFileDialog::getSaveFileName(this, I18n::t(QString::fromUtf8("dlg.backup")),
                                                I18n::t(QString::fromUtf8("csv.backupPrefix")) + "_" +
                                                    QDate::currentDate().toString("yyyy-MM-dd") + ".json",
                                                I18n::t(QString::fromUtf8("dlg.fileJson")));
    if (path.isEmpty()) return;

    QJsonObject root;
    QJsonArray records;
    for (const Record &r : RecordDao::filter(QString(), QString(), QString(), QString(), "date-asc")) {
        QJsonObject o;
        o["id"] = r.id;
        o["type"] = r.type;
        o["amount"] = r.amount;
        o["category"] = r.category;
        o["date"] = r.date;
        o["note"] = r.note;
        records.append(o);
    }
    root["records"] = records;

    QJsonArray inc, exp;
    for (const QString &s : CategoryDao::names("income")) inc.append(s);
    for (const QString &s : CategoryDao::names("expense")) exp.append(s);
    root["income"] = inc;
    root["expense"] = exp;

    // 分类图标映射（新字段，旧备份没有也能恢复）
    QJsonObject catIcons;
    for (const Category &c : CategoryDao::all())
        catIcons[c.name] = c.icon;
    root["catIcons"] = catIcons;

    QJsonObject budgets;
    QSqlQuery q(Database::instance().connection());
    q.exec("SELECT month, amount FROM budgets WHERE category IS NULL OR category=''");
    while (q.next()) budgets[q.value(0).toString()] = q.value(1).toDouble();
    root["budgets"] = budgets;

    QFile f(path);
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
        f.close();
        QMessageBox::information(this, I18n::t(QString::fromUtf8("msg.done")),
                                 I18n::t(QString::fromUtf8("msg.backupSaved")));
    } else {
        QMessageBox::warning(this, I18n::t(QString::fromUtf8("msg.failed")),
                             I18n::t(QString::fromUtf8("msg.couldNotWrite")));
    }
}

void SettingsPage::restoreJson()
{
    QString path = QFileDialog::getOpenFileName(this, I18n::t(QString::fromUtf8("dlg.restore")),
                                                QString(), I18n::t(QString::fromUtf8("dlg.fileJson")));
    if (path.isEmpty()) return;

    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return;
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    f.close();
    if (err.error != QJsonParseError::NoError || !doc.object().contains("records")) {
        QMessageBox::warning(this, I18n::t(QString::fromUtf8("msg.failed")),
                             I18n::t(QString::fromUtf8("err.backupFormat")));
        return;
    }

    if (QMessageBox::question(this, I18n::t(QString::fromUtf8("confirm.title")),
                              I18n::t(QString::fromUtf8("confirm.restore")),
                              QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes)
        return;

    QJsonObject root = doc.object();
    QSqlQuery q(Database::instance().connection());
    q.exec("DELETE FROM records");
    q.exec("DELETE FROM categories");

    for (const QJsonValue &v : root["income"].toArray()) CategoryDao::add(v.toString(), "income");
    for (const QJsonValue &v : root["expense"].toArray()) CategoryDao::add(v.toString(), "expense");

    // 恢复分类图标（兼容旧备份：没有该字段则用默认图标）
    QJsonObject catIcons = root["catIcons"].toObject();
    for (auto it = catIcons.begin(); it != catIcons.end(); ++it) {
        QSqlQuery u(Database::instance().connection());
        u.prepare("UPDATE categories SET icon=? WHERE name=?");
        u.addBindValue(it.value().toString());
        u.addBindValue(it.key());
        u.exec();
    }

    for (const QJsonValue &v : root["records"].toArray()) {
        QJsonObject o = v.toObject();
        Record r;
        r.type = o["type"].toString();
        r.amount = o["amount"].toDouble();
        r.category = o["category"].toString();
        r.date = o["date"].toString();
        r.note = o["note"].toString();
        RecordDao::add(r);
    }

    QJsonObject budgets = root["budgets"].toObject();
    for (auto it = budgets.begin(); it != budgets.end(); ++it)
        BudgetDao::set(it.key(), it.value().toDouble());

    refresh(m_ym);
    QMessageBox::information(this, I18n::t(QString::fromUtf8("msg.done")),
                             I18n::t(QString::fromUtf8("msg.restored")));
}

void SettingsPage::clearAll()
{
    if (QMessageBox::warning(this, I18n::t(QString::fromUtf8("dlg.clear")),
                             I18n::t(QString::fromUtf8("confirm.clear")),
                             QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        return;

    QSqlQuery q(Database::instance().connection());
    q.exec("DELETE FROM records");
    q.exec("DELETE FROM categories");
    CategoryDao::seedDefaults();
    refresh(m_ym);
    QMessageBox::information(this, I18n::t(QString::fromUtf8("msg.done")),
                             I18n::t(QString::fromUtf8("msg.cleared")));
}

#include "mainwindow.h"
#include "pages.h"
#include "models.h"
#include "extras.h"

#include <QWidget>
#include <QStackedWidget>
#include <QLabel>
#include <QDateEdit>
#include <QPushButton>
#include <QComboBox>
#include <QButtonGroup>
#include <QFrame>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QDate>
#include <QGuiApplication>
#include <QStyleHints>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle(I18n::t(QString::fromUtf8("app.title")));
    resize(1180, 800);
    setMinimumSize(980, 640);

    m_ym = QDate::currentDate().toString("yyyy-MM");
    buildUi();

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    // 跟随系统：系统配色变化时自动重绘
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this,
            [this](Qt::ColorScheme) {
                if (Theme::mode() == QLatin1String("auto")) {
                    Theme::apply();
                    rebuildUi();
                }
            });
#endif
}

void MainWindow::buildUi()
{
    if (m_navGroup) { m_navGroup->deleteLater(); m_navGroup = nullptr; }

    auto *root = new QWidget;
    root->setObjectName("Root");
    auto *h = new QHBoxLayout(root);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(0);

    // ---------- 侧边栏 ----------
    auto *sidebar = new QFrame;
    sidebar->setObjectName("Sidebar");
    sidebar->setFixedWidth(232);
    auto *sv = new QVBoxLayout(sidebar);
    sv->setContentsMargins(14, 22, 14, 22);
    sv->setSpacing(6);

    auto *brand = new QHBoxLayout;
    brand->setSpacing(11);
    auto *logo = new QLabel(QString::fromUtf8("记"));
    logo->setObjectName("BrandLogo");
    logo->setFixedSize(40, 40);
    logo->setAlignment(Qt::AlignCenter);
    brand->addWidget(logo);
    auto *brandCol = new QVBoxLayout;
    brandCol->setSpacing(1);
    auto *name = new QLabel(I18n::t(QString::fromUtf8("brand.name")));
    name->setObjectName("BrandName");
    auto *sub = new QLabel(I18n::t(QString::fromUtf8("brand.sub")));
    sub->setObjectName("BrandSub");
    brandCol->addWidget(name);
    brandCol->addWidget(sub);
    brand->addLayout(brandCol);
    brand->addStretch();
    sv->addLayout(brand);
    sv->addSpacing(12);

    m_navGroup = new QButtonGroup(this);
    m_navGroup->setExclusive(true);
    const QStringList titles = {I18n::t(QString::fromUtf8("nav.home")),
                                I18n::t(QString::fromUtf8("nav.bills")),
                                I18n::t(QString::fromUtf8("nav.stats")),
                                I18n::t(QString::fromUtf8("nav.settings"))};
    for (int i = 0; i < titles.size(); ++i) {
        auto *b = new QPushButton(titles[i]);
        b->setObjectName("NavButton");
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        m_navGroup->addButton(b, i);
        sv->addWidget(b);
        connect(b, &QPushButton::clicked, this, [this, i] { switchPage(i); });
    }
    if (m_navGroup->button(m_pageIndex))
        qobject_cast<QPushButton *>(m_navGroup->button(m_pageIndex))->setChecked(true);

    sv->addStretch();
    auto *tip = new QLabel(I18n::t(QString::fromUtf8("tip.title")) + "\n\n" +
                           I18n::t(QString::fromUtf8("tip.body")));
    tip->setObjectName("Tip");
    tip->setWordWrap(true);
    sv->addWidget(tip);

    h->addWidget(sidebar);

    // ---------- 内容区 ----------
    auto *content = new QWidget;
    auto *cv = new QVBoxLayout(content);
    cv->setContentsMargins(0, 0, 0, 0);
    cv->setSpacing(0);

    // 顶栏
    auto *topbar = new QFrame;
    topbar->setObjectName("Topbar");
    topbar->setFixedHeight(66);
    auto *tv = new QHBoxLayout(topbar);
    tv->setContentsMargins(26, 0, 26, 0);
    tv->setSpacing(10);

    auto *titleCol = new QVBoxLayout;
    titleCol->setSpacing(1);
    m_title = new QLabel(I18n::t(QString::fromUtf8("title.home")));
    m_title->setObjectName("TopTitle");
    m_hint = new QLabel(I18n::t(QString::fromUtf8("hint.home")));
    m_hint->setObjectName("TopHint");
    titleCol->addWidget(m_title);
    titleCol->addWidget(m_hint);
    tv->addLayout(titleCol);
    tv->addStretch();

    auto *prev = new QPushButton(QString::fromUtf8("‹"));
    prev->setObjectName("MonthNav");
    prev->setFixedSize(30, 30);
    prev->setCursor(Qt::PointingHandCursor);
    connect(prev, &QPushButton::clicked, this, [this] { shiftMonth(-1); });
    tv->addWidget(prev);

    m_month = new QDateEdit(QDate::currentDate());
    m_month->setObjectName("MonthEdit");
    m_month->setDisplayFormat("yyyy-MM");
    m_month->setCalendarPopup(true);
    m_month->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_month->setFixedHeight(40);
    m_month->setFixedWidth(110);
    connect(m_month, &QDateEdit::dateChanged, this, &MainWindow::onMonthChanged);
    tv->addWidget(m_month);

    auto *next = new QPushButton(QString::fromUtf8("›"));
    next->setObjectName("MonthNav");
    next->setFixedSize(30, 30);
    next->setCursor(Qt::PointingHandCursor);
    connect(next, &QPushButton::clicked, this, [this] { shiftMonth(1); });
    tv->addWidget(next);

    // 语言下拉
    m_langCombo = new QComboBox;
    m_langCombo->addItem(QString::fromUtf8("简体中文"), QString::fromUtf8("zh-CN"));
    m_langCombo->addItem(QString::fromUtf8("繁體中文"), QString::fromUtf8("zh-TW"));
    m_langCombo->addItem(QString::fromUtf8("English"), QString::fromUtf8("en"));
    m_langCombo->setCurrentIndex(qMax(0, m_langCombo->findData(I18n::lang())));
    m_langCombo->setFixedWidth(104);
    m_langCombo->setFixedHeight(40);
    tv->addWidget(m_langCombo);
    connect(m_langCombo, static_cast<void(QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [this](int) { setLanguage(m_langCombo->currentData().toString()); });

    // 主题切换按钮（深/浅切换；跟随系统在设置页）
    m_themeBtn = new QPushButton;
    m_themeBtn->setObjectName("MonthNav");
    m_themeBtn->setFixedSize(38, 38);
    m_themeBtn->setCursor(Qt::PointingHandCursor);
    m_themeBtn->setText(Theme::isLight() ? QString::fromUtf8("☀") : QString::fromUtf8("☾"));
    m_themeBtn->setToolTip(I18n::t(QString::fromUtf8("settings.theme")));
    connect(m_themeBtn, &QPushButton::clicked, this, [this] {
        setTheme(Theme::isLight() ? QString::fromUtf8("dark") : QString::fromUtf8("light"));
    });
    tv->addWidget(m_themeBtn);

    auto *addBtn = new QPushButton(I18n::t(QString::fromUtf8("btn.quickAdd")));
    addBtn->setObjectName("PrimaryButton");
    addBtn->setCursor(Qt::PointingHandCursor);
    connect(addBtn, &QPushButton::clicked, this, &MainWindow::onQuickAdd);
    tv->addWidget(addBtn);

    cv->addWidget(topbar);

    // 页面栈
    m_stack = new QStackedWidget;
    m_dashboard = new DashboardPage;
    m_record = new RecordPage;
    m_statistic = new StatisticPage;
    m_settings = new SettingsPage;
    m_stack->addWidget(m_dashboard);
    m_stack->addWidget(m_record);
    m_stack->addWidget(m_statistic);
    m_stack->addWidget(m_settings);
    cv->addWidget(m_stack);

    connect(m_settings, &SettingsPage::languageChanged, this, &MainWindow::setLanguage);
    connect(m_settings, &SettingsPage::themeChanged, this, &MainWindow::setTheme);

    h->addWidget(content, 1);
    setCentralWidget(root);

    // 恢复当前月份和页面
    m_month->blockSignals(true);
    m_month->setDate(QDate::fromString(m_ym + QString::fromUtf8("-01"), "yyyy-MM-dd"));
    m_month->blockSignals(false);
    switchPage(m_pageIndex);
}

void MainWindow::rebuildUi()
{
    QWidget *old = takeCentralWidget();
    if (old) old->deleteLater();
    buildUi();
}

void MainWindow::switchPage(int index)
{
    m_pageIndex = index;
    if (!m_stack) return;
    m_stack->setCurrentIndex(index);
    static const char *titleKeys[] = {"title.home", "title.bills", "title.stats", "title.settings"};
    static const char *hintKeys[] = {"hint.home", "hint.bills", "hint.stats", "hint.settings"};
    if (m_title) m_title->setText(I18n::t(QString::fromUtf8(titleKeys[index])));
    if (m_hint) m_hint->setText(I18n::t(QString::fromUtf8(hintKeys[index])));
    refreshAll();
}

void MainWindow::shiftMonth(int delta)
{
    if (m_month) m_month->setDate(m_month->date().addMonths(delta));
}

void MainWindow::onMonthChanged(const QDate &d)
{
    m_ym = d.toString("yyyy-MM");
    refreshAll();
}

void MainWindow::onQuickAdd()
{
    RecordDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        Record r = dlg.record();
        if (RecordDao::add(r))
            refreshAll();
    }
}

void MainWindow::refreshAll()
{
    if (m_dashboard) m_dashboard->refresh(m_ym);
    if (m_statistic) m_statistic->refresh(m_ym);
    if (m_settings) m_settings->refresh(m_ym);
    if (m_record) m_record->refresh();
}

void MainWindow::setLanguage(const QString &code)
{
    if (I18n::lang() == code) return;
    I18n::setLang(code);
    SettingsStore::setLang(code);
    rebuildUi();
}

void MainWindow::setTheme(const QString &mode)
{
    if (Theme::mode() == mode) return;
    Theme::setMode(mode);
    SettingsStore::setTheme(mode);
    Theme::apply();
    rebuildUi();
}

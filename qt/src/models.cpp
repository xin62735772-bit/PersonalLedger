#include "models.h"
#include "database.h"
#include "extras.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDate>
#include <QLocale>
#include <QDebug>
#include <QHash>
#include <QFile>
#include <QSettings>
#include <QApplication>
#include <QGuiApplication>
#include <QStyleHints>
#include <algorithm>

// 取得数据库连接
static QSqlDatabase db()
{
    return Database::instance().connection();
}

// ============================================================
// SettingsStore：语言 / 主题持久化（QSettings）
// ============================================================
namespace SettingsStore
{
    QString lang()  { return QSettings().value("lang", "zh-CN").toString(); }
    void setLang(const QString &v)  { QSettings().setValue("lang", v); }
    QString theme() { return QSettings().value("theme", "dark").toString(); }
    void setTheme(const QString &v) { QSettings().setValue("theme", v); }
}

// ============================================================
// I18n：三语字典
// ============================================================
namespace
{
    struct TrRow { const char *key; const char *cn; const char *tw; const char *en; };

    // 键 / 简体 / 繁體 / English
    const TrRow kTr[] = {
        {"app.title", "记账本 · Ledgerly", "記帳本 · Ledgerly", "Ledgerly"},
        {"brand.name", "记账本", "記帳本", "Ledgerly"},
        {"brand.sub", "Ledgerly · 个人记账", "Ledgerly · 個人記帳", "Personal Finance"},
        {"tip.title", "💡 小提示", "💡 小提示", "💡 Tip"},
        {"tip.body", "数据自动保存在本地，退出后不会丢失；在「设置」里可导出 CSV 或备份。",
                     "資料會自動儲存在本機，關閉後不會遺失；可在「設定」裡匯出 CSV 或備份。",
                     "Your data is saved locally and persists after closing. Export CSV or back up in Settings."},
        {"nav.home", "首页", "首頁", "Home"},
        {"nav.bills", "记账明细", "記帳明細", "Transactions"},
        {"nav.stats", "统计分析", "統計分析", "Statistics"},
        {"nav.settings", "设置", "設定", "Settings"},
        {"title.home", "首页", "首頁", "Home"},
        {"title.bills", "记账明细", "記帳明細", "Transactions"},
        {"title.stats", "统计分析", "統計分析", "Statistics"},
        {"title.settings", "设置", "設定", "Settings"},
        {"hint.home", "概览本月收支情况", "概覽本月收支情況", "Overview of this month"},
        {"hint.bills", "管理全部收支记录", "管理全部收支記錄", "Manage all records"},
        {"hint.stats", "图表化分析收支数据", "以圖表分析收支資料", "Visualize income & spending"},
        {"hint.settings", "分类、预算与数据管理", "分類、預算與資料管理", "Categories, budget & data"},
        {"btn.quickAdd", "记一笔", "記一筆", "Add Record"},
        {"btn.add", "添加", "新增", "Add"},
        {"btn.save", "保存", "儲存", "Save"},
        {"btn.cancel", "取消", "取消", "Cancel"},
        {"btn.confirm", "确认", "確認", "Confirm"},
        {"btn.reset", "重置", "重設", "Reset"},
        {"btn.edit", "编辑", "編輯", "Edit"},
        {"btn.delete", "删除", "刪除", "Delete"},
        {"stat.income", "本月收入", "本月收入", "Income"},
        {"stat.expense", "本月支出", "本月支出", "Expense"},
        {"stat.balance", "本月结余", "本月結餘", "Balance"},
        {"stat.count", "共 %1 笔", "共 %1 筆", "%1 entries"},
        {"stat.balanceOk", "本月有结余", "本月有結餘", "Surplus"},
        {"stat.balanceOver", "本月超支", "本月超支", "Overspent"},
        {"dash.donut", "分类支出占比", "分類支出佔比", "Spending by Category"},
        {"dash.budget", "月度预算", "每月預算", "Monthly Budget"},
        {"dash.budgetUsed", "本月已支出", "本月已支出", "Spent This Month"},
        {"dash.budgetTotal", "预算总额", "預算總額", "Budget Total"},
        {"dash.recent", "最近记录", "最近記錄", "Recent Activity"},
        {"dash.recentSort", "按日期倒序", "依日期倒序", "Newest first"},
        {"dash.budgetNone", "尚未设置预算，可在「设置」页填写。",
                            "尚未設定預算，可在「設定」頁填寫。", "No budget set. Add one in Settings."},
        {"dash.budgetOver", "⚠️ 已超支 %1（%2%）", "⚠️ 已超支 %1（%2%）", "⚠️ Over budget by %1 (%2%)"},
        {"dash.budgetUsed2", "已使用 %1%，剩余 %2", "已使用 %1%，剩餘 %2", "Used %1%, %2 left"},
        {"dash.donutCenter", "本月支出", "本月支出", "This Month"},
        {"empty.noRecord", "暂无记录", "暫無記錄", "No records yet"},
        {"empty.noExpense", "本月暂无支出", "本月暫無支出", "No spending this month"},
        {"empty.noMatch", "暂无符合条件的记录", "沒有符合條件的記錄", "No matching records"},
        {"common.all", "全部", "全部", "All"},
        {"common.income", "收入", "收入", "Income"},
        {"common.expense", "支出", "支出", "Expense"},
        {"common.noNote", "无备注", "無備註", "No note"},
        {"filter.allMonths", "全部月份", "全部月份", "All months"},
        {"filter.allCategories", "全部分类", "全部分類", "All categories"},
        {"filter.searchPh", "搜索备注关键词…", "搜尋備註關鍵字…", "Search notes…"},
        {"sort.dateDesc", "日期降序", "日期降序", "Date (newest)"},
        {"sort.dateAsc", "日期升序", "日期升序", "Date (oldest)"},
        {"sort.amountDesc", "金额降序", "金額降序", "Amount (high)"},
        {"sort.amountAsc", "金额升序", "金額升序", "Amount (low)"},
        {"th.date", "日期", "日期", "Date"},
        {"th.type", "类型", "類型", "Type"},
        {"th.category", "分类", "分類", "Category"},
        {"th.note", "备注", "備註", "Note"},
        {"th.amount", "金额", "金額", "Amount"},
        {"th.actions", "操作", "操作", "Actions"},
        {"th.count", "笔数", "筆數", "Count"},
        {"th.percent", "占比", "佔比", "Share"},
        {"stats.bar", "近 6 个月收支对比", "近 6 個月收支對比", "Income vs Expense"},
        {"stats.donut", "本月分类支出", "本月分類支出", "Spending by Category"},
        {"stats.line", "本月每日支出趋势", "本月每日支出趨勢", "Daily Spending Trend"},
        {"stats.detail", "分类统计明细", "分類統計明細", "Category Breakdown"},
        {"stats.times", "笔", "筆", "entries"},
        {"settings.categories", "分类管理", "分類管理", "Categories"},
        {"settings.addCategory", "新增分类", "新增分類", "Add category"},
        {"settings.expenseCats", "支出分类", "支出分類", "Expense categories"},
        {"settings.incomeCats", "收入分类", "收入分類", "Income categories"},
        {"settings.catPh", "分类名称，如「零食」", "分類名稱，如「零食」", "Category name, e.g. Snacks"},
        {"settings.icon", "图标", "圖示", "Icon"},
        {"settings.budget", "月度预算", "每月預算", "Monthly Budget"},
        {"settings.budgetLabel", "每月总预算（元）", "每月總預算（元）", "Monthly budget"},
        {"settings.budgetNote", "当本月支出超过预算时，首页会以红橙色进度条提示超支。",
                              "當本月支出超過預算時，首頁會以紅橙色進度條提示超支。",
                              "The home page shows a red/orange bar when spending exceeds the budget."},
        {"settings.data", "数据管理", "資料管理", "Data"},
        {"settings.exportCsv", "导出 CSV", "匯出 CSV", "Export CSV"},
        {"settings.backup", "备份数据（JSON）", "備份資料（JSON）", "Backup (JSON)"},
        {"settings.restore", "恢复备份", "還原備份", "Restore backup"},
        {"settings.clear", "清空全部数据", "清空所有資料", "Clear all data"},
        {"settings.appearance", "外观与语言", "外觀與語言", "Appearance & Language"},
        {"settings.language", "语言", "語言", "Language"},
        {"settings.theme", "主题", "主題", "Theme"},
        {"theme.dark", "深色", "深色", "Dark"},
        {"theme.light", "浅色", "淺色", "Light"},
        {"theme.auto", "跟随系统", "跟隨系統", "System"},
        {"modal.add", "记一笔", "記一筆", "Add Record"},
        {"modal.edit", "编辑记录", "編輯記錄", "Edit Record"},
        {"form.amount", "金额", "金額", "Amount"},
        {"form.date", "日期", "日期", "Date"},
        {"form.category", "分类", "分類", "Category"},
        {"form.note", "备注", "備註", "Note"},
        {"form.notePh", "如：午餐、地铁、工资…", "如：午餐、捷運、薪資…", "e.g. Lunch, metro, salary…"},
        {"form.unit", " 元", " 元", ""},
        {"confirm.title", "确认", "確認", "Confirm"},
        {"confirm.delete", "确定删除这条记录吗？", "確定刪除這筆記錄嗎？", "Delete this record?"},
        {"confirm.restore", "恢复后当前数据将被覆盖，确定继续吗？", "還原後目前資料將被覆蓋，確定繼續嗎？",
                           "Restoring will overwrite current data. Continue?"},
        {"confirm.clear", "确定清空全部账单与分类吗？此操作不可撤销。", "確定清空全部帳單與分類嗎？此操作無法復原。",
                         "Clear all records and categories? This cannot be undone."},
        {"err.amount", "金额必须大于 0", "金額必須大於 0", "Amount must be greater than 0"},
        {"err.date", "请选择有效日期", "請選擇有效日期", "Please choose a valid date"},
        {"err.category", "请选择分类", "請選擇分類", "Please choose a category"},
        {"err.catName", "请输入分类名称", "請輸入分類名稱", "Please enter a category name"},
        {"err.catExists", "该分类已存在", "該分類已存在", "Category already exists"},
        {"err.catLast", "至少保留一个分类。", "至少保留一個分類。", "Keep at least one category."},
        {"err.catUsed", "分类「%1」已有账单使用，请先修改相关记录。", "分類「%1」已有帳單使用，請先修改相關記錄。",
                       "Category \"%1\" is in use. Edit those records first."},
        {"err.backupFormat", "备份文件格式错误", "備份檔案格式錯誤", "Invalid backup file"},
        {"msg.hint", "提示", "提示", "Notice"},
        {"msg.done", "完成", "完成", "Done"},
        {"msg.failed", "失败", "失敗", "Failed"},
        {"msg.exported", "已导出 %1 条记录", "已匯出 %1 條記錄", "Exported %1 records"},
        {"msg.budgetSaved", "预算已保存", "預算已儲存", "Budget saved"},
        {"msg.backupSaved", "备份已保存", "備份已儲存", "Backup saved"},
        {"msg.restored", "数据恢复成功", "資料還原成功", "Data restored"},
        {"msg.cleared", "已清空全部数据", "已清空所有資料", "All data cleared"},
        {"msg.couldNotWrite", "无法写入文件", "無法寫入檔案", "Unable to write file"},
        {"dlg.exportCsv", "导出 CSV", "匯出 CSV", "Export CSV"},
        {"dlg.fileCsv", "CSV 文件 (*.csv)", "CSV 檔案 (*.csv)", "CSV files (*.csv)"},
        {"dlg.backup", "备份数据", "備份資料", "Backup data"},
        {"dlg.fileJson", "JSON 文件 (*.json)", "JSON 檔案 (*.json)", "JSON files (*.json)"},
        {"dlg.restore", "恢复备份", "還原備份", "Restore backup"},
        {"dlg.clear", "清空数据", "清空資料", "Clear data"},
        {"csv.header", "编号,类型,金额,分类,日期,备注", "編號,類型,金額,分類,日期,備註",
                       "ID,Type,Amount,Category,Date,Note"},
        {"csv.filePrefix", "账本导出", "帳本匯出", "ledger-export"},
        {"csv.backupPrefix", "账本备份", "帳本備份", "ledger-backup"},
        {"cat.living", "生活费", "生活費", "Living"},
        {"cat.salary", "工资", "工資", "Salary"},
        {"cat.otherIncome", "其他收入", "其他收入", "Other income"},
        {"cat.food", "餐饮", "餐飲", "Dining"},
        {"cat.transport", "交通", "交通", "Transport"},
        {"cat.shopping", "购物", "購物", "Shopping"},
        {"cat.study", "学习", "學習", "Study"},
        {"cat.entertainment", "娱乐", "娛樂", "Entertainment"},
        {"cat.medical", "医疗", "醫療", "Medical"},
        {"cat.other", "其他", "其他", "Other"},
    };
}

namespace
{
    // 把 kTr 组织成 key -> (lang -> 文案) 的字典（首次使用时构建）
    const QHash<QString, QHash<QString, QString>> &i18nMap()
    {
        static const QHash<QString, QHash<QString, QString>> map = [] {
            QHash<QString, QHash<QString, QString>> m;
            const int n = sizeof(kTr) / sizeof(kTr[0]);
            for (int i = 0; i < n; ++i) {
                const QString key = QString::fromUtf8(kTr[i].key);
                m[key][QString::fromUtf8("zh-CN")] = QString::fromUtf8(kTr[i].cn);
                m[key][QString::fromUtf8("zh-TW")] = QString::fromUtf8(kTr[i].tw);
                m[key][QString::fromUtf8("en")]    = QString::fromUtf8(kTr[i].en);
            }
            return m;
        }();
        return map;
    }
}

static QString &i18nLangRef()
{
    static QString l = QString::fromUtf8("zh-CN");
    return l;
}

QString I18n::lang() { return i18nLangRef(); }

void I18n::setLang(const QString &code)
{
    if (code == QLatin1String("zh-CN") || code == QLatin1String("zh-TW") || code == QLatin1String("en"))
        i18nLangRef() = code;
}

QString I18n::t(const QString &key)
{
    const auto &map = i18nMap();
    const QString l = lang();
    auto it = map.find(key);
    if (it == map.end()) return key;
    auto jt = it->find(l);
    if (jt != it->end()) return *jt;
    auto kt = it->find(QString::fromUtf8("zh-CN"));
    if (kt != it->end()) return *kt;
    return key;
}

QString I18n::t(const QString &key, const QString &a)
{
    QString s = t(key);
    s.replace(QString::fromUtf8("%1"), a);
    return s;
}

QString I18n::t(const QString &key, const QString &a, const QString &b)
{
    QString s = t(key);
    s.replace(QString::fromUtf8("%1"), a);
    s.replace(QString::fromUtf8("%2"), b);
    return s;
}

static QLocale currentLocale()
{
    const QString l = I18n::lang();
    if (l == QLatin1String("en"))
        return QLocale(QLocale::English, QLocale::UnitedStates);
    if (l == QLatin1String("zh-TW"))
        return QLocale(QLocale::Chinese, QLocale::Taiwan);
    return QLocale(QLocale::Chinese, QLocale::China);
}

QString I18n::number(double v)
{
    return currentLocale().toString(v, 'f', 2);
}

QString I18n::money(double v)
{
    const QString l = lang();
    QString sym = QString::fromUtf8("¥");
    if (l == QLatin1String("en")) sym = QString::fromUtf8("$");
    else if (l == QLatin1String("zh-TW")) sym = QString::fromUtf8("NT$");
    return sym + number(v);
}

QString I18n::dateShort(const QString &iso)
{
    const QString l = lang();
    if (l == QLatin1String("en")) {
        QDate d = QDate::fromString(iso, "yyyy-MM-dd");
        return d.isValid() ? QLocale(QLocale::English, QLocale::UnitedStates).toString(d, "MMM d") : iso;
    }
    QString s = iso.mid(5);
    if (l == QLatin1String("zh-TW")) s.replace('-', '/');
    return s;
}

QString I18n::dateFull(const QString &iso)
{
    const QString l = lang();
    if (l == QLatin1String("en")) {
        QDate d = QDate::fromString(iso, "yyyy-MM-dd");
        return d.isValid() ? QLocale(QLocale::English, QLocale::UnitedStates).toString(d, "MMM d, yyyy") : iso;
    }
    QString s = iso;
    if (l == QLatin1String("zh-TW")) s.replace('-', '/');
    return s;
}

QString I18n::catName(const QString &storedName)
{
    struct CatKey { const char *name; const char *key; };
    static const CatKey keys[] = {
        {"生活费", "cat.living"}, {"工资", "cat.salary"}, {"其他收入", "cat.otherIncome"},
        {"餐饮", "cat.food"}, {"交通", "cat.transport"}, {"购物", "cat.shopping"},
        {"学习", "cat.study"}, {"娱乐", "cat.entertainment"}, {"医疗", "cat.medical"},
        {"其他", "cat.other"},
    };
    for (const CatKey &c : keys) {
        if (storedName == QString::fromUtf8(c.name))
            return t(QString::fromUtf8(c.key));
    }
    return storedName;  // 自定义分类保持原名
}

QString formatMoney(double v)
{
    return I18n::money(v);
}

// ============================================================
// Theme：深色 / 浅色 / 跟随系统
// ============================================================
static QString &themeModeRef()
{
    static QString m = QString::fromUtf8("dark");
    return m;
}
static void setThemeModeValue(const QString &m)
{
    if (m == QLatin1String("dark") || m == QLatin1String("light") || m == QLatin1String("auto"))
        themeModeRef() = m;
}

QString Theme::mode() { return themeModeRef(); }
void Theme::setMode(const QString &m) { setThemeModeValue(m); }

bool Theme::isLight()
{
    const QString m = mode();
    if (m == QLatin1String("dark")) return false;
    if (m == QLatin1String("light")) return true;
    // auto：跟随系统
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Light;
#else
    return false;
#endif
}

QString Theme::styleSheet()
{
    QFile f(isLight() ? QString::fromUtf8(":/style_light.qss")
                      : QString::fromUtf8(":/style.qss"));
    if (!f.open(QIODevice::ReadOnly)) return QString();
    return QString::fromUtf8(f.readAll());
}

void Theme::apply()
{
    if (qApp)
        qApp->setStyleSheet(styleSheet());
}

// 颜色（深色 / 浅色两套）
QColor Theme::surface()     { return isLight() ? QColor("#ffffff") : QColor("#171e2e"); }
QColor Theme::surface2()    { return isLight() ? QColor("#eef1f7") : QColor("#1e2739"); }
QColor Theme::border()      { return isLight() ? QColor("#dde3ee") : QColor("#25304a"); }
QColor Theme::borderSoft()  { return isLight() ? QColor("#e8ecf4") : QColor("#1d2740"); }
QColor Theme::text()        { return isLight() ? QColor("#1a2233") : QColor("#e8ecf6"); }
QColor Theme::muted()       { return isLight() ? QColor("#5b6478") : QColor("#8a94ad"); }
QColor Theme::faint()       { return isLight() ? QColor("#8b94a8") : QColor("#5c6886"); }
QColor Theme::accent()      { return isLight() ? QColor("#4f46e5") : QColor("#6366f1"); }
QColor Theme::accent2()     { return isLight() ? QColor("#7c3aed") : QColor("#8b5cf6"); }
QColor Theme::accentText()  { return isLight() ? QColor("#4338ca") : QColor("#a5b4fc"); }
QColor Theme::income()      { return isLight() ? QColor("#059669") : QColor("#34d399"); }
QColor Theme::expense()     { return isLight() ? QColor("#dc2626") : QColor("#f87171"); }
QColor Theme::grid()        { return isLight() ? QColor(15, 23, 42, 31) : QColor(37, 48, 74, 180); }

QColor Theme::palette(int i)
{
    static const QColor dark[] = {
        QColor("#6366f1"), QColor("#34d399"), QColor("#f59e0b"), QColor("#8b5cf6"),
        QColor("#ec4899"), QColor("#06b6d4"), QColor("#f87171"), QColor("#a3e635"),
        QColor("#f97316"), QColor("#14b8a6")
    };
    static const QColor light[] = {
        QColor("#4f46e5"), QColor("#059669"), QColor("#d97706"), QColor("#7c3aed"),
        QColor("#db2777"), QColor("#0891b2"), QColor("#dc2626"), QColor("#65a30d"),
        QColor("#ea580c"), QColor("#0d9488")
    };
    const int n = 10;
    return isLight() ? light[i % n] : dark[i % n];
}

QString Theme::incomeSoftCss()
{
    return isLight() ? QString::fromUtf8("rgba(5,150,105,28)")
                     : QString::fromUtf8("rgba(52,211,153,36)");
}
QString Theme::expenseSoftCss()
{
    return isLight() ? QString::fromUtf8("rgba(220,38,38,24)")
                     : QString::fromUtf8("rgba(248,113,113,36)");
}

// ============================================================
// RecordDao
// ============================================================
QVector<Record> RecordDao::filter(const QString &month, const QString &type,
                                  const QString &category, const QString &keyword,
                                  const QString &sort)
{
    QVector<Record> out;
    QSqlQuery q(db());
    QString sql = "SELECT id,type,amount,category,date,note,created_at "
                  "FROM records WHERE 1=1";

    if (!month.isEmpty()) {
        sql += " AND substr(date,1,7)=?";
    }
    if (type == "income" || type == "expense") {
        sql += " AND type=?";
    }
    if (!category.isEmpty()) {
        sql += " AND category=?";
    }
    if (!keyword.isEmpty()) {
        sql += " AND (note LIKE ? OR category LIKE ?)";
    }
    if (sort == "date-asc")       sql += " ORDER BY date ASC, id ASC";
    else if (sort == "date-desc") sql += " ORDER BY date DESC, id DESC";
    else if (sort == "amount-asc")sql += " ORDER BY amount ASC";
    else if (sort == "amount-desc") sql += " ORDER BY amount DESC";
    else                          sql += " ORDER BY date DESC, id DESC";

    q.prepare(sql);
    if (!month.isEmpty())                q.addBindValue(month);
    if (type == "income" || type == "expense") q.addBindValue(type);
    if (!category.isEmpty())             q.addBindValue(category);
    if (!keyword.isEmpty()) {
        q.addBindValue(QString("%1%").arg(keyword));
        q.addBindValue(QString("%1%").arg(keyword));
    }

    if (!q.exec()) {
        qWarning() << "filter 查询失败:" << q.lastError().text();
        return out;
    }
    while (q.next()) {
        Record r;
        r.id        = q.value(0).toInt();
        r.type      = q.value(1).toString();
        r.amount    = q.value(2).toDouble();
        r.category  = q.value(3).toString();
        r.date      = q.value(4).toString();
        r.note      = q.value(5).toString();
        r.createdAt = q.value(6).toString();
        out.append(r);
    }
    return out;
}

bool RecordDao::add(Record &r)
{
    QSqlQuery q(db());
    q.prepare("INSERT INTO records(type,amount,category,date,note,created_at) "
              "VALUES(?,?,?,?,?,datetime('now','localtime'))");
    q.addBindValue(r.type);
    q.addBindValue(r.amount);
    q.addBindValue(r.category);
    q.addBindValue(r.date);
    q.addBindValue(r.note);
    if (!q.exec()) {
        qWarning() << "新增失败:" << q.lastError().text();
        return false;
    }
    r.id = q.lastInsertId().toInt();
    return true;
}

bool RecordDao::update(const Record &r)
{
    QSqlQuery q(db());
    q.prepare("UPDATE records SET type=?,amount=?,category=?,date=?,note=? WHERE id=?");
    q.addBindValue(r.type);
    q.addBindValue(r.amount);
    q.addBindValue(r.category);
    q.addBindValue(r.date);
    q.addBindValue(r.note);
    q.addBindValue(r.id);
    if (!q.exec()) {
        qWarning() << "更新失败:" << q.lastError().text();
        return false;
    }
    return true;
}

bool RecordDao::remove(int id)
{
    QSqlQuery q(db());
    q.prepare("DELETE FROM records WHERE id=?");
    q.addBindValue(id);
    if (!q.exec()) {
        qWarning() << "删除失败:" << q.lastError().text();
        return false;
    }
    return true;
}

double RecordDao::incomeOfMonth(const QString &ym)
{
    QSqlQuery q(db());
    q.prepare("SELECT COALESCE(SUM(amount),0) FROM records "
              "WHERE type='income' AND substr(date,1,7)=?");
    q.addBindValue(ym);
    if (q.exec() && q.next()) return q.value(0).toDouble();
    return 0.0;
}

double RecordDao::expenseOfMonth(const QString &ym)
{
    QSqlQuery q(db());
    q.prepare("SELECT COALESCE(SUM(amount),0) FROM records "
              "WHERE type='expense' AND substr(date,1,7)=?");
    q.addBindValue(ym);
    if (q.exec() && q.next()) return q.value(0).toDouble();
    return 0.0;
}

int RecordDao::countInMonth(const QString &ym, const QString &type)
{
    QSqlQuery q(db());
    QString sql = "SELECT COUNT(*) FROM records WHERE substr(date,1,7)=?";
    if (type == "income" || type == "expense") sql += " AND type=?";
    q.prepare(sql);
    q.addBindValue(ym);
    if (type == "income" || type == "expense") q.addBindValue(type);
    if (q.exec() && q.next()) return q.value(0).toInt();
    return 0;
}

QVector<QPair<QString, double>> RecordDao::expenseByCategory(const QString &ym)
{
    QVector<QPair<QString, double>> out;
    QSqlQuery q(db());
    q.prepare("SELECT category, SUM(amount) FROM records "
              "WHERE type='expense' AND substr(date,1,7)=? "
              "GROUP BY category ORDER BY SUM(amount) DESC");
    q.addBindValue(ym);
    if (!q.exec()) return out;
    while (q.next())
        out.append(qMakePair(q.value(0).toString(), q.value(1).toDouble()));
    return out;
}

QVector<QPair<QString, double>> RecordDao::incomeByCategory(const QString &ym)
{
    QVector<QPair<QString, double>> out;
    QSqlQuery q(db());
    q.prepare("SELECT category, SUM(amount) FROM records "
              "WHERE type='income' AND substr(date,1,7)=? "
              "GROUP BY category ORDER BY SUM(amount) DESC");
    q.addBindValue(ym);
    if (!q.exec()) return out;
    while (q.next())
        out.append(qMakePair(q.value(0).toString(), q.value(1).toDouble()));
    return out;
}

QVector<double> RecordDao::dailyExpense(const QString &ym)
{
    QDate first = QDate::fromString(ym + "-01", "yyyy-MM-dd");
    int days = first.daysInMonth();
    QVector<double> out(days, 0.0);

    QSqlQuery q(db());
    q.prepare("SELECT substr(date,9,2), SUM(amount) FROM records "
              "WHERE type='expense' AND substr(date,1,7)=? "
              "GROUP BY substr(date,9,2)");
    q.addBindValue(ym);
    if (!q.exec()) return out;
    while (q.next()) {
        int day = q.value(0).toInt();
        if (day >= 1 && day <= days) out[day - 1] = q.value(1).toDouble();
    }
    return out;
}

QVector<MonthlyStat> RecordDao::monthlySummary(int n, const QString &endYm)
{
    QVector<MonthlyStat> out;
    QDate d = QDate::fromString(endYm + "-01", "yyyy-MM-dd");
    for (int i = n - 1; i >= 0; --i) {
        QDate m = d.addMonths(-i);
        QString ym = m.toString("yyyy-MM");
        MonthlyStat s;
        s.ym = ym;
        s.income = incomeOfMonth(ym);
        s.expense = expenseOfMonth(ym);
        out.append(s);
    }
    return out;
}

QStringList RecordDao::distinctMonths()
{
    QStringList out;
    QSqlQuery q(db());
    if (!q.exec("SELECT DISTINCT substr(date,1,7) FROM records ORDER BY 1 DESC"))
        return out;
    while (q.next()) out << q.value(0).toString();
    return out;
}

// ============================================================
// CategoryDao
// ============================================================
QVector<Category> CategoryDao::all(const QString &type)
{
    QVector<Category> out;
    QSqlQuery q(db());
    QString sql = "SELECT id,name,type,COALESCE(icon,'other') FROM categories";
    if (!type.isEmpty()) sql += " WHERE type=?";
    sql += " ORDER BY id ASC";
    q.prepare(sql);
    if (!type.isEmpty()) q.addBindValue(type);
    if (!q.exec()) return out;
    while (q.next()) {
        Category c;
        c.id   = q.value(0).toInt();
        c.name = q.value(1).toString();
        c.type = q.value(2).toString();
        c.icon = q.value(3).toString();
        out.append(c);
    }
    return out;
}

QStringList CategoryDao::names(const QString &type)
{
    QStringList l;
    for (const Category &c : all(type)) l << c.name;
    return l;
}

bool CategoryDao::add(const QString &name, const QString &type, const QString &icon)
{
    QSqlQuery q(db());
    q.prepare("INSERT INTO categories(name,type,icon) VALUES(?,?,?)");
    q.addBindValue(name);
    q.addBindValue(type);
    q.addBindValue(icon.isEmpty() ? QString::fromUtf8("other") : icon);
    if (!q.exec()) {
        qWarning() << "新增分类失败:" << q.lastError().text();
        return false;
    }
    return true;
}

bool CategoryDao::remove(const QString &name, const QString &type)
{
    QSqlQuery q(db());
    q.prepare("DELETE FROM categories WHERE name=? AND type=?");
    q.addBindValue(name);
    q.addBindValue(type);
    if (!q.exec()) return false;
    return true;
}

bool CategoryDao::isUsed(const QString &name, const QString &type)
{
    QSqlQuery q(db());
    q.prepare("SELECT COUNT(*) FROM records WHERE category=? AND type=?");
    q.addBindValue(name);
    q.addBindValue(type);
    if (q.exec() && q.next()) return q.value(0).toInt() > 0;
    return false;
}

QString CategoryDao::iconOf(const QString &name)
{
    QSqlQuery q(db());
    q.prepare("SELECT COALESCE(icon,'other') FROM categories WHERE name=? LIMIT 1");
    q.addBindValue(name);
    if (q.exec() && q.next()) {
        const QString s = q.value(0).toString();
        return s.isEmpty() ? QString::fromUtf8("other") : s;
    }
    return QString::fromUtf8("other");
}

int CategoryDao::seedDefaults()
{
    struct Def { const char *name; const char *type; const char *icon; };
    static const Def defs[] = {
        {"生活费", "income", "home"},
        {"工资", "income", "salary"},
        {"其他收入", "income", "coins"},
        {"餐饮", "expense", "food"},
        {"交通", "expense", "transport"},
        {"购物", "expense", "shopping"},
        {"学习", "expense", "study"},
        {"娱乐", "expense", "entertainment"},
        {"医疗", "expense", "medical"},
        {"其他", "expense", "other"},
    };

    int added = 0;
    for (const Def &d : defs) {
        const QString name = QString::fromUtf8(d.name);
        const QString type = QString::fromUtf8(d.type);
        const QString icon = QString::fromUtf8(d.icon);
        if (!names(type).contains(name)) {
            if (add(name, type, icon)) ++added;
        } else {
            // 已有该默认分类：如果图标为空则补上预设图标
            QSqlQuery q(db());
            q.prepare("UPDATE categories SET icon=? WHERE name=? AND type=? "
                      "AND (icon IS NULL OR icon='' OR icon='other')");
            q.addBindValue(icon);
            q.addBindValue(name);
            q.addBindValue(type);
            q.exec();
        }
    }
    return added;
}

// ============================================================
// BudgetDao
// ============================================================
double BudgetDao::get(const QString &ym)
{
    QSqlQuery q(db());
    q.prepare("SELECT amount FROM budgets WHERE month=? "
              "AND (category IS NULL OR category='')");
    q.addBindValue(ym);
    if (q.exec() && q.next()) return q.value(0).toDouble();
    return 0.0;
}

bool BudgetDao::set(const QString &ym, double amount)
{
    QSqlQuery q(db());
    q.prepare("INSERT INTO budgets(month,category,amount) VALUES(?,NULL,?) "
              "ON CONFLICT(month) DO UPDATE SET amount=excluded.amount");
    q.addBindValue(ym);
    q.addBindValue(amount);
    if (!q.exec()) {
        qWarning() << "保存预算失败:" << q.lastError().text();
        return false;
    }
    return true;
}

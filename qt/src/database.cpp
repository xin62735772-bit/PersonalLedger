#include "database.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

Database &Database::instance()
{
    static Database db;
    return db;
}

QSqlDatabase Database::connection() const
{
    return QSqlDatabase::database(m_connName);
}

bool Database::init(const QString &dbFileName)
{
    QString path = dbFileName;
    // 相对路径统一放到可执行文件所在目录
    if (QFileInfo(path).isRelative()) {
        path = QCoreApplication::applicationDirPath() + "/" + dbFileName;
    }

    m_connName = "ledger_conn";
    if (QSqlDatabase::contains(m_connName))
        QSqlDatabase::removeDatabase(m_connName);

    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", m_connName);
    db.setDatabaseName(path);
    if (!db.open()) {
        qWarning() << "无法打开数据库:" << db.lastError().text();
        return false;
    }

    QSqlQuery q(db);

    // 账单调表：类型 type = income / expense
    q.exec("CREATE TABLE IF NOT EXISTS records ("
           "id INTEGER PRIMARY KEY AUTOINCREMENT,"
           "type TEXT NOT NULL,"
           "amount REAL NOT NULL,"
           "category TEXT NOT NULL,"
           "date TEXT NOT NULL,"
           "note TEXT,"
           "created_at TEXT)");

    // 分类表
    q.exec("CREATE TABLE IF NOT EXISTS categories ("
           "id INTEGER PRIMARY KEY AUTOINCREMENT,"
           "name TEXT NOT NULL,"
           "type TEXT NOT NULL,"
           "icon TEXT,"
           "UNIQUE(name, type))");

    // 旧数据库迁移：若 categories 表没有 icon 列，则补上
    bool hasIcon = false;
    QSqlQuery info(db);
    info.exec("PRAGMA table_info(categories)");
    while (info.next()) {
        if (info.value(1).toString() == "icon") { hasIcon = true; break; }
    }
    if (!hasIcon) {
        q.exec("ALTER TABLE categories ADD COLUMN icon TEXT");
    }
    q.exec("UPDATE categories SET icon='other' WHERE icon IS NULL OR icon=''");

    // 预算表：month 形如 yyyy-MM，category 为 NULL 表示总预算
    q.exec("CREATE TABLE IF NOT EXISTS budgets ("
           "id INTEGER PRIMARY KEY AUTOINCREMENT,"
           "month TEXT NOT NULL UNIQUE,"
           "category TEXT,"
           "amount REAL NOT NULL)");

    qDebug() << "数据库已就绪:" << path;
    return true;
}

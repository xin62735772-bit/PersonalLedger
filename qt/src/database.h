#pragma once

#include <QSqlDatabase>
#include <QString>

// ============================================================
// 数据访问层：负责打开/创建 SQLite 数据库文件并建立表结构
// ============================================================
class Database
{
public:
    static Database &instance();

    // 打开数据库文件（相对路径则放到程序目录），并创建表；返回是否成功
    bool init(const QString &dbFileName);

    // 取得数据库连接句柄，供 DAO 层执行 SQL
    QSqlDatabase connection() const;

private:
    Database() = default;
    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;

    QString m_connName;
};

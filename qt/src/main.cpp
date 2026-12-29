#include <QApplication>
#include <QDebug>
#include "database.h"
#include "models.h"
#include "mainwindow.h"
#include "extras.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("记账本");
    app.setApplicationDisplayName("记账本 · Ledgerly");
    app.setOrganizationName("Ledgerly");

    // 1. 读取语言与主题设置（默认简体中文 + 深色）
    I18n::setLang(SettingsStore::lang());
    Theme::setMode(SettingsStore::theme());
    Theme::apply();

    // 2. 初始化数据库（数据访问层）
    if (!Database::instance().init("ledger.db")) {
        qWarning() << "数据库初始化失败";
        return 1;
    }

    // 3. 首次运行时写入默认分类（并补默认图标）
    CategoryDao::seedDefaults();

    // 4. 启动主窗口（界面层）
    MainWindow w;
    w.show();

    return app.exec();
}

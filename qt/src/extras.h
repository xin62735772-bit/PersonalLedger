#pragma once

#include <QString>
#include <QStringList>
#include <QColor>
#include <QPixmap>
#include <QIcon>

// ============================================================
// 轻量级辅助模块：语言 / 设置存取 / 主题 / 分类图标
// （实现放在 models.cpp 与 widgets.cpp 中，避免新增 .cpp 源文件）
// ============================================================

namespace SettingsStore
{
    QString lang();                    // 读取语言设置，默认 "zh-CN"
    void setLang(const QString &v);
    QString theme();                   // 读取主题设置，默认 "dark"
    void setTheme(const QString &v);
}

namespace I18n
{
    QString lang();
    void setLang(const QString &code);

    QString t(const QString &key);
    QString t(const QString &key, const QString &a);
    QString t(const QString &key, const QString &a, const QString &b);

    QString number(double v);          // 1,234.50（按语言本地化数字）
    QString money(double v);           // 带货币符号的金额
    QString dateShort(const QString &iso);  // 列表里用的短日期
    QString dateFull(const QString &iso);   // 表格里用的完整日期
    QString catName(const QString &storedName);  // 固定分类翻译，自定义分类原样
}

namespace Theme
{
    QString mode();                    // 配置值："dark" / "light" / "auto"
    void setMode(const QString &m);
    bool isLight();                    // 解析后的结果
    void apply();                      // 把当前主题样式表应用到 qApp
    QString styleSheet();              // 当前主题的 QSS 文本

    QColor surface();
    QColor surface2();
    QColor border();
    QColor borderSoft();
    QColor text();
    QColor muted();
    QColor faint();
    QColor accent();
    QColor accent2();
    QColor accentText();
    QColor income();
    QColor expense();
    QColor grid();
    QColor palette(int i);
    QString incomeSoftCss();
    QString expenseSoftCss();
}

namespace IconPainter
{
    QStringList allIds();
    QPixmap pixmap(const QString &id, const QColor &color, int size = 18);
    QIcon icon(const QString &id, const QColor &color, int size = 18);
}

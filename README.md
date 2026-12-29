# 记账本 · Ledgerly —— 个人记账管理系统

一个基于 **C++ / Qt + SQLite** 的本地个人记账桌面程序，配套一个可在浏览器直接打开的 **HTML 高保真交互原型**（用于预览界面、快速确认设计）。

---

## 一、目录结构

```
AccountingApp/
├── preview.html           ← ① 界面原型：双击用浏览器打开，即可预览/操作整个 App 界面
├── qt/                    ← ② 桌面程序源码（C++ / Qt + SQLite）
│   ├── CMakeLists.txt     ← CMake 构建脚本（Qt6 / Qt5 通用）
│   ├── Ledger.pro         ← qmake 备用工程文件（习惯用 qmake 可选它）
│   ├── resources/
│   │   ├── style.qss      ← 全局样式表（深色现代主题）
│   │   └── resources.qrc
│   └── src/
│       ├── main.cpp          程序入口（加载样式、初始化数据库、启动窗口）
│       ├── database.h/.cpp   数据访问层：打开 SQLite、建表
│       ├── models.h/.cpp     业务逻辑层：Record/Category/Budget 的增删改查、筛选、统计
│       ├── widgets.h/.cpp    界面组件：统计卡片、环形图、柱状图、折线图（QPainter 手绘）
│       ├── pages.h/.cpp      四个页面：首页 / 记账明细 / 统计分析 / 设置 + 记录编辑对话框
│       └── mainwindow.h/.cpp 主窗口：侧边栏导航 + 顶栏 + 页面栈
└── README.md              ← 本说明
```

---

## 二、需要提前下载什么？（非常重要）

| 类别 | 内容 | 说明 |
|---|---|---|
| **必装** | Qt（含 Qt Creator） | 推荐 **Qt 6.5 或更高**；也可用 **Qt 5.15**（代码两者通用） |
| 必选组件 | Qt Widgets、Qt SQL | 安装 Qt 时勾选这两个模块即可 |
| **不需要** | SQLite 数据库 | Qt 自带 SQLite 驱动（QSQLITE），**无需单独下载** |
| **不需要** | 图表库（Qt Charts 等） | 图表全部用 QPainter 手绘，零额外依赖 |
| 可选 | Visual Studio / CLion | 只用 Qt Creator 就够；报告里写的其它 IDE 均可 |

> **下载 Qt 的方法（二选一）：**
> 1. **官方在线安装器**：访问 <https://www.qt.io/download-qt-installer>（或 <https://download.qt.io/>），下载 Qt Online Installer，登录（免费注册）后勾选一个 Qt 版本（如 `Qt 6.7.x`）下的 `MinGW` 或 `MSVC` 组件 + `Qt Creator`。
> 2. **国内镜像（更快）**：用清华源等镜像站下载在线安装器，例如 <https://mirrors.tuna.tsinghua.edu.cn/qt/>。
>
> 安装时 **组件勾选建议**：`Qt 6.x → MinGW 64-bit`（或 MSVC）+ `Qt → Qt Creator`；`Qt 模块`里确保有 `Qt Widgets`、`Qt SQL`（一般默认包含）。安装后 Qt Creator 会自动检测编译器。

---

## 三、需要插入（额外）组件吗？

**不需要任何第三方库或额外组件。** 本项目只依赖 Qt 官方自带的两样东西：

1. **Qt Widgets** —— 做界面和控件；
2. **Qt SQL（QSQLITE 驱动）** —— 操作 SQLite 数据库，Qt 内置。

图表（环形图、柱状图、折线图）没有用 Qt Charts 模块，而是用 `QPainter` 直接画，避免学生多装一个模块。

---

## 四、运行步骤（Qt Creator 版，最简单）

1. 打开 **Qt Creator** → 菜单 **File → Open File or Project…**
2. 选择 `qt/CMakeLists.txt`（或 `qt/Ledger.pro`），按提示选择编译套件（Kit，即前面装的 Qt 版本），点 **Configure Project**。
3. 点击左下角绿色 **▶ Run**（运行）按钮。
4. 程序启动后：
   - 首次运行会在**程序所在目录**生成 `ledger.db`（SQLite 数据文件），并写入默认分类。
   - 顶部可切换月份；点「＋ 记一笔」新增记录；左侧四个菜单切换页面。

> **Qt 5 用户注意**：用 `Ledger.pro`（qmake）打开即可；CMakeLists.txt 已写成 Qt5/Qt6 通用，直接用也没问题。

### 命令行编译（可选）
```bash
cd qt
mkdir build && cd build
cmake ..          # 或 cmake .. -G "MinGW Makefiles"
cmake --build .
./Ledger          # Windows 下为 Ledger.exe
```

---

## 五、先预览界面（不用装任何东西）

直接 **双击打开 `preview.html`**（用 Chrome / Edge 均可），即可看到完整界面并操作：

- 左侧四个页面：**首页 / 记账明细 / 统计分析 / 设置**；
- 首页：本月收入/支出/结余三张卡片、分类支出环形图、月度预算进度条、最近记录；
- 记账明细：按月份/类型/分类/关键词筛选 + 排序 + 增删改；
- 统计分析：近 6 个月收支柱状图、本月分类环形图、每日支出趋势、分类明细；
- 设置：分类管理、预算设置、导出 CSV、备份/恢复、清空数据。

原型数据保存在浏览器 localStorage，预置了 2026 年 7–12 月的示例数据（正好对应报告附录 B 的测试数据）。**桌面版的界面、配色、布局与它完全一致**，方便你对照预览后告诉我哪里要改。

---

## 六、已实现功能（对照报告大纲）

| 报告章节 | 功能 | 实现位置 |
|---|---|---|
| 5.2.1 记账管理 | 新增/修改/删除/查看记录，金额>0、日期、分类校验 | `RecordDialog` + `RecordDao` |
| 5.2.2 查询筛选 | 按月份/类型/分类/关键词 + 按日期/金额排序 | `RecordPage` + `RecordDao::filter` |
| 5.2.3 统计分析 | 月度收支结余、分类占比、每日趋势、预算超支提醒 | `StatisticPage` + `RecordDao` 统计函数 |
| 5.2.4 分类管理 | 查看/新增/删除分类，删除前检查是否被账单使用 | `SettingsPage` + `CategoryDao` |
| 5.2.5 数据管理 | SQLite 持久化、CSV 导出（含 BOM）、JSON 备份/恢复、清空二次确认 | `SettingsPage` + `Database` |
| 6.1 三层架构 | 界面层 / 业务逻辑层 / 数据访问层 | `pages/widgets` / `models` / `database` |

---

## 七、关键实现说明（写报告可直接引用）

- **数据持久化**：SQLite 三张表 `records` / `categories` / `budgets`，DAO 层用 `QSqlQuery` 的预编译语句（`?` 占位 + `addBindValue`）防注入。
- **多条件筛选**：动态拼接 `WHERE 1=1 … AND substr(date,1,7)=? …` 组合条件。
- **日期判断**：日期统一存成 `yyyy-MM-dd`，取 `substr(date,1,7)` 即年月，直接比较。
- **分类汇总**：SQL `GROUP BY category` + 排序得到「分类 → 金额」。
- **图表**：`QPainter::drawArc` 画环形图、`QPainterPath` 画圆角柱状图、`QLinearGradient` 填充折线图面积。
- **CSV 中文乱码**：导出时在文件头写入 UTF-8 BOM（`\uFEFF`），Excel 可正确识别中文。
- **金额精度**：数据库用 `REAL`，显示用 `QLocale` 保留两位小数（`¥1,234.50`）。

---

## 八、常见问题

1. **打开 CMakeLists 提示找不到 Qt** → Qt Creator 里先配置好 Kit（工具 → 选项 → Kits 里选择已装的 Qt 版本与编译器）。
2. **中文显示乱码** → 源码文件都是 UTF-8 编码；若在较旧环境，请确保编译器默认 UTF-8，或改用 qmake 工程。
3. **想改配色/圆角** → 直接编辑 `resources/style.qss`，改完重新运行即可。
4. **数据在哪** → 程序目录下的 `ledger.db`，删除它即可重置全部数据。

---

## 九、参考的开源项目

- [Citazzz/QtMyMoneyBook](https://github.com/Citazzz/QtMyMoneyBook) —— 经典 Qt 记账本
- [Xxdd-dxx/Cpp-Finance-Ledger](https://github.com/Xxdd-dxx/Cpp-Finance-Ledger) —— 专业的 Qt(C++) 记账系统，现代响应式 UI
- [gyeongseo05/AdvancedFinanceManager](https://github.com/gyeongseo05/AdvancedFinanceManager)
- [muzammil5539/QT-Expense-Application](https://github.com/muzammil5539/QT-Expense-Application)

---

## 十、桌面版新增功能（多语言 / 主题 / 分类图标）

`qt/` 桌面版现在也支持（与网页版功能对齐）：

- **多语言**：顶栏下拉或「设置 → 外观与语言」在 简体中文 / 繁體中文 / English 间切换，界面即时更新并记忆选择。
- **主题**：顶栏按钮或设置页在 深色 / 浅色 / 跟随系统 间切换，切换后图表同步换色。
- **分类图标**：10 个内联矢量图标，显示在「记一笔」分类选择、明细表格、首页占比图例、统计分类明细、设置页分类标签；新增分类时可从图标下拉选择。

代码位置：`src/extras.h`（语言 / 设置 / 主题 / 图标接口），实现分散在 `src/models.cpp` 与 `src/widgets.cpp`；浅色样式在 `resources/style_light.qss`（深色仍是 `resources/style.qss`）。

数据兼容：`categories` 表新增 `icon` 列，启动时会对旧数据库自动执行 `ALTER TABLE` 补列并填入默认图标；原有记录、分类、预算不受影响。语言与主题保存在 Windows 注册表（Qt 的 QSettings，组织名 Ledgerly）。

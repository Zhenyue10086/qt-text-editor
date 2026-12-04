# 医院诊疗信息管理系统（实验三）

Qt 6 + Qt SQL + Model/View 实现的医院诊疗信息管理程序，对应《Qt 应用程序开发》实验三
“QtSQL 数据库模块与 View-Model 结构的使用”。

界面使用 `QMainWindow + QToolBar + QStackedWidget` 组织：登录页、欢迎页、患者管理、
医生管理、科室管理、操作记录共 6 个页面；工具栏控件全部由代码创建（返回按钮、标题、
开发者学号姓名、当前用户、退出登录）。

## 功能

- 登录校验：SQLite 中保存 SHA-256 密码摘要，错误凭据在界面上给出明确提示
- 患者管理：列表显示、按姓名/身份证/手机号模糊查询、新增、修改、删除
- 数据校验：姓名、身份证（18 位校验码）、手机号格式、身份证唯一性、必填项
- 自定义代理：性别列以彩色标签显示，双击/再次单击后使用下拉框编辑
- 医生管理：`QSqlRelationalTableModel` 关联科室，表格内直接下拉修改科室
- 科室管理：新增 / 删除；被医生引用的科室受外键约束保护，不允许删除
- 操作记录：登录、增删改查写入 `History` 表，按时间倒序展示
- 界面展示开发者姓名与学号：陈文灏 2024414290304

## 构建

要求 Qt 6（Widgets + Sql 模块）与 MinGW/MSVC 编译器。

```bash
qmake hospital.pro
mingw32-make -j8        # Windows MinGW；Linux/macOS 使用 make
```

生成的可执行文件位于构建目录，首次运行会在可执行文件同目录创建 `hospital.db`
并写入示例数据（管理员 `admin / 123456`、5 个科室、5 名医生、8 名患者）。

也可以指定数据库文件位置：

```bash
hospital.exe --db D:/data/hospital.db
```

## 目录结构

| 文件 | 说明 |
|------|------|
| main.cpp | 程序入口、命令行参数、数据库连接失败提示、Qt 中文翻译 |
| database.h/.cpp | 数据库单例：建表、初始化数据、登录校验、操作日志、统计查询 |
| mainwindow.h/.cpp | 主窗口：代码化工具栏、QStackedWidget 页面导航、登录态管理 |
| loginpage.h/.cpp | 登录页与注册对话框 |
| homepage.h/.cpp | 欢迎页，四个功能入口 |
| patientpage.h/.cpp | 患者列表（QSqlTableModel）、查询、增删改 |
| patientdialog.h/.cpp | 患者新增/编辑对话框及字段校验（含身份证校验码） |
| sexdelegate.h/.cpp | 性别列自定义代理（彩色标签 + 下拉编辑） |
| doctorpage.h/.cpp | 医生管理（QSqlRelationalTableModel + QSqlRelationalDelegate） |
| departmentpage.h/.cpp | 科室管理，演示外键约束拒绝删除 |
| historypage.h/.cpp | 操作记录（QSqlQueryModel 连接查询） |
| schema.sql | 建表脚本，与程序内建表语句一致 |

## 运行截图

`screenshots/` 目录按操作顺序保存了运行截图（登录、异常、增删改查、外键约束、
数据库连接失败、Git 日志与数据库核对等），`docs/er_diagram.png` 为数据库 ER 图，
`docs/实验三录屏操作指南.md` 为测试视频的录制脚本与操作步骤。

## 测试账号

- 用户名：`admin`
- 密码：`123456`

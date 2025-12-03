## PharmQCS 项目说明（MVC 重构版）

### 一、项目概览

- **名称**：PharmQCS（药品质检系统）
- **类型**：基于 Qt 的 Windows 桌面应用
- **用途**：制药行业的质量检测与生产过程辅助，支持触摸屏全屏操作
- **技术栈**：
  - C++17
  - Qt 6（core、gui、widgets、sql、printsupport、serialbus、pdf 等模块）
  - Visual Studio + Qt VS Tools（`PharmQCS.sln` / `PharmQCS.vcxproj`）

### 二、构建与运行

- 打开 `PharmQCS.sln`（VS 2022，x64，Qt 6 环境已配置）
- 选择配置：
  - Debug | x64
  - Release | x64
- 直接编译并运行主项目 `PharmQCS`

命令行构建示例（在 VS 开发者命令行里）：

```bash
msbuild PharmQCS.sln /p:Configuration=Debug /p:Platform=x64
msbuild PharmQCS.sln /p:Configuration=Release /p:Platform=x64
```

### 三、总体架构：MVC + 分层目录

项目按 **MVC 模式 + 功能模块** 进行组织：

- `MVC/`：MVC 基类
  - `BaseModel`：所有数据模型的基类（继承自 `QObject`）
  - `BaseView`：所有视图类的通用基类（继承自 `QWidget`）
  - `BaseController`：控制器基类（继承自 `QObject`）

- `Controllers/`：控制器层
  - `ApplicationController`：应用启动流程（授权 → 数据库 → 登录 → 主窗口）
  - `KeyboardEventFilter`：虚拟键盘的事件过滤器（控制器层处理输入逻辑）

- `Models/`：模型与工具层（不依赖具体 UI）
  - `Models/Auth/`
    - `DatabaseManager`：SQLite 数据库管理、用户与权限、登录验证
    - `DeviceLock`：设备锁与授权码验证（Windows 注册表 + 硬件信息）
  - `Models/Comm/`
    - `ModbusTcpClient`：与 PLC 的 Modbus TCP 通讯封装
  - `Models/Hardware/`
    - `HardwareAddressMapping`：PLC 地址映射常量（M 区、D 区等）

- `Views/`：纯 UI 视图层（Qt Widgets，只包含界面逻辑）
  - `Views/Shell/`
    - `PharmQCS`：主窗口（`QMainWindow`），负责：
      - 顶部导航（主菜单 / 子页返回）
      - 中间状态栏（用户、版本、模式、连接状态等）
      - 下方 `QStackedWidget` 页面切换
  - `Views/Main/`
    - `MainPage`：主页 / 生产主界面（连接 PLC、显示实时数据、配方入口）
  - `Views/Auth/`
    - `LoginDialog`：登录对话框，依赖 `DatabaseManager` 做身份验证
    - `LicenseDialog`：授权对话框，依赖 `DeviceLock` 判断是否已授权
  - `Views/Recipes/`
    - `RecipePage`：配方编辑页面（含大量 `CollapsibleBox` 折叠面板）
    - `RecipeListPage`：配方列表管理页面
    - `RecipeListDialog`：弹出的配方选择对话框
  - `Views/Settings/`
    - `SettingsPage`：系统设置页面（运行模式、账号权限、PLC 连接参数等）
  - `Views/Users/`
    - `UserPage`：用户与角色管理页面（用户列表、角色分配等）
  - `Views/Printing/`
    - `PrintPage`：打印相关界面
    - `PdfMultiPagView`：PDF 浏览/打印组件封装
    - `ReportPage`：各类报表（当前批次、批次记录、报警记录等）
  - `Views/Common/`
    - `CollapsibleBox`：通用折叠面板控件（大量用于设置/配方界面）
    - `VirtualKeyboard`：屏幕软键盘

### 四、主流程（启动到主界面）

1. **程序入口**：`main.cpp`
   - 创建 `QApplication`
   - 创建 `ApplicationController`
   - 调用 `controller.run(app)`

2. **应用控制器**：`ApplicationController::run(QApplication&)`
   - `setupVirtualKeyboard()`：安装虚拟键盘事件过滤器（控制器层逻辑）
   - `ensureLicenseIsValid()`：检查授权（`Views/Auth/LicenseDialog` + `Models/Auth/DeviceLock`）
   - `initializeDatabase()`：初始化数据库（`Models/Auth/DatabaseManager`）
   - `authenticateUser()`：显示 `LoginDialog` 完成登录，得到 `UserInfo`
   - 创建 `Views/Shell/PharmQCS` 主窗口，并注入当前 `UserInfo`
   - 调用 `app.exec()` 进入事件循环

3. **主窗口内部导航**：`PharmQCS`
   - 顶部黑色导航栏：根据当前页面动态显示「主菜单按钮」或「返回＋子页快捷按钮」
   - 中间灰色状态栏：显示用户、权限、模式、设备状态等
   - 中央白色区域：`QStackedWidget` 承载 `MainPage` / `RecipePage` / `SettingsPage` / `UserPage` / `ReportPage` 等
   - 默认启动时切到 `MainPage`，并自动触发 PLC 连接逻辑（在 `MainPage` 内封装）

### 五、MVC 设计要点与后续建议

1. **控制器负责业务流程**  
   - 授权、登录、数据库初始化等流程集中在 `ApplicationController` 中，而不是分散在 `main.cpp` 或视图里。
   - 后续可以为某些页面增加专用控制器（例如 `MainPageController` / `RecipeController`），将复杂业务从 UI 代码中抽离出来。

2. **模型层保持与 UI 解耦**
   - 所有数据库和硬件访问逻辑集中在 `Models/` 下，视图通过简单的接口调用模型。
   - 便于后续替换实现（例如从 SQLite 换成网络服务），也更适合编写单元测试。

3. **视图层尽量只处理展示和交互**
   - 视图类主要负责布局、样式和信号槽绑定，将「业务决策」交给控制器或模型。
   - 通用 UI 元素（如 `CollapsibleBox`、`VirtualKeyboard`）统一放在 `Views/Common/` 复用。

4. **测试与扩展**
   - 由于控制器与模型不依赖特定窗口，可以用 QTest / gtest 测试授权、登录、数据库操作等逻辑。
   - 新增页面时，建议：
     1. 在 `Views/<Feature>/` 下创建新的 `QWidget` 子类；
     2. 在 `Views/Shell/PharmQCS` 中注册到 `QStackedWidget` 与导航；
     3. 如有复杂业务，考虑增加对应的 `<PageName>Controller` 或新模型类。

### 六、目录快速一览

- 项目根目录
  - `main.cpp`：程序入口
  - `PharmQCS.sln`：解决方案文件
  - `PharmQCS.vcxproj` / `.filters`：项目与过滤器配置
  - `PharmQCS.ui`：主窗口 UI 描述（Qt Designer）
  - `PharmQCS.qrc`：Qt 资源文件（图片、图标等）
  - `MVC/`：MVC 基类
  - `Controllers/`：控制器
  - `Models/`：数据库、通信、硬件等模型与工具
  - `Views/`：所有 UI 界面与通用控件
  - `tests/`（如存在）：测试相关代码

本 `README.md` 取代原来的 `MVC_REFACTOR.md`、`CLAUDE.md` 和 `文件说明.md`，后续如有架构或目录调整，请优先在这里更新说明。



## PharmQCS MVC 重构说明

本次重构的目标是将项目按照 MVC（Model-View-Controller）架构划分职责，降低 UI、业务逻辑与数据访问之间的耦合，便于后续扩展。

### 目录结构

- `MVC/`：MVC 基类（`BaseModel`、`BaseView`、`BaseController`），用于统一管理生命周期与后续横切能力。
- `Controllers/`：具体控制器实现。目前包含 `ApplicationController`（应用启动流程）与 `KeyboardEventFilter`（虚拟键盘控制）。
- `Models/`：数据/业务模型存放目录。后续将把数据库、设备锁、Modbus 等逐步迁移到此目录并继承 `BaseModel`。
- `Views/`：纯 UI 视图类。现有的 `PharmQCS`、`MainPage` 等 Qt widget 会逐步迁移至该目录，并可选择继承 `BaseView`。

### 当前进度（2025-12）

1. ✅ **视图层整理**：`PharmQCS` 主窗口以及 `MainPage`、`RecipePage`、`SettingsPage`、`LoginDialog` 等所有 UI 组件均已移动到 `Views/` 目录，便于在控制器中统一引用。
2. ✅ **模型层整理**：`DatabaseManager`、`DeviceLock`、`ModbusTcpClient`、`HardwareAddressMapping` 已移动到 `Models/`。其中 `DatabaseManager` 现继承 `BaseModel`，为后续模型生命周期管理铺路。
3. ✅ **工程配置更新**：`PharmQCS.vcxproj` 及 `.filters` 已同步新的目录结构，Qt MOC/QRC/UIC 配置保持可编译。
4. ✅ **控制器引用规范化**：`ApplicationController`、`KeyboardEventFilter` 等控制器现在通过 `Views/...` 与 `Models/...` 进行依赖注入，避免直接耦合到根目录资源。

### 启动流程

```
main.cpp
    ↓
ApplicationController::run()
    ├─ setupVirtualKeyboard()      // 控制器负责安装事件过滤器
    ├─ ensureLicenseIsValid()      // 与授权相关的业务仅存在于 Controller
    ├─ initializeDatabase()        // 创建并初始化模型
    ├─ authenticateUser()          // 调用登录视图
    └─ 创建 PharmQCS 视图并注入 UserInfo
```

该流程确保 main.cpp 只有三行代码，真正的业务决策集中在 Controller 中，以便后续替换实现或编写测试。

### 后续扩展建议

1. **模型层完善**：将 `DatabaseManager`、`DeviceLock`、`ModbusTcpClient` 等移动到 `Models/` 并继承 `BaseModel`，对外提供纯粹的数据 API。
2. **视图层瘦身**：将 `MainPage`、`RecipePage` 中的业务逻辑提取到 `MainPageController`、`RecipeController` 等，视图仅关心 UI 事件与展示。
3. **控制器通信**：引入 `ControllerBus`/`EventBus` 用于跨控制器通信，避免直接互相持有指针。
4. **单元测试**：由于控制器与模型不再依赖具体 UI，可以为授权流程、登录逻辑等编写 QTest 或 gtest 单元测试。

通过以上步骤，项目可以逐步演进至完整的 MVC 架构，而不需要一次性重写所有代码。


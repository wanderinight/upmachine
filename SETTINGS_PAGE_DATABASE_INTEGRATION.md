# 设置页面账号权限数据库集成 - 更改总结

## 概述
已成功将设置页面的账号权限设置从硬编码数据改为从数据库动态加载。

## 更改的文件

### 1. PharmQCS.h
- **更改**: 添加 `DatabaseManager*` 参数到构造函数
- **更改**: 添加 `m_dbManager` 成员变量
```cpp
public:
    PharmQCS(DatabaseManager* dbManager, QWidget* parent = nullptr);
    
private:
    DatabaseManager* m_dbManager; // Database manager pointer
```

### 2. PharmQCS.cpp
- **更改**: 更新构造函数以接收和存储 `DatabaseManager` 指针
- **更改**: 在创建 `SettingsPage` 时传递 `DatabaseManager`
```cpp
PharmQCS::PharmQCS(DatabaseManager* dbManager, QWidget* parent)
    : QMainWindow(parent)
    , m_dbManager(dbManager)
    // ...

// 在 initContentPages() 中:
m_settingsPage = new SettingsPage(m_dbManager, this);
```

### 3. main.cpp
- **更改**: 将 `DatabaseManager` 传递给 `PharmQCS` 构造函数
```cpp
PharmQCS window(&dbManager);
```

### 4. SettingsPage.h
- **新增**: 包含 `DatabaseManager.h`
- **更改**: 构造函数接收 `DatabaseManager*` 参数
- **新增**: `m_dbManager` 成员变量
```cpp
#include "DatabaseManager.h"

public:
    explicit SettingsPage(DatabaseManager* dbManager, QWidget* parent = nullptr);

private:
    DatabaseManager* m_dbManager;
```

### 5. SettingsPage.cpp
- **更改**: 构造函数接收并存储 `DatabaseManager` 指针
- **重要更改**: `loadAccounts()` 函数现在从数据库加载用户数据

#### loadAccounts() 函数的新实现:
```cpp
void SettingsPage::loadAccounts()
{
    if (!m_accountList) return;
    
    // 清空现有列表
    m_accountList->clear();
    
    // 从数据库加载用户列表
    if (m_dbManager) {
        QList<QVariantMap> users = m_dbManager->getUserList();
        
        for (const QVariantMap& user : users) {
            QString username = user["username"].toString();
            QString realName = user["real_name"].toString();
            QString roles = user["roles"].toString();
            
            // 显示格式：用户名 (真实姓名) - 角色
            QString displayText = QString("%1 (%2)").arg(username, realName);
            if (!roles.isEmpty()) {
                displayText += QString(" - %1").arg(roles);
            }
            
            QListWidgetItem* item = new QListWidgetItem(displayText);
            // 存储用户ID以便后续操作
            item->setData(Qt::UserRole, user["id"]);
            m_accountList->addItem(item);
        }
    } else {
        qWarning() << "DatabaseManager is null, cannot load accounts";
    }
    
    // 默认禁用编辑和删除按钮
    if (m_editAccountBtn) m_editAccountBtn->setEnabled(false);
    if (m_deleteAccountBtn) m_deleteAccountBtn->setEnabled(false);
}
```

## 功能说明

### 数据来源
账号权限设置下拉框中的数据现在来自于数据库中的以下表：
- **users** 表：存储用户基本信息（用户名、真实姓名、员工ID等）
- **roles** 表：存储角色信息（角色代码、角色名称、描述）
- **user_roles** 表：用户和角色的关联关系

### 显示格式
用户在列表中的显示格式为：
```
用户名 (真实姓名) - 角色1, 角色2
```

例如：
```
admin (系统管理员) - 企业管理人员
```

### 数据库中的默认角色
根据 `database_schema.sql`，系统包含以下预定义角色：
1. **操作人员** (operator) - 操作D4设备和DB设备
2. **生产主管** (production_supervisor) - 设备监控、调取报告、查看统计等
3. **质量管理人员** (quality_manager) - 设备监控、报告、统计分析等
4. **设备管理人员** (device_manager) - 设备监控、计量校准等
5. **企业管理人员** (enterprise_admin) - 拥有全部功能权限

### 默认用户
系统包含一个默认管理员账户：
- 用户名: `admin`
- 密码: `Admin123!`
- 角色: 企业管理人员

## 后续可能的改进

1. **添加用户功能增强**: 可以在 `onAddAccount()` 中调用 `m_dbManager->addUser()` 来添加新用户
2. **编辑用户功能**: 实现用户信息的编辑功能
3. **删除用户功能**: 实现用户的删除功能（需要权限检查）
4. **角色选择**: 在添加/编辑用户时，可以使用 `m_dbManager->getRoleList()` 获取角色列表供用户选择
5. **搜索功能增强**: 利用 `m_dbManager->getUserList(keyword)` 实现数据库级别的搜索

## 测试建议

1. 启动应用程序并登录
2. 导航到"设置"页面
3. 展开"账号权限设置"面板
4. 验证账号列表显示了数据库中的用户
5. 验证用户信息格式正确（用户名、真实姓名、角色）

## 注意事项

- 确保 `DatabaseManager` 在 `PharmQCS` 创建之前已经初始化
- 所有数据库操作都应该检查 `m_dbManager` 是否为空
- 用户ID存储在 `QListWidgetItem` 的 `UserRole` 数据中，便于后续操作

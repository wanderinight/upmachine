-- =============================================
-- 药品质检系统 - 核心权限管理数据库 (MySQL版本)
-- =============================================

-- 创建并切换到业务数据库（如需修改库名，请统一替换 pharmqcs）
CREATE DATABASE IF NOT EXISTS pharmqcs
  DEFAULT CHARACTER SET utf8mb4
  COLLATE utf8mb4_unicode_ci;
USE pharmqcs;

-- =============================================
-- 1. 角色表 (roles)
-- 定义系统中的所有角色
-- =============================================
CREATE TABLE IF NOT EXISTS roles (
    id INT PRIMARY KEY AUTO_INCREMENT,
    role_code VARCHAR(50) UNIQUE NOT NULL,
    role_name VARCHAR(100) NOT NULL,
    description TEXT,
    is_active TINYINT DEFAULT 1,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    CHECK (role_code != ''),
    CHECK (role_name != ''),
    INDEX idx_roles_active (is_active)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- =============================================
-- 2. 用户表 (users)
-- 存储系统用户基本信息
-- =============================================
CREATE TABLE IF NOT EXISTS users (
    id INT PRIMARY KEY AUTO_INCREMENT,
    username VARCHAR(50) UNIQUE NOT NULL,
    password_hash VARCHAR(255) NOT NULL,
    real_name VARCHAR(100) NOT NULL,
    employee_id VARCHAR(50),
    department VARCHAR(100),
    email VARCHAR(100),
    phone VARCHAR(20),
    is_active TINYINT DEFAULT 1,
    is_locked TINYINT DEFAULT 0,
    failed_login_attempts INT DEFAULT 0,
    last_login DATETIME,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    created_by VARCHAR(50),
    CHECK (username != ''),
    CHECK (password_hash != ''),
    CHECK (real_name != ''),
    CHECK (failed_login_attempts >= 0),
    INDEX idx_users_employee_id (employee_id),
    INDEX idx_users_active (is_active)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- =============================================
-- 3. 权限表 (permissions)
-- 定义系统中所有细粒度权限点
-- =============================================
CREATE TABLE IF NOT EXISTS permissions (
    id INT PRIMARY KEY AUTO_INCREMENT,
    permission_code VARCHAR(100) UNIQUE NOT NULL,
    permission_name VARCHAR(100) NOT NULL,
    module_name VARCHAR(50) NOT NULL,
    description TEXT,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    CHECK (permission_code != ''),
    CHECK (permission_name != ''),
    CHECK (module_name != ''),
    INDEX idx_permissions_module (module_name)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- =============================================
-- 4. 用户角色关联表 (user_roles)
-- 多对多关系:一个用户可以有多个角色
-- =============================================
CREATE TABLE IF NOT EXISTS user_roles (
    id INT PRIMARY KEY AUTO_INCREMENT,
    user_id INT NOT NULL,
    role_id INT NOT NULL,
    assigned_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE,
    FOREIGN KEY (role_id) REFERENCES roles(id) ON DELETE CASCADE,
    UNIQUE(user_id, role_id),
    INDEX idx_user_roles_role (role_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- =============================================
-- 5. 角色权限关联表 (role_permissions)
-- 多对多关系:一个角色拥有多个权限
-- =============================================
CREATE TABLE IF NOT EXISTS role_permissions (
    id INT PRIMARY KEY AUTO_INCREMENT,
    role_id INT NOT NULL,
    permission_id INT NOT NULL,
    granted_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (role_id) REFERENCES roles(id) ON DELETE CASCADE,
    FOREIGN KEY (permission_id) REFERENCES permissions(id) ON DELETE CASCADE,
    UNIQUE(role_id, permission_id),
    INDEX idx_role_permissions_perm (permission_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- =============================================
-- 6. 更改记录表 (change_record)
-- 存储用户对系统所做更改的记录
-- =============================================
CREATE TABLE IF NOT EXISTS change_record (
    id INT PRIMARY KEY AUTO_INCREMENT,
    user_id INT NOT NULL,
    change_time DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    change_type VARCHAR(50) NOT NULL,
    change_details TEXT NOT NULL,
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE,
    CHECK (change_type IN ('控制','更改额定值','更改操作员','更改运行模式','诊断','点动盒','其他')),
    CHECK (change_details != ''),
    INDEX idx_change_record_user (user_id),
    INDEX idx_change_record_time (change_time),
    INDEX idx_change_record_type (change_type)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- =============================================
-- 药片检测记录表(新增)
-- 存储药片的各项检测指标
-- =============================================
CREATE TABLE IF NOT EXISTS tablet_inspection_records (
    id INT PRIMARY KEY AUTO_INCREMENT,
    batch VARCHAR(100) NOT NULL,          -- 批次
    weight DOUBLE,                        -- 重量
    thickness DOUBLE,                     -- 厚度
    diameter DOUBLE,                      -- 直径
    hardness DOUBLE,                      -- 硬度
    record_type VARCHAR(20) DEFAULT 'auto' CHECK(record_type IN ('auto', 'manual', 'debug')), -- 记录类型:auto=自动, manual=手动, debug=调试
    record_time DATETIME DEFAULT CURRENT_TIMESTAMP, -- 记录时间
    INDEX idx_tablet_inspection_batch (batch),
    INDEX idx_tablet_inspection_time (record_time)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;


-- =============================================
-- 初始化数据:角色定义
-- =============================================
INSERT IGNORE INTO roles (role_code, role_name, description) VALUES
('operator', '操作人员', '操作D4设备和DB设备'),
('production_supervisor', '生产主管', '设备监控、调取初始检测记录报告、查看统计分析结果、查看计量校准情况'),
('quality_manager', '质量管理人员', '设备监控、调取初始检测记录报告、查看统计分析结果、调取统计分析结果'),
('device_manager', '设备管理人员', '设备监控、查看计量校准情况'),
('enterprise_admin', '企业管理人员', '拥有全部功能权限');

-- =============================================
-- 初始化数据:权限定义
-- =============================================
INSERT IGNORE INTO permissions (permission_code, permission_name, module_name, description) VALUES
('device.operate.d4', '操作D4设备', 'device_operation', '启动、停止、控制D4设备'),
('device.operate.db', '操作DB设备', 'device_operation', '启动、停止、控制DB设备'),
('device.monitor.view', '查看设备监控', 'device_monitor', '实时查看设备运行状态和参数'),
('device.monitor.control', '控制设备参数', 'device_monitor', '调整设备运行参数'),
('test_record.view', '查看检测记录', 'test_record', '查看历史检测记录'),
('test_record.export', '导出检测报告', 'test_record', '导出检测记录和报告'),
('test_record.delete', '删除检测记录', 'test_record', '删除历史检测记录'),
('statistics.view', '查看统计分析', 'statistics', '查看统计分析结果'),
('statistics.export', '导出统计结果', 'statistics', '导出统计分析数据和图表'),
('statistics.create', '创建统计分析', 'statistics', '创建自定义统计分析任务'),
('calibration.view', '查看校准记录', 'calibration', '查看设备计量校准情况'),
('calibration.add', '添加校准记录', 'calibration', '录入新的校准记录'),
('calibration.edit', '编辑校准记录', 'calibration', '修改校准记录信息'),
('user.view', '查看用户', 'user_management', '查看用户列表和信息'),
('user.add', '添加用户', 'user_management', '创建新用户账号'),
('user.edit', '编辑用户', 'user_management', '修改用户信息'),
('user.delete', '删除用户', 'user_management', '删除用户账号'),
('user.reset_password', '重置密码', 'user_management', '重置用户登录密码'),
('system.settings', '系统设置', 'system', '修改系统配置参数'),
('system.backup', '数据备份', 'system', '执行数据库备份'),
('system.logs', '查看日志', 'system', '查看系统操作日志');

-- =============================================
-- 初始化数据:角色权限分配
-- =============================================
INSERT IGNORE INTO role_permissions (role_id, permission_id)
SELECT 
    (SELECT id FROM roles WHERE role_code = 'operator'),
    id
FROM permissions
WHERE permission_code IN (
    'device.operate.d4',
    'device.operate.db'
);

INSERT IGNORE INTO role_permissions (role_id, permission_id)
SELECT 
    (SELECT id FROM roles WHERE role_code = 'production_supervisor'),
    id
FROM permissions
WHERE permission_code IN (
    'device.monitor.view',
    'test_record.view',
    'test_record.export',
    'statistics.view',
    'calibration.view'
);

INSERT IGNORE INTO role_permissions (role_id, permission_id)
SELECT 
    (SELECT id FROM roles WHERE role_code = 'quality_manager'),
    id
FROM permissions
WHERE permission_code IN (
    'device.monitor.view',
    'test_record.view',
    'test_record.export',
    'statistics.view',
    'statistics.export',
    'statistics.create'
);

INSERT IGNORE INTO role_permissions (role_id, permission_id)
SELECT 
    (SELECT id FROM roles WHERE role_code = 'device_manager'),
    id
FROM permissions
WHERE permission_code IN (
    'device.monitor.view',
    'device.monitor.control',
    'calibration.view',
    'calibration.add',
    'calibration.edit'
);

INSERT IGNORE INTO role_permissions (role_id, permission_id)
SELECT 
    (SELECT id FROM roles WHERE role_code = 'enterprise_admin'),
    id
FROM permissions;

-- =============================================
-- 初始化数据:创建默认管理员用户
-- 用户名: admin
-- 密码: Admin123!
-- Hash: SHA512(QualityControl_Salt_2024_Admin123!_EndSalt)
-- =============================================
INSERT IGNORE INTO users (username, password_hash, real_name, employee_id, department, created_by) 
VALUES (
    'admin', 
    '01d7bd84626b4e00cbdf92bb71d77c1c24d0b3037015703f289c2def144cd5727c16a64b1548fcbdab5b1dbc0797df055b30b5b0f5c962ba93ee97c3c1c1c132',
    '系统管理员',
    'ADMIN001',
    '信息技术部',
    'system'
);

INSERT IGNORE INTO user_roles (user_id, role_id)
SELECT 
    (SELECT id FROM users WHERE username = 'admin'),
    (SELECT id FROM roles WHERE role_code = 'enterprise_admin');


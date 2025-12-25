#include "DatabaseManager.h"
#include <QSettings>
#include <QFile>
#include <QDateTime>

DatabaseManager::DatabaseManager(QObject *parent)
    : BaseModel(parent)
{
}

DatabaseManager::~DatabaseManager()
{
    if (m_database.isOpen()) {
        m_database.close();
    }
}

bool DatabaseManager::initDatabase()
{
    // 防止重复初始化,避免产生同名连接
    if (m_database.isValid() && m_database.isOpen()) {
        qDebug() << "Database already initialized/open.";
        return true;
    }
    
    // 1. Load database configuration from config.ini
    if (!loadDatabaseConfig()) {
        qCritical() << "Failed to load database configuration";
        return false;
    }
    
    // 2. Create/open database connection (MySQL only)
    if (QSqlDatabase::contains(m_connectionName)) {
        m_database = QSqlDatabase::database(m_connectionName);
    } else {
        qDebug() << "Initializing MySQL database connection...";
        m_database = QSqlDatabase::addDatabase("QMYSQL", m_connectionName);
        m_database.setHostName(m_host);
        m_database.setPort(m_port);
        m_database.setDatabaseName(m_dbName);
        m_database.setUserName(m_username);
        m_database.setPassword(m_password);
        
        // Set connection options for MySQL
        // Qt 6 QMYSQL does not accept CLIENT_CHARSET; set charset after open via SET NAMES.
        QString options = QString("MYSQL_OPT_RECONNECT=1;MYSQL_OPT_CONNECT_TIMEOUT=5;CLIENT_INTERACTIVE=1");
        m_database.setConnectOptions(options);
        
        qDebug() << "MySQL Config - Host:" << m_host << "Port:" << m_port 
                 << "Database:" << m_dbName << "User:" << m_username;
    }

    if (!m_database.open()) {
        qCritical() << "Database open failed:" << m_database.lastError().text();
        QMessageBox::critical(nullptr, "Database Connection Error",
            QString("Failed to connect to database:\n%1\n\nPlease check:\n"
                    "1. MySQL service is running\n"
                    "2. Database '%2' exists\n"
                    "3. Username/password are correct\n"
                    "4. Qt MySQL driver is installed")
                .arg(m_database.lastError().text())
                .arg(m_dbName));
        return false;
    }

    qDebug() << "Database opened successfully";

    // Apply charset after opening the connection
    if (!m_charset.isEmpty()) {
        QSqlQuery charsetQuery(m_database);
        const QString setNames = QString("SET NAMES %1").arg(m_charset);
        if (!charsetQuery.exec(setNames)) {
            qWarning() << "Failed to set charset with SET NAMES:" << charsetQuery.lastError().text();
        }
    }

    // Schema creation is no longer performed automatically. Ensure the target
    // database already exists and has the required tables before running.

    return true;
}

bool DatabaseManager::ensureDatabase()
{
    if (!m_database.isValid()) {
        qWarning() << "Database invalid, attempting re-init.";
        return initDatabase();
    }
    if (!m_database.isOpen()) {
        qWarning() << "Database closed, reopening...";
        if (!m_database.open()) {
            qCritical() << "Reopen database failed:" << m_database.lastError().text();
            return false;
        }
    }
    return true;
}

bool DatabaseManager::loadDatabaseConfig()
{
    QString configPath = QCoreApplication::applicationDirPath() + "/config.ini";
    
    if (!QFile::exists(configPath)) {
        qWarning() << "Config file not found:" << configPath;
        qWarning() << "Using default MySQL configuration (localhost:3306, user:root)";
        m_host = "localhost";
        m_port = 3306;
        m_dbName = "pharmqcs";
        m_username = "root";
        m_password = "";
        m_charset = "utf8mb4";
        return true;
    }
    
    QSettings settings(configPath, QSettings::IniFormat);
    // Qt 6 defaults to UTF-8 for INI files, setIniCodec is removed
    // settings.setIniCodec("UTF-8");
    
    // Read database type (Optional check, but we only support MySQL now)
    QString dbType = settings.value("Database/Type", "MYSQL").toString().toUpper();
    
    // Read MySQL configuration
    m_host = settings.value("Database/Host", "localhost").toString();
    m_port = settings.value("Database/Port", 3306).toInt();
    m_dbName = settings.value("Database/DatabaseName", "pharmqcs").toString();
    m_username = settings.value("Database/Username", "root").toString();
    m_password = settings.value("Database/Password", "").toString();
    m_charset = settings.value("Database/CharacterSet", "utf8mb4").toString();
    
    qDebug() << "Loaded MySQL configuration from" << configPath;
    
    return true;
}


bool DatabaseManager::validateUser(const QString &username, const QString &password, UserInfo &userInfo)
{
    // 确保数据库连接有效
    if (!ensureDatabase()) {
        qCritical() << "Database connection failed, cannot validate user";
        return false;
    }

    QSqlQuery query(m_database);

    // Query user basic information
    query.prepare(R"(
        SELECT u.id, u.username, u.real_name, u.employee_id, u.department,
               u.password_hash, u.is_active, u.is_locked, 
               u.failed_login_attempts, u.last_login
        FROM users u
        WHERE u.username = ?
    )");
    query.addBindValue(username);

    if (!query.exec()) {
        qCritical() << "Query user failed:" << query.lastError().text();
        return false;
    }

    if (!query.next()) {
        qWarning() << "User does not exist:" << username;
        return false;
    }

    // Read user information
    userInfo.id = query.value(0).toInt();
    userInfo.username = query.value(1).toString();
    userInfo.realName = query.value(2).toString();
    userInfo.employeeId = query.value(3).toString();
    userInfo.department = query.value(4).toString();
    QString storedHash = query.value(5).toString();
    userInfo.isActive = query.value(6).toBool();
    userInfo.isLocked = query.value(7).toBool();
    userInfo.failedAttempts = query.value(8).toInt();
    userInfo.lastLogin = query.value(9).toString();

    // Check account status
    if (!userInfo.isActive) {
        qWarning() << "Account disabled:" << username;
        return false;
    }

    if (userInfo.isLocked) {
        qWarning() << "Account locked:" << username;
        return false;
    }

    if (userInfo.failedAttempts >= 5) {
        // Lock account
        query.prepare("UPDATE users SET is_locked = 1 WHERE id = ?");
        query.addBindValue(userInfo.id);
        query.exec();
        qWarning() << "Too many failed login attempts, account locked:" << username;
        return false;
    }

    // Verify password
    if (!verifyPassword(password, storedHash)) {
        qWarning() << "Password incorrect:" << username;
        handleFailedLogin(username);
        return false;
    }

    // Query user roles
    query.prepare(R"(
        SELECT r.role_code, r.role_name
        FROM user_roles ur
        JOIN roles r ON ur.role_id = r.id
        WHERE ur.user_id = ? AND r.is_active = 1
    )");
    query.addBindValue(userInfo.id);

    if (query.exec()) {
        while (query.next()) {
            userInfo.roles.append(query.value(0).toString());
            userInfo.roleNames.append(query.value(1).toString());
        }
    }

    // Login successful
    updateLastLogin(userInfo.id);
    resetFailedAttempts(username);

    qDebug() << "User login successful:" << username 
             << "Roles:" << userInfo.roleNames.join(", ");

    return true;
}

bool DatabaseManager::checkPermission(int userId, const QString &permissionCode)
{
    QSqlQuery query(m_database);

    query.prepare(R"(
        SELECT COUNT(*) 
        FROM user_roles ur
        JOIN role_permissions rp ON ur.role_id = rp.role_id
        JOIN permissions p ON rp.permission_id = p.id
        WHERE ur.user_id = ? AND p.permission_code = ?
    )");
    query.addBindValue(userId);
    query.addBindValue(permissionCode);

    if (!query.exec() || !query.next()) {
        return false;
    }

    return query.value(0).toInt() > 0;
}

QStringList DatabaseManager::getUserPermissions(int userId)
{
    QStringList permissions;
    QSqlQuery query(m_database);

    query.prepare(R"(
        SELECT DISTINCT p.permission_code
        FROM user_roles ur
        JOIN role_permissions rp ON ur.role_id = rp.role_id
        JOIN permissions p ON rp.permission_id = p.id
        WHERE ur.user_id = ?
    )");
    query.addBindValue(userId);

    if (query.exec()) {
        while (query.next()) {
            permissions.append(query.value(0).toString());
        }
    }

    return permissions;
}

bool DatabaseManager::addUser(const QString &username, const QString &password,
                             const QString &realName, const QString &employeeId,
                             const QList<int> &roleIds, const QString &createdBy)
{
    QSqlQuery query(m_database);

    // Begin transaction
    m_database.transaction();

    // 1. Insert user
    query.prepare(R"(
        INSERT INTO users (username, password_hash, real_name, employee_id, created_by)
        VALUES (?, ?, ?, ?, ?)
    )");
    query.addBindValue(username);
    query.addBindValue(hashPassword(password));
    query.addBindValue(realName);
    query.addBindValue(employeeId);
    query.addBindValue(createdBy);

    if (!query.exec()) {
        qCritical() << "Add user failed:" << query.lastError().text();
        m_database.rollback();
        return false;
    }

    int userId = query.lastInsertId().toInt();

    // 2. Assign roles
    for (int roleId : roleIds) {
        query.prepare("INSERT INTO user_roles (user_id, role_id) VALUES (?, ?)");
        query.addBindValue(userId);
        query.addBindValue(roleId);

        if (!query.exec()) {
            qCritical() << "Assign role failed:" << query.lastError().text();
            m_database.rollback();
            return false;
        }
    }

    // Commit transaction
    m_database.commit();
    qDebug() << "User added successfully:" << username;
    return true;
}

bool DatabaseManager::assignUserRole(int userId, int roleId)
{
    QSqlQuery query(m_database);
    // Use INSERT IGNORE for MySQL
    QString sql = "INSERT IGNORE INTO user_roles (user_id, role_id) VALUES (?, ?)";
    query.prepare(sql);
    query.addBindValue(userId);
    query.addBindValue(roleId);

    if (!query.exec()) {
        qCritical() << "Assign user role failed:" << query.lastError().text();
        return false;
    }

    return true;
}

bool DatabaseManager::removeUserRole(int userId, int roleId)
{
    QSqlQuery query(m_database);
    query.prepare("DELETE FROM user_roles WHERE user_id = ? AND role_id = ?");
    query.addBindValue(userId);
    query.addBindValue(roleId);

    if (!query.exec()) {
        qCritical() << "Remove user role failed:" << query.lastError().text();
        return false;
    }

    return true;
}

QList<QVariantMap> DatabaseManager::getRoleList()
{
    return searchRoles("");
}

QList<QVariantMap> DatabaseManager::searchRoles(const QString &keyword)
{
    QList<QVariantMap> roles;
    QSqlQuery query(m_database);

    QString sql = "SELECT id, role_code, role_name, description FROM roles WHERE is_active = 1";

    if (!keyword.isEmpty()) {
        sql += " AND (role_code LIKE ? OR role_name LIKE ? OR description LIKE ?)";
    }

    query.prepare(sql);

    if (!keyword.isEmpty()) {
        QString searchPattern = "%" + keyword + "%";
        query.addBindValue(searchPattern);
        query.addBindValue(searchPattern);
        query.addBindValue(searchPattern);
    }

    if (query.exec()) {
        while (query.next()) {
            QVariantMap role;
            role["id"] = query.value(0).toInt();
            role["role_code"] = query.value(1).toString();
            role["role_name"] = query.value(2).toString();
            role["description"] = query.value(3).toString();
            roles.append(role);
        }
    }

    return roles;
}

QList<QVariantMap> DatabaseManager::getUserList(const QString &keyword)
{
    QList<QVariantMap> users;
    QSqlQuery query(m_database);

    QString sql = R"(
        SELECT u.id, u.username, u.real_name, u.employee_id, u.department,
               u.is_active, u.is_locked, u.last_login,
               GROUP_CONCAT(r.role_name, ', ') as roles
        FROM users u
        LEFT JOIN user_roles ur ON u.id = ur.user_id
        LEFT JOIN roles r ON ur.role_id = r.id AND r.is_active = 1
    )";

    if (!keyword.isEmpty()) {
        sql += " WHERE (u.username LIKE ? OR u.real_name LIKE ? OR u.employee_id LIKE ? OR u.department LIKE ?)";
    }

    sql += " GROUP BY u.id ORDER BY u.username";

    query.prepare(sql);

    if (!keyword.isEmpty()) {
        QString searchPattern = "%" + keyword + "%";
        query.addBindValue(searchPattern);
        query.addBindValue(searchPattern);
        query.addBindValue(searchPattern);
        query.addBindValue(searchPattern);
    }

    if (query.exec()) {
        while (query.next()) {
            QVariantMap user;
            user["id"] = query.value(0).toInt();
            user["username"] = query.value(1).toString();
            user["real_name"] = query.value(2).toString();
            user["employee_id"] = query.value(3).toString();
            user["department"] = query.value(4).toString();
            user["is_active"] = query.value(5).toBool();
            user["is_locked"] = query.value(6).toBool();
            user["last_login"] = query.value(7).toString();
            user["roles"] = query.value(8).toString();
            users.append(user);
        }
    } else {
        qCritical() << "Query user list failed:" << query.lastError().text();
    }

    return users;
}

bool DatabaseManager::backupDatabase(const QString &backupPath)
{
    Q_UNUSED(backupPath);
    // File copy backup is not supported for MySQL
    // TODO: Implement mysqldump or similar solution
    qWarning() << "Backup not supported for MySQL database via file copy";
    return false;
}

QString DatabaseManager::getDatabasePath() const
{
    return ""; // File path not applicable for MySQL
}

QString DatabaseManager::hashPassword(const QString &password)
{
    // Use SHA512 + custom salt
    QString saltedPassword = "QualityControl_Salt_2024_" + password + "_EndSalt";
    QByteArray hash = QCryptographicHash::hash(
        saltedPassword.toUtf8(),
        QCryptographicHash::Sha512
    );
    return hash.toHex();
}

bool DatabaseManager::verifyPassword(const QString &inputPassword, const QString &storedHash)
{
    return hashPassword(inputPassword) == storedHash;
}

void DatabaseManager::updateLastLogin(int userId)
{
    QSqlQuery query(m_database);
    // Use NOW() for MySQL
    QString sql = "UPDATE users SET last_login = NOW() WHERE id = ?";
    query.prepare(sql);
    query.addBindValue(userId);
    query.exec();
}

void DatabaseManager::handleFailedLogin(const QString &username)
{
    QSqlQuery query(m_database);
    query.prepare("UPDATE users SET failed_login_attempts = failed_login_attempts + 1 WHERE username = ?");
    query.addBindValue(username);
    query.exec();
}

void DatabaseManager::resetFailedAttempts(const QString &username)
{
    QSqlQuery query(m_database);
    query.prepare("UPDATE users SET failed_login_attempts = 0 WHERE username = ?");
    query.addBindValue(username);
    query.exec();
}

QList<QVariantMap> DatabaseManager::getChangeLog(const QString &startDate, const QString &endDate,
                                                 const QString &userName, const QString &changeType)
{
    QList<QVariantMap> logs;
    QSqlQuery query(m_database);
    QString sql = R"(
        SELECT id, user_id, change_time, change_type, change_details
        FROM change_record WHERE 1=1
    )";
    QStringList conditions; QList<QVariant> binds;
    if (!startDate.isEmpty()) { conditions << "DATE(change_time) >= DATE(?)"; binds << startDate; }
    if (!endDate.isEmpty()) { conditions << "DATE(change_time) <= DATE(?)"; binds << endDate; }
    // change_record 表没有 user_name 字段，所以忽略 userName 条件（或基于 user_id 过滤，此处占位跳过）
    if (!changeType.isEmpty() && changeType != "全部") { conditions << "change_type = ?"; binds << changeType; }
    for (auto &c : conditions) sql += " AND " + c; sql += " ORDER BY change_time DESC LIMIT 1000";
    query.prepare(sql); for (auto &b : binds) query.addBindValue(b);
    if (query.exec()) {
        while (query.next()) {
            QVariantMap m; m["id"] = query.value(0); m["user_id"] = query.value(1);
            m["change_time"] = query.value(2); m["change_type"] = query.value(3);
            m["change_details"] = query.value(4);
            logs << m;
        }
    }
    return logs;
}

bool DatabaseManager::insertChangeLog(int userId, const QString &changeType, const QString &changeDetails)
{
    // Ensure database connection is valid
    if (!ensureDatabase()) {
        qCritical() << "Database connection failed, cannot insert change log";
        return false;
    }

    QSqlQuery query(m_database);
    
    // Insert change log (change_time has default value CURRENT_TIMESTAMP in database schema)
    query.prepare(R"(
        INSERT INTO change_record (user_id, change_type, change_details)
        VALUES (?, ?, ?)
    )");
    query.addBindValue(userId);
    query.addBindValue(changeType);
    query.addBindValue(changeDetails);

    if (!query.exec()) {
        qCritical() << "Insert change log failed:" << query.lastError().text();
        return false;
    }

    qDebug() << "Change log added: user_id=" << userId 
             << "type=" << changeType 
             << "details=" << changeDetails;
    return true;
}

bool DatabaseManager::insertTabletInspectionRecord(const QString &batch, double weight, double thickness, 
                                                    double diameter, double hardness, 
                                                    const QString &recordType)
{
    // Ensure database connection is valid
    if (!ensureDatabase()) {
        qCritical() << "Database connection failed, cannot insert tablet inspection record";
        return false;
    }

    QSqlQuery query(m_database);

    // Begin transaction
    m_database.transaction();

    // Insert record (record_time has default value in database schema)
    query.prepare(R"(
        INSERT INTO tablet_inspection_records (batch, weight, thickness, diameter, hardness, record_type)
        VALUES (?, ?, ?, ?, ?, ?)
    )");
    query.addBindValue(batch);
    query.addBindValue(weight);
    query.addBindValue(thickness);
    query.addBindValue(diameter);
    query.addBindValue(hardness);
    query.addBindValue(recordType);

    if (!query.exec()) {
        qCritical() << "Add tablet inspection record failed:" << query.lastError().text();
        m_database.rollback();
        return false;
    }

    // Commit transaction
    m_database.commit();
    qDebug() << "Tablet inspection record added successfully for batch:" << batch 
             << "type:" << recordType;
    return true;
}

QList<QVariantMap> DatabaseManager::getInspectionRecordsByTimeRange(const QString &batch,
                                                                     const QDateTime &startTime,
                                                                     const QDateTime &endTime,
                                                                     const QString &recordType)
{
    QList<QVariantMap> records;
    
    if (!ensureDatabase()) {
        qWarning() << "[DB] ensureDatabase failed, cannot query inspection records";
        return records;
    }
    
    QSqlQuery query(m_database);
    QString sql = R"(
        SELECT id, batch, weight, thickness, diameter, hardness, record_time, record_type
        FROM tablet_inspection_records
        WHERE batch = ? 
          AND record_time >= ? 
          AND record_time <= ?
    )";
    
    // 如果指定了记录类型，添加过滤条件
    if (!recordType.isEmpty()) {
        sql += " AND record_type = ?";
    }
    
    sql += " ORDER BY record_time ASC";
    
    query.prepare(sql);
    query.addBindValue(batch);
    query.addBindValue(startTime.toString("yyyy-MM-dd HH:mm:ss"));
    query.addBindValue(endTime.toString("yyyy-MM-dd HH:mm:ss"));
    
    if (!recordType.isEmpty()) {
        query.addBindValue(recordType);
    }
    
    if (!query.exec()) {
        qWarning() << "[DB] Query inspection records failed:" << query.lastError().text();
        return records;
    }
    
    while (query.next()) {
        QVariantMap record;
        record["id"] = query.value(0).toInt();
        record["batch"] = query.value(1).toString();
        record["weight"] = query.value(2).toDouble();
        record["thickness"] = query.value(3).toDouble();
        record["diameter"] = query.value(4).toDouble();
        record["hardness"] = query.value(5).toDouble();
        record["record_time"] = query.value(6).toString();
        record["record_type"] = query.value(7).toString();
        records.append(record);
    }
    
    qDebug() << "[DB] Found" << records.size() << "inspection records for batch:" << batch
             << "from" << startTime.toString("yyyy-MM-dd HH:mm:ss")
             << "to" << endTime.toString("yyyy-MM-dd HH:mm:ss");
    
    return records;
}

QDateTime DatabaseManager::getLastSystemBootTime()
{
    if (!ensureDatabase()) {
        qWarning() << "[DB] ensureDatabase failed, cannot get last system boot time";
        return QDateTime();
    }
    
    QSqlQuery query(m_database);
    
    // 查询最近一次系统开机记录
    query.prepare(R"(
        SELECT change_time 
        FROM change_record 
        WHERE change_type = '控制' 
          AND change_details LIKE '系统开机%'
        ORDER BY change_time DESC 
        LIMIT 1
    )");
    
    if (!query.exec()) {
        qWarning() << "[DB] Query last system boot time failed:" << query.lastError().text();
        return QDateTime();
    }
    
    if (query.next()) {
        QDateTime bootTime = query.value(0).toDateTime();
        qDebug() << "[DB] Last system boot time:" << bootTime.toString("yyyy-MM-dd HH:mm:ss");
        return bootTime;
    }
    
    qDebug() << "[DB] No system boot record found";
    return QDateTime();
}

QList<QVariantMap> DatabaseManager::getInspectionRecordsForReport(const QDateTime &startTime, 
                                                                   const QDateTime &endTime)
{
    QList<QVariantMap> records;
    
    if (!ensureDatabase()) {
        qWarning() << "[DB] ensureDatabase failed, cannot get inspection records for report";
        return records;
    }
    
    QSqlQuery query(m_database);
    
    // 查询指定时间范围内的所有检测记录，按时间倒序排列
    query.prepare(R"(
        SELECT id, batch, weight, thickness, diameter, hardness, record_time, record_type
        FROM tablet_inspection_records
        WHERE record_time >= ? AND record_time <= ?
        ORDER BY record_time DESC
    )");
    query.addBindValue(startTime.toString("yyyy-MM-dd HH:mm:ss"));
    query.addBindValue(endTime.toString("yyyy-MM-dd HH:mm:ss"));
    
    if (!query.exec()) {
        qWarning() << "[DB] Query inspection records for report failed:" << query.lastError().text();
        return records;
    }
    
    while (query.next()) {
        QVariantMap record;
        record["id"] = query.value(0).toInt();
        record["batch"] = query.value(1).toString();
        record["weight"] = query.value(2).toDouble();
        record["thickness"] = query.value(3).toDouble();
        record["diameter"] = query.value(4).toDouble();
        record["hardness"] = query.value(5).toDouble();
        record["record_time"] = query.value(6).toDateTime();
        record["record_type"] = query.value(7).toString();
        records.append(record);
    }
    
    qDebug() << "[DB] Found" << records.size() << "inspection records for report"
             << "from" << startTime.toString("yyyy-MM-dd HH:mm:ss")
             << "to" << endTime.toString("yyyy-MM-dd HH:mm:ss");
    
    return records;
}

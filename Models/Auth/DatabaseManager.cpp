#include "DatabaseManager.h"
#include <QStandardPaths>
#include <QDirIterator>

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
    // ��ֹ�ظ���ʼ�����¶������ͬ������
    if (m_database.isValid() && m_database.isOpen()) {
        qDebug() << "Database already initialized/open.";
        return true;
    }
    // 1. Determine database file path (user writable directory)
    m_dbPath = QCoreApplication::applicationDirPath() + "/QualityControl.db";
    qDebug() << "Database path:" << m_dbPath;

    // 2. Check if database already exists
    bool dbExists = QFile::exists(m_dbPath);

    // 3. Create/open database connection (use named connection)
    if (QSqlDatabase::contains(m_connectionName)) {
        m_database = QSqlDatabase::database(m_connectionName);
    } else {
        m_database = QSqlDatabase::addDatabase("QSQLITE", m_connectionName);
        m_database.setDatabaseName(m_dbPath);
    }

    if (!m_database.open()) {
        qCritical() << "Database open failed:" << m_database.lastError().text();
        return false;
    }

    qDebug() << "Database opened successfully";

    // 4. Execute initialization or migrations
    if (!dbExists) {
        qDebug() << "First run, initializing database...";
        if (!loadSchemaFromResource()) {
            qCritical() << "Database initialization failed";
            return false;
        }
        qDebug() << "Database initialization successful";
    } else {
        qDebug() << "Existing database detected, applying schema updates (idempotent)...";
        if (!loadSchemaFromResource()) {
            qWarning() << "Schema update skipped (script not found).";
        } else {
            qDebug() << "Schema update applied successfully.";
        }
    }

    return true;
}

bool DatabaseManager::ensureDatabase()
{
    if (!m_database.isValid()) {
        qWarning() << "Database invalid, attempting re-init.";
        return initDatabase();
    }
    if (!m_database.isOpen()) {
        qWarning() << "Database closed, reopening:" << m_dbPath;
        if (!m_database.open()) {
            qCritical() << "Reopen database failed:" << m_database.lastError().text();
            return false;
        }
    }
    return true;
}

bool DatabaseManager::loadSchemaFromResource()
{
    // Prefer Qt resource
    QString resourcePath = ":/database/database_schema.sql";
    qDebug() << "Attempting to load SQL from resource:" << resourcePath;

    QFile sqlFile(resourcePath);
    if (!sqlFile.exists()) {
        qWarning() << "Resource not found, falling back to file system.";
        // Fallback 1: application dir
        QString fsPath = QCoreApplication::applicationDirPath() + "/database_schema.sql";
        sqlFile.setFileName(fsPath);
        if (!QFile::exists(fsPath)) {
            // Fallback 2: current working dir
            fsPath = QDir::currentPath() + "/database_schema.sql";
            sqlFile.setFileName(fsPath);
        }
        qDebug() << "Trying file system path:" << sqlFile.fileName();
    }

    if (!sqlFile.exists()) {
        QString errorMsg = "SQL schema file not found in resources or file system.";
        qCritical() << errorMsg;
        QMessageBox::critical(nullptr, "Resource Error", errorMsg);
        return false;
    }

    if (!sqlFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qCritical() << "Cannot open SQL file:" << sqlFile.errorString();
        QMessageBox::critical(nullptr, "Resource Error",
            "Cannot open SQL schema file:\n" + sqlFile.errorString());
        return false;
    }

    QTextStream in(&sqlFile);
    QString sqlContent = in.readAll();
    sqlFile.close();

    if (sqlContent.isEmpty()) {
        qCritical() << "SQL script is empty";
        QMessageBox::critical(nullptr, "Resource Error",
            "SQL script loaded but is empty!");
        return false;
    }

    qDebug() << "SQL script loaded successfully, size:" << sqlContent.length() << "characters";

    return executeSqlScript(sqlContent);
}

bool DatabaseManager::executeSqlScript(const QString &sqlContent)
{
    qDebug() << "=== Starting SQL script execution ===";
    qDebug() << "SQL content length:" << sqlContent.length();
    qDebug() << "First 200 characters:" << sqlContent.left(200);

    QSqlQuery query(m_database);

    // Begin transaction
    if (!m_database.transaction()) {
        qWarning() << "Cannot begin transaction";
    }

    int successCount = 0;
    int totalCount = 0;

    QStringList lines = sqlContent.split('\n');
    QString currentStatement;

    for (const QString &line : lines) {
        QString trimmedLine = line.trimmed();
        if (trimmedLine.startsWith("--") || trimmedLine.isEmpty()) {
            continue;
        }
        int commentPos = trimmedLine.indexOf("--");
        if (commentPos >= 0) {
            trimmedLine = trimmedLine.left(commentPos).trimmed();
        }
        if (!currentStatement.isEmpty()) currentStatement += " ";
        currentStatement += trimmedLine;
        if (currentStatement.endsWith(';')) {
            currentStatement.chop(1);
            currentStatement = currentStatement.trimmed();
            if (!currentStatement.isEmpty()) {
                totalCount++;
                if (!query.exec(currentStatement)) {
                    qWarning() << "SQL execution failed:" << query.lastError().text();
                    qWarning() << "Statement (first 300 chars):" << currentStatement.left(300);
                } else {
                    successCount++;
                }
            }
            currentStatement.clear();
        }
    }

    if (!m_database.commit()) {
        qCritical() << "Transaction commit failed:" << m_database.lastError().text();
        m_database.rollback();
        QMessageBox::critical(nullptr, "Database Error",
            "Failed to commit database transaction:\n" + m_database.lastError().text());
        return false;
    }

    qDebug() << QString("SQL execution completed: %1/%2 statements successful").arg(successCount).arg(totalCount);
    return successCount > 0 || totalCount == 0; // allow empty/no-op scripts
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
    query.prepare("INSERT OR IGNORE INTO user_roles (user_id, role_id) VALUES (?, ?)");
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
    if (!m_database.isOpen()) {
        return false;
    }

    // Close database connection
    QString dbName = m_database.connectionName();
    m_database.close();

    // Copy database file
    bool success = QFile::copy(m_dbPath, backupPath);

    // Reopen database
    m_database = QSqlDatabase::database(dbName);
    m_database.open();

    return success;
}

QString DatabaseManager::getDatabasePath() const
{
    return m_dbPath;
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
    query.prepare("UPDATE users SET last_login = datetime('now', 'localtime') WHERE id = ?");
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
    // change_record ���� user_name �ֶΣ�������� userName ���˻� user_id ���ˣ����ռ����ԣ�
    if (!changeType.isEmpty() && changeType != "ȫ��") { conditions << "change_type = ?"; binds << changeType; }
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

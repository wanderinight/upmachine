#include "DatabaseManager.h"
#include <QStandardPaths>
#include <QDirIterator>

DatabaseManager::DatabaseManager(QObject *parent)
    : QObject(parent)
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
    // 1. Determine database file path (user writable directory)
    // Option A: Application directory (if has write permission)
    m_dbPath = QCoreApplication::applicationDirPath() + "/QualityControl.db";
    
    // Option B: User AppData directory (recommended, more secure)
    // QString appDataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    // QDir().mkpath(appDataPath);  // Ensure directory exists
    // m_dbPath = appDataPath + "/QualityControl.db";
    
    qDebug() << "Database path:" << m_dbPath;
    
    // 2. Check if database already exists
    bool dbExists = QFile::exists(m_dbPath);
    
    // 3. Create/open database connection
    m_database = QSqlDatabase::addDatabase("QSQLITE");
    m_database.setDatabaseName(m_dbPath);
    
    if (!m_database.open()) {
        qCritical() << "Database open failed:" << m_database.lastError().text();
        return false;
    }
    
    qDebug() << "Database opened successfully";
    
    // 4. If new database, execute initialization script
    if (!dbExists) {
        qDebug() << "First run, initializing database...";
        if (!loadSchemaFromResource()) {
            qCritical() << "Database initialization failed";
            return false;
        }
        qDebug() << "Database initialization successful";
    } else {
        qDebug() << "Database already exists, skipping initialization";
    }
    
    return true;
}

bool DatabaseManager::loadSchemaFromResource()
{
    // Read SQL script from Qt resource file
    QString resourcePath = ":/database/database_schema.sql";
    qDebug() << "Attempting to load SQL from resource:" << resourcePath;
    
    QFile sqlFile(resourcePath);
    
    if (!sqlFile.exists()) {
        QString errorMsg = "Resource file does not exist: " + resourcePath + "\n\nAvailable resources:\n";
        QDirIterator it(":", QDirIterator::Subdirectories);
        int count = 0;
        while (it.hasNext() && count < 20) {
            errorMsg += it.next() + "\n";
            count++;
        }
        
        qCritical() << errorMsg;
        
        // Show error dialog
        QMessageBox::critical(nullptr, "Resource Error", 
            "SQL schema file not found in resources!\n\n"
            "This means the .qrc file was not compiled properly.\n\n"
            "Please:\n"
            "1. Clean the solution\n"
            "2. Rebuild the solution\n"
            "3. Check that database_schema.sql exists in project root\n\n"
            "Technical details:\n" + errorMsg);
        
        return false;
    }
    
    if (!sqlFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qCritical() << "Cannot open resource file:" << sqlFile.errorString();
        QMessageBox::critical(nullptr, "Resource Error",
            "Cannot open SQL resource file:\n" + sqlFile.errorString());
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
    
    // Parse SQL by accumulating lines until we hit a semicolon
    QStringList lines = sqlContent.split('\n');
    QString currentStatement;
    
    for (const QString &line : lines) {
        QString trimmedLine = line.trimmed();
        
        // Skip pure comment lines
        if (trimmedLine.startsWith("--") || trimmedLine.isEmpty()) {
            continue;
        }
        
        // Remove inline comments
        int commentPos = trimmedLine.indexOf("--");
        if (commentPos >= 0) {
            trimmedLine = trimmedLine.left(commentPos).trimmed();
        }
        
        // Accumulate the line
        if (!currentStatement.isEmpty()) {
            currentStatement += " ";
        }
        currentStatement += trimmedLine;
        
        // Check if statement is complete (ends with semicolon)
        if (currentStatement.endsWith(';')) {
            // Remove the semicolon
            currentStatement = currentStatement.left(currentStatement.length() - 1).trimmed();
            
            if (!currentStatement.isEmpty()) {
                totalCount++;
                
                qDebug() << "Executing statement" << totalCount << ":" << currentStatement.left(80) << "...";
                
                if (!query.exec(currentStatement)) {
                    qWarning() << "SQL execution failed:";
                    qWarning() << "  Error:" << query.lastError().text();
                    qWarning() << "  Statement:" << currentStatement.left(300);
                } else {
                    successCount++;
                    qDebug() << "  Success! Rows affected:" << query.numRowsAffected();
                }
            }
            
            // Reset for next statement
            currentStatement.clear();
        }
    }
    
    // Commit transaction
    if (!m_database.commit()) {
        qCritical() << "Transaction commit failed:" << m_database.lastError().text();
        m_database.rollback();
        
        QMessageBox::critical(nullptr, "Database Error",
            "Failed to commit database transaction:\n" + m_database.lastError().text());
        
        return false;
    }
    
    QString resultMsg = QString("SQL execution completed: %1/%2 statements successful").arg(successCount).arg(totalCount);
    qDebug() << "=== " << resultMsg << " ===";
    
    if (successCount == 0 && totalCount > 0) {
        QMessageBox::warning(nullptr, "Database Warning",
            "No SQL statements were executed successfully!\n\n"
            "Total statements: " + QString::number(totalCount) + "\n"
            "Successful: " + QString::number(successCount) + "\n\n"
            "Check the console output for details.");
    }
    
    return successCount > 0;
}

bool DatabaseManager::validateUser(const QString &username, const QString &password, UserInfo &userInfo)
{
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

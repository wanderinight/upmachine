#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include "MVC/BaseModel.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QString>
#include <QCryptographicHash>
#include <QDebug>
#include <QCoreApplication>
#include <QMessageBox>
#include <QVariant>
#include <QVariantMap>
#include <QFile>
#include <QDateTime>

// User information structure
struct UserInfo {
    int id;
    QString username;
    QString realName;
    QString employeeId;
    QString department;
    QStringList roles;          // Support multiple roles
    QStringList roleNames;
    bool isActive;
    bool isLocked;
    int failedAttempts;
    QString lastLogin;
};

class DatabaseManager : public BaseModel
{
    Q_OBJECT

public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager();

    // Database initialization
    bool initDatabase();
    
    // User authentication
    bool validateUser(const QString &username, const QString &password, UserInfo &userInfo);
    
    // Permission checking
    bool checkPermission(int userId, const QString &permissionCode);
    QStringList getUserPermissions(int userId);
    
    // User management
    bool addUser(const QString &username, const QString &password, 
                 const QString &realName, const QString &employeeId,
                 const QList<int> &roleIds, const QString &createdBy);
    bool assignUserRole(int userId, int roleId);
    bool removeUserRole(int userId, int roleId);
    
    // Role queries
    QList<QVariantMap> getRoleList();
    QList<QVariantMap> searchRoles(const QString &keyword = "");
    
    // User queries
    QList<QVariantMap> getUserList(const QString &keyword = "");
    
    // Change log
    QList<QVariantMap> getChangeLog(const QString &startDate = "", const QString &endDate = "",
                                    const QString &userName = "", const QString &changeType = "");
    
    // 插入更改记录
    bool insertChangeLog(int userId, const QString &changeType, const QString &changeDetails);
    
    // Tablet inspection record insertion
    bool insertTabletInspectionRecord(const QString &batch, double weight, double thickness, 
                                       double diameter, double hardness, 
                                       const QString &recordType = "auto");
    
    // 查询指定时间范围内的测量记录（用于测量小节显示）
    QList<QVariantMap> getInspectionRecordsByTimeRange(const QString &batch, 
                                                        const QDateTime &startTime, 
                                                        const QDateTime &endTime,
                                                        const QString &recordType = "auto");
    
    // 获取最近一次系统开机时间
    QDateTime getLastSystemBootTime();
    
    // 获取指定时间范围内的所有检测记录（用于生产日志报告）
    QList<QVariantMap> getInspectionRecordsForReport(const QDateTime &startTime, 
                                                      const QDateTime &endTime);

    // Database maintenance
    bool backupDatabase(const QString &backupPath);
    QString getDatabasePath() const;

private:
    QSqlDatabase m_database;
    QString m_connectionName = "PharmQCS_Main"; // 统一连接名,避免多个实例冲突
    
    // Database configuration
    QString m_host;             // MySQL host
    int m_port;                 // MySQL port
    QString m_dbName;           // MySQL database name
    QString m_username;         // MySQL username
    QString m_password;         // MySQL password
    QString m_charset;          // MySQL character set
    
    bool ensureDatabase(); // 确保数据库连接有效且已打开
    bool loadDatabaseConfig(); // Load database configuration from config.ini
    // Password handling
    QString hashPassword(const QString &password);
    bool verifyPassword(const QString &inputPassword, const QString &storedHash);
    
    // Update login information
    void updateLastLogin(int userId);
    void handleFailedLogin(const QString &username);
    void resetFailedAttempts(const QString &username);
};

#endif // DATABASEMANAGER_H

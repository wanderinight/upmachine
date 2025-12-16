#ifndef CONFIGMANAGER_H
#define CONFIGMANAGER_H

#include <QString>
#include <QSettings>
#include <QCoreApplication>

class ConfigManager
{
public:
    static ConfigManager& instance();
    
    // 数据库配置
    QString getDatabaseHost() const;
    int getDatabasePort() const;
    QString getDatabaseName() const;
    QString getDatabaseUsername() const;
    QString getDatabasePassword() const;
    
    // 设置数据库配置
    void setDatabaseHost(const QString& host);
    void setDatabasePort(int port);
    void setDatabaseName(const QString& database);
    void setDatabaseUsername(const QString& username);
    void setDatabasePassword(const QString& password);
    
    // 保存配置
    void save();
    
private:
    ConfigManager();
    ~ConfigManager();
    ConfigManager(const ConfigManager&) = delete;
    ConfigManager& operator=(const ConfigManager&) = delete;
    
    void loadConfig();
    
    QSettings* m_settings;
    
    QString m_dbHost;
    int m_dbPort;
    QString m_dbName;
    QString m_dbUsername;
    QString m_dbPassword;
};

#endif // CONFIGMANAGER_H

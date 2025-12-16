#include "ConfigManager.h"
#include <QDebug>

ConfigManager& ConfigManager::instance()
{
    static ConfigManager instance;
    return instance;
}

ConfigManager::ConfigManager()
    : m_dbHost("localhost")
    , m_dbPort(3306)
    , m_dbName("pharm_qcs")
    , m_dbUsername("root")
    , m_dbPassword("")
{
    // 使用 INI 格式配置文件
    QString configPath = QCoreApplication::applicationDirPath() + "/database_config.ini";
    m_settings = new QSettings(configPath, QSettings::IniFormat);
    loadConfig();
}

ConfigManager::~ConfigManager()
{
    if (m_settings) {
        delete m_settings;
    }
}

void ConfigManager::loadConfig()
{
    m_settings->beginGroup("Database");
    m_dbHost = m_settings->value("Host", "localhost").toString();
    m_dbPort = m_settings->value("Port", 3306).toInt();
    m_dbName = m_settings->value("Database", "pharm_qcs").toString();
    m_dbUsername = m_settings->value("Username", "root").toString();
    m_dbPassword = m_settings->value("Password", "").toString();
    m_settings->endGroup();
    
    qDebug() << "Database config loaded:";
    qDebug() << "  Host:" << m_dbHost;
    qDebug() << "  Port:" << m_dbPort;
    qDebug() << "  Database:" << m_dbName;
    qDebug() << "  Username:" << m_dbUsername;
}

QString ConfigManager::getDatabaseHost() const
{
    return m_dbHost;
}

int ConfigManager::getDatabasePort() const
{
    return m_dbPort;
}

QString ConfigManager::getDatabaseName() const
{
    return m_dbName;
}

QString ConfigManager::getDatabaseUsername() const
{
    return m_dbUsername;
}

QString ConfigManager::getDatabasePassword() const
{
    return m_dbPassword;
}

void ConfigManager::setDatabaseHost(const QString& host)
{
    m_dbHost = host;
}

void ConfigManager::setDatabasePort(int port)
{
    m_dbPort = port;
}

void ConfigManager::setDatabaseName(const QString& database)
{
    m_dbName = database;
}

void ConfigManager::setDatabaseUsername(const QString& username)
{
    m_dbUsername = username;
}

void ConfigManager::setDatabasePassword(const QString& password)
{
    m_dbPassword = password;
}

void ConfigManager::save()
{
    m_settings->beginGroup("Database");
    m_settings->setValue("Host", m_dbHost);
    m_settings->setValue("Port", m_dbPort);
    m_settings->setValue("Database", m_dbName);
    m_settings->setValue("Username", m_dbUsername);
    m_settings->setValue("Password", m_dbPassword);
    m_settings->endGroup();
    m_settings->sync();
    
    qDebug() << "Database config saved successfully";
}

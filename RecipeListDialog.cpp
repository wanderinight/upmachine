#include "RecipeListDialog.h"
#include <QFile>
#include <QDateTime>
#include <QDebug>

RecipeListDialog::RecipeListDialog(QWidget* parent)
    : QDialog(parent)
    , m_selectedPath("")
{
    // 获取配方文件目录
    QString appDataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    m_recipeDir = appDataPath + "/recipes";
    
    // 确保目录存在
    QDir dir;
    if (!dir.exists(m_recipeDir)) {
        dir.mkpath(m_recipeDir);
    }
    
    setupUI();
    loadRecipes();
    
    // 设置窗口属性
    setWindowTitle("选择配方");
    setModal(true);
    resize(800, 500);
}

void RecipeListDialog::setupUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(15, 15, 15, 15);
    mainLayout->setSpacing(15);
    
    // 标题标签
    QLabel* titleLabel = new QLabel("请选择要打开的配方：", this);
    titleLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #333;");
    mainLayout->addWidget(titleLabel);
    
    // 表格控件
    m_tableWidget = new QTableWidget(this);
    m_tableWidget->setColumnCount(4);
    m_tableWidget->setHorizontalHeaderLabels(QStringList() << "配方名称" << "产品名称" << "创建时间" << "加密状态");
    m_tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableWidget->setAlternatingRowColors(true);
    m_tableWidget->setSortingEnabled(true);
    
    // 设置表格样式
    m_tableWidget->setStyleSheet(
        "QTableWidget {"
        "    border: 1px solid #ddd;"
        "    border-radius: 4px;"
        "    background-color: white;"
        "    font-size: 13px;"
        "}"
        "QTableWidget::item {"
        "    padding: 8px;"
        "    border-bottom: 1px solid #eee;"
        "}"
        "QTableWidget::item:selected {"
        "    background-color: #E6F7FF;"
        "    color: #1890FF;"
        "}"
        "QHeaderView::section {"
        "    background-color: #F5F5F5;"
        "    padding: 10px;"
        "    border: 1px solid #ddd;"
        "    font-weight: bold;"
        "    font-size: 13px;"
        "}"
    );
    
    // 设置列宽
    QHeaderView* header = m_tableWidget->horizontalHeader();
    header->setStretchLastSection(true);
    m_tableWidget->setColumnWidth(0, 250);  // 配方名称
    m_tableWidget->setColumnWidth(1, 250);  // 产品名称
    m_tableWidget->setColumnWidth(2, 150);  // 创建时间
    m_tableWidget->setColumnWidth(3, 80);   // 加密状态
    
    mainLayout->addWidget(m_tableWidget);
    
    // 按钮区域
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    
    m_refreshBtn = new QPushButton("刷新", this);
    m_refreshBtn->setFixedSize(100, 35);
    m_refreshBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: #F5F5F5;"
        "    color: #333;"
        "    border: 1px solid #ddd;"
        "    border-radius: 4px;"
        "    font-size: 14px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #E0E0E0;"
        "}"
    );
    
    m_openBtn = new QPushButton("打开", this);
    m_openBtn->setFixedSize(100, 35);
    m_openBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: #1890FF;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 4px;"
        "    font-size: 14px;"
        "    font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "    background-color: #40A9FF;"
        "}"
        "QPushButton:disabled {"
        "    background-color: #D9D9D9;"
        "    color: #999;"
        "}"
    );
    m_openBtn->setEnabled(false);
    
    m_cancelBtn = new QPushButton("取消", this);
    m_cancelBtn->setFixedSize(100, 35);
    m_cancelBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: #F5F5F5;"
        "    color: #333;"
        "    border: 1px solid #ddd;"
        "    border-radius: 4px;"
        "    font-size: 14px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #E0E0E0;"
        "}"
    );
    
    buttonLayout->addWidget(m_refreshBtn);
    buttonLayout->addSpacing(10);
    buttonLayout->addWidget(m_openBtn);
    buttonLayout->addSpacing(10);
    buttonLayout->addWidget(m_cancelBtn);
    
    mainLayout->addLayout(buttonLayout);
    
    // 连接信号槽
    connect(m_tableWidget, &QTableWidget::itemSelectionChanged, this, [this]() {
        bool hasSelection = m_tableWidget->currentRow() >= 0;
        m_openBtn->setEnabled(hasSelection);
    });
    
    connect(m_tableWidget, &QTableWidget::itemDoubleClicked, this, &RecipeListDialog::onItemDoubleClicked);
    connect(m_openBtn, &QPushButton::clicked, this, &RecipeListDialog::onOpenClicked);
    connect(m_cancelBtn, &QPushButton::clicked, this, &RecipeListDialog::onCancelClicked);
    connect(m_refreshBtn, &QPushButton::clicked, this, &RecipeListDialog::refreshRecipeList);
}

void RecipeListDialog::loadRecipes()
{
    m_tableWidget->setRowCount(0);
    
    QDir dir(m_recipeDir);
    if (!dir.exists()) {
        QLabel* emptyLabel = new QLabel("配方目录不存在，请先保存配方。", this);
        emptyLabel->setAlignment(Qt::AlignCenter);
        emptyLabel->setStyleSheet("color: #999; font-size: 14px; padding: 50px;");
        return;
    }
    
    // 获取所有JSON文件
    QStringList filters;
    filters << "*.json";
    QFileInfoList fileList = dir.entryInfoList(filters, QDir::Files, QDir::Time | QDir::Reversed);
    
    if (fileList.isEmpty()) {
        return;
    }
    
    // 解析每个文件
    for (const QFileInfo& fileInfo : fileList) {
        QString filePath = fileInfo.absoluteFilePath();
        QString recipeId, recipeName, createTime;
        bool encrypted = false;
        
        if (parseRecipeFile(filePath, recipeId, recipeName, createTime, encrypted)) {
            int row = m_tableWidget->rowCount();
            m_tableWidget->insertRow(row);
            
            // 配方名称
            QTableWidgetItem* nameItem = new QTableWidgetItem(recipeName);
            nameItem->setData(Qt::UserRole, filePath); // 保存文件路径到UserRole
            m_tableWidget->setItem(row, 0, nameItem);
            
            // 产品名称（从JSON中读取）
            QString productName = "--";
            QFile file(filePath);
            if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
                QByteArray fileData = file.readAll();
                file.close();
                
                // 检查是否加密
                if (fileData.startsWith("ENCRYPTED:")) {
                    QByteArray data = fileData.mid(10);
                    data = QByteArray::fromBase64(data);
                    QString decryptionKey = "PharmQCS_DefaultKey_2024";
                    QByteArray keyBytes = decryptionKey.toUtf8();
                    for (int i = 0; i < data.size(); ++i) {
                        data[i] = data[i] ^ keyBytes[i % keyBytes.size()];
                    }
                    fileData = data;
                }
                
                QJsonParseError error;
                QJsonDocument doc = QJsonDocument::fromJson(fileData, &error);
                if (error.error == QJsonParseError::NoError) {
                    QJsonObject root = doc.object();
                    if (root.contains("productName") && root["productName"].isString()) {
                        productName = root["productName"].toString();
                        if (productName.isEmpty()) {
                            productName = "--";
                        }
                    }
                }
            }
            QTableWidgetItem* productItem = new QTableWidgetItem(productName);
            m_tableWidget->setItem(row, 1, productItem);
            
            // 创建时间
            QTableWidgetItem* timeItem = new QTableWidgetItem(createTime);
            m_tableWidget->setItem(row, 2, timeItem);
            
            // 加密状态
            QTableWidgetItem* encryptItem = new QTableWidgetItem(encrypted ? "是" : "否");
            m_tableWidget->setItem(row, 3, encryptItem);
        }
    }
    
    // 如果没有找到有效配方
    if (m_tableWidget->rowCount() == 0) {
        QMessageBox::information(this, "提示", "未找到有效的配方文件。");
    }
}

bool RecipeListDialog::parseRecipeFile(const QString& filePath, QString& recipeId, QString& recipeName, QString& createTime, bool& encrypted)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }
    
    QByteArray fileData = file.readAll();
    file.close();
    
    // 检查是否加密
    encrypted = fileData.startsWith("ENCRYPTED:");
    
    // 如果需要解密
    if (encrypted) {
        // 跳过 "ENCRYPTED:" 头
        QByteArray data = fileData.mid(10);
        data = QByteArray::fromBase64(data);
        
        // 简单的XOR解密
        QString decryptionKey = "PharmQCS_DefaultKey_2024";
        QByteArray keyBytes = decryptionKey.toUtf8();
        QByteArray decrypted = data;
        
        for (int i = 0; i < decrypted.size(); ++i) {
            decrypted[i] = decrypted[i] ^ keyBytes[i % keyBytes.size()];
        }
        
        fileData = decrypted;
    }
    
    // 解析JSON
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(fileData, &error);
    
    if (error.error != QJsonParseError::NoError) {
        return false;
    }
    
    QJsonObject root = doc.object();
    
    // 读取配方ID
    if (root.contains("recipeId") && root["recipeId"].isDouble()) {
        recipeId = QString::number(root["recipeId"].toInt());
    } else {
        recipeId = "-";
    }
    
    // 读取配方名称
    if (root.contains("recipeName") && root["recipeName"].isString()) {
        recipeName = root["recipeName"].toString();
    } else {
        recipeName = QFileInfo(filePath).baseName(); // 使用文件名作为默认名称
    }
    
    // 读取创建时间
    if (root.contains("createTime") && root["createTime"].isString()) {
        QString timeStr = root["createTime"].toString();
        QDateTime dateTime = QDateTime::fromString(timeStr, Qt::ISODate);
        if (dateTime.isValid()) {
            createTime = dateTime.toString("yyyy-MM-dd HH:mm:ss");
        } else {
            createTime = QFileInfo(filePath).lastModified().toString("yyyy-MM-dd HH:mm:ss");
        }
    } else {
        createTime = QFileInfo(filePath).lastModified().toString("yyyy-MM-dd HH:mm:ss");
    }
    
    return true;
}

void RecipeListDialog::onItemDoubleClicked(QTableWidgetItem* item)
{
    if (item) {
        int row = item->row();
        if (row >= 0 && row < m_tableWidget->rowCount()) {
            QTableWidgetItem* idItem = m_tableWidget->item(row, 0);
            if (idItem) {
                m_selectedPath = idItem->data(Qt::UserRole).toString();
                accept();
            }
        }
    }
}

void RecipeListDialog::onOpenClicked()
{
    int row = m_tableWidget->currentRow();
    if (row >= 0 && row < m_tableWidget->rowCount()) {
        QTableWidgetItem* item = m_tableWidget->item(row, 0);
        if (item) {
            m_selectedPath = item->data(Qt::UserRole).toString();
            accept();
        }
    }
}

void RecipeListDialog::onCancelClicked()
{
    m_selectedPath = "";
    reject();
}

void RecipeListDialog::refreshRecipeList()
{
    loadRecipes();
}


#include "RecipeListPage.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonParseError>
#include <QMessageBox>
#include <QDateTime>
#include <QByteArray>

RecipeListPage::RecipeListPage(QWidget* parent)
    : QWidget(parent)
    , m_tableWidget(nullptr)
    , m_emptyHint(nullptr)
    , m_refreshBtn(nullptr)
{
    const QString appDataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    m_recipeDir = appDataPath + "/recipes";

    QDir dir;
    if (!dir.exists(m_recipeDir)) {
        dir.mkpath(m_recipeDir);
    }

    setupUI();
    loadRecipes();
}

void RecipeListPage::refreshRecipes()
{
    loadRecipes();
}

void RecipeListPage::setupUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(30, 30, 30, 30);
    mainLayout->setSpacing(20);

    QLabel* titleLabel = new QLabel("配方列表", this);
    titleLabel->setStyleSheet("font-size: 26px; font-weight: bold; color: #333;");
    mainLayout->addWidget(titleLabel);

    QLabel* descLabel = new QLabel("可在此查看所有配方，支持快速修改或删除。", this);
    descLabel->setStyleSheet("font-size: 14px; color: #666;");
    mainLayout->addWidget(descLabel);

    m_tableWidget = new QTableWidget(this);
    m_tableWidget->setColumnCount(5);
    m_tableWidget->setHorizontalHeaderLabels(QStringList() << "配方名称" << "产品名称" << "创建时间" << "加密状态" << "操作");
    m_tableWidget->setSelectionMode(QAbstractItemView::NoSelection);
    m_tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableWidget->setAlternatingRowColors(true);
    m_tableWidget->setStyleSheet(
        "QTableWidget {"
        "    border: 1px solid #ddd;"
        "    border-radius: 6px;"
        "    background-color: white;"
        "    font-size: 14px;"
        "}"
        "QTableWidget::item {"
        "    padding: 10px;"
        "    border-bottom: 1px solid #f0f0f0;"
        "}"
        "QTableWidget::item:selected {"
        "    background-color: #E6F7FF;"
        "    color: #1890FF;"
        "}"
        "QHeaderView::section {"
        "    background-color: #fafafa;"
        "    padding: 12px;"
        "    border: 1px solid #eee;"
        "    font-weight: bold;"
        "}"
    );

    QHeaderView* header = m_tableWidget->horizontalHeader();
    header->setSectionResizeMode(0, QHeaderView::Stretch);
    header->setSectionResizeMode(1, QHeaderView::Stretch);
    header->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(4, QHeaderView::ResizeToContents);

    mainLayout->addWidget(m_tableWidget);

    m_emptyHint = new QLabel("暂无配方数据，先创建或导入一个吧。", this);
    m_emptyHint->setAlignment(Qt::AlignCenter);
    m_emptyHint->setStyleSheet("color: #999; font-size: 16px; padding: 80px;");
    m_emptyHint->hide();
    mainLayout->addWidget(m_emptyHint);

    QHBoxLayout* btnLayout = new QHBoxLayout();
    btnLayout->addStretch();

    m_refreshBtn = new QPushButton("刷新列表", this);
    m_refreshBtn->setFixedSize(140, 40);
    m_refreshBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: #1890FF;"
        "    color: #fff;"
        "    border: none;"
        "    border-radius: 6px;"
        "    font-size: 15px;"
        "    font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "    background-color: #40A9FF;"
        "}"
    );
    btnLayout->addWidget(m_refreshBtn);

    mainLayout->addLayout(btnLayout);

    connect(m_refreshBtn, &QPushButton::clicked, this, &RecipeListPage::refreshRecipes);
}

void RecipeListPage::loadRecipes()
{
    m_tableWidget->setRowCount(0);

    QDir dir(m_recipeDir);
    if (!dir.exists()) {
        m_tableWidget->hide();
        m_emptyHint->setText("配方目录不存在，请先保存配方。");
        m_emptyHint->show();
        return;
    }

    QStringList filters;
    filters << "*.json";
    QFileInfoList fileList = dir.entryInfoList(filters, QDir::Files, QDir::Time | QDir::Reversed);

    for (const QFileInfo& fileInfo : fileList) {
        QString recipeName;
        QString productName;
        QString createTime;
        bool encrypted = false;

        if (!parseRecipeFile(fileInfo.absoluteFilePath(), recipeName, productName, createTime, encrypted)) {
            continue;
        }

        int row = m_tableWidget->rowCount();
        m_tableWidget->insertRow(row);

        QTableWidgetItem* recipeItem = new QTableWidgetItem(recipeName);
        recipeItem->setData(Qt::UserRole, fileInfo.absoluteFilePath());
        m_tableWidget->setItem(row, 0, recipeItem);

        QTableWidgetItem* productItem = new QTableWidgetItem(productName.isEmpty() ? "--" : productName);
        m_tableWidget->setItem(row, 1, productItem);

        QTableWidgetItem* timeItem = new QTableWidgetItem(createTime);
        m_tableWidget->setItem(row, 2, timeItem);

        QTableWidgetItem* encItem = new QTableWidgetItem(encrypted ? "是" : "否");
        encItem->setTextAlignment(Qt::AlignCenter);
        m_tableWidget->setItem(row, 3, encItem);

        m_tableWidget->setCellWidget(row, 4, buildActionCell(fileInfo.absoluteFilePath()));
    }

    const bool hasData = m_tableWidget->rowCount() > 0;
    m_tableWidget->setVisible(hasData);
    m_emptyHint->setVisible(!hasData);
}

bool RecipeListPage::parseRecipeFile(const QString& filePath, QString& recipeName, QString& productName,
    QString& createTime, bool& encrypted) const
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }

    QByteArray fileData = file.readAll();
    file.close();

    encrypted = fileData.startsWith("ENCRYPTED:");
    if (encrypted) {
        QByteArray data = QByteArray::fromBase64(fileData.mid(10));
        const QByteArray key = QByteArrayLiteral("PharmQCS_DefaultKey_2024");
        for (int i = 0; i < data.size(); ++i) {
            data[i] = data[i] ^ key[i % key.size()];
        }
        fileData = data;
    }

    QJsonParseError jsonError;
    const QJsonDocument doc = QJsonDocument::fromJson(fileData, &jsonError);
    if (jsonError.error != QJsonParseError::NoError) {
        return false;
    }

    const QJsonObject root = doc.object();
    recipeName = root.value("recipeName").toString(QFileInfo(filePath).baseName());
    productName = root.value("productName").toString("--");

    if (root.contains("createTime") && root.value("createTime").isString()) {
        QDateTime dt = QDateTime::fromString(root.value("createTime").toString(), Qt::ISODate);
        if (dt.isValid()) {
            createTime = dt.toString("yyyy-MM-dd HH:mm:ss");
        }
    }
    if (createTime.isEmpty()) {
        createTime = QFileInfo(filePath).lastModified().toString("yyyy-MM-dd HH:mm:ss");
    }

    return true;
}

QWidget* RecipeListPage::buildActionCell(const QString& filePath)
{
    QWidget* container = new QWidget(this);
    QHBoxLayout* layout = new QHBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    layout->setAlignment(Qt::AlignCenter);

    auto createBtn = [&](const QString& text, const QString& color) {
        QPushButton* btn = new QPushButton(text, container);
        btn->setProperty("filePath", filePath);
        btn->setFixedSize(70, 32);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setStyleSheet(QStringLiteral(
            "QPushButton {"
            "    background-color: %1;"
            "    color: #fff;"
            "    border: none;"
            "    border-radius: 4px;"
            "    font-size: 13px;"
            "}"
            "QPushButton:hover {"
            "    filter: brightness(1.1);"
            "}"
        ).arg(color));
        return btn;
    };

    QPushButton* editBtn = createBtn("修改", "#13C2C2");
    connect(editBtn, &QPushButton::clicked, this, [this, editBtn]() {
        const QString path = editBtn->property("filePath").toString();
        if (!path.isEmpty()) {
            emit requestEditRecipe(path);
        }
    });

    QPushButton* deleteBtn = createBtn("删除", "#F5222D");
    connect(deleteBtn, &QPushButton::clicked, this, [this, deleteBtn]() {
        const QString path = deleteBtn->property("filePath").toString();
        if (path.isEmpty()) {
            return;
        }

        const QString recipeName = QFileInfo(path).baseName();
        const QMessageBox::StandardButton result = QMessageBox::question(
            this,
            "删除确认",
            QString("确定要删除配方“%1”吗？该操作不可恢复。").arg(recipeName),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No);

        if (result == QMessageBox::Yes) {
            QFile::remove(path);
            refreshRecipes();
        }
    });

    layout->addWidget(editBtn);
    layout->addWidget(deleteBtn);
    return container;
}



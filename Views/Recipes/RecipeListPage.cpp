#include "RecipeListPage.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonParseError>
#include <QMessageBox>
#include <QDateTime>
#include <QByteArray>
#include <QFrame>
#include <QSizePolicy>

RecipeListPage::RecipeListPage(QWidget* parent)
    : QWidget(parent)
    , m_tableWidget(nullptr)
    , m_emptyHint(nullptr)
    , m_refreshBtn(nullptr)
{
    setObjectName("RecipeListPage");

    const QString appDataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    m_recipeDir = appDataPath + "/recipes";

    QDir dir;
    if (!dir.exists(m_recipeDir)) {
        dir.mkpath(m_recipeDir);
    }

    setupUI();
    setStyleSheet(
        "QWidget#RecipeListPage {"
        "    background-color: #FFFFFF;"
        "}"
        "QFrame#RecipeListCard {"
        "    background-color: #FFFFFF;"
        "    border-radius: 18px;"
        "    border: 1px solid #E4E7ED;"
        "}"
        "QLabel#RecipeListTitle {"
        "    font-size: 28px;"
        "    font-weight: 700;"
        "    color: #1F2A44;"
        "    background-color: transparent;"
        "}"
        "QLabel#RecipeListDesc {"
        "    font-size: 15px;"
        "    color: #6B7085;"
        "    background-color: transparent;"
        "}"
        "QLabel#EmptyHintLabel {"
        "    color: #9CA3B8;"
        "    font-size: 16px;"
        "    background-color: transparent;"
        "}"
        "QTableWidget {"
        "    border: none;"
        "    font-size: 14px;"
        "    gridline-color: transparent;"
        "    background-color: #FFFFFF;"
        "}"
        "QTableWidget::item {"
        "    padding: 10px;"
        "}"
        "QTableWidget::item:selected {"
        "    background-color: #EDF5FF;"
        "    color: #1E5CD7;"
        "}"
        "QHeaderView::section {"
        "    background-color: #F2F4F7;"
        "    border: none;"
        "    padding: 12px;"
        "    font-size: 13px;"
        "    font-weight: bold;"
        "    color: #5C6275;"
        "}"
        "QPushButton#PrimaryActionButton {"
        "    background-color: #1890FF;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 20px;"
        "    font-size: 15px;"
        "    font-weight: 600;"
        "    padding: 8px 22px;"
        "}"
        "QPushButton#PrimaryActionButton:hover {"
        "    background-color: #40A9FF;"
        "}"
    );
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
    titleLabel->setObjectName("RecipeListTitle");
    mainLayout->addWidget(titleLabel);

    QLabel* descLabel = new QLabel("可在此查看所有配方，支持快速修改或删除。", this);
    descLabel->setObjectName("RecipeListDesc");
    mainLayout->addWidget(descLabel);

    QFrame* card = new QFrame(this);
    card->setObjectName("RecipeListCard");
    QVBoxLayout* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(24, 24, 24, 24);
    cardLayout->setSpacing(18);

    m_tableWidget = new QTableWidget(card);
    m_tableWidget->setColumnCount(5);
    m_tableWidget->setHorizontalHeaderLabels(QStringList() << "配方名称" << "产品名称" << "创建时间" << "加密状态" << "操作");
    m_tableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableWidget->setAlternatingRowColors(false);
    m_tableWidget->setWordWrap(false);
    m_tableWidget->setFocusPolicy(Qt::NoFocus);
    m_tableWidget->setShowGrid(false);
    m_tableWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_tableWidget->setMinimumHeight(420);
    m_tableWidget->verticalHeader()->setVisible(false);
    m_tableWidget->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    m_tableWidget->verticalHeader()->setDefaultSectionSize(58);
    m_tableWidget->verticalHeader()->setMinimumSectionSize(58);

    QHeaderView* header = m_tableWidget->horizontalHeader();
    header->setStretchLastSection(false);
    header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    header->setHighlightSections(false);
    header->setSectionResizeMode(QHeaderView::Stretch);
    header->setSectionResizeMode(4, QHeaderView::ResizeToContents);

    cardLayout->addWidget(m_tableWidget);

    m_emptyHint = new QLabel("暂无配方数据，先创建或导入一个吧。", card);
    m_emptyHint->setAlignment(Qt::AlignCenter);
    m_emptyHint->setObjectName("EmptyHintLabel");
    m_emptyHint->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_emptyHint->hide();
    cardLayout->addWidget(m_emptyHint);

    QHBoxLayout* btnLayout = new QHBoxLayout();
    btnLayout->addStretch();

    m_refreshBtn = new QPushButton("刷新列表", card);
    m_refreshBtn->setObjectName("PrimaryActionButton");
    m_refreshBtn->setFixedSize(140, 40);
    btnLayout->addWidget(m_refreshBtn);

    cardLayout->addLayout(btnLayout);
    mainLayout->addWidget(card);

    connect(m_refreshBtn, &QPushButton::clicked, this, &RecipeListPage::refreshRecipes);
}

void RecipeListPage::loadRecipes()
{
    m_tableWidget->setRowCount(0);

    QDir dir(m_recipeDir);
    if (!dir.exists()) {
        m_tableWidget->setVisible(false);
        m_emptyHint->setText("配方目录不存在，请先保存配方。");
        m_emptyHint->setVisible(true);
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

    auto createBtn = [&](const QString& text, const QString& color, const QString& hoverColor) {
        QPushButton* btn = new QPushButton(text, container);
        btn->setProperty("filePath", filePath);
        btn->setFixedSize(78, 36);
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
            "    background-color: %2;"
            "}"
        ).arg(color, hoverColor));
        return btn;
    };

    QPushButton* editBtn = createBtn("修改", "#13C2C2", "#36D9D9");
    connect(editBtn, &QPushButton::clicked, this, [this, editBtn]() {
        const QString path = editBtn->property("filePath").toString();
        if (!path.isEmpty()) {
            emit requestEditRecipe(path);
        }
    });

    QPushButton* deleteBtn = createBtn("删除", "#F5222D", "#FF4D4F");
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



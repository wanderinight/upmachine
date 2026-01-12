#include "RecipePage.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFrame>
#include <QDebug>
#include <QGraphicsOpacityEffect>
#include <QApplication>
#include <QTimer>
#include <QLineEdit>
#include <QJsonObject>
#include <QJsonDocument>
#include <QFile>
#include <QDir>
#include <QMessageBox>
#include <QInputDialog>
#include <QDateTime>
#include <QCryptographicHash>
#include <QStandardPaths>
#include <QRegularExpression>
#include <QFileDialog>

// ========================================================
// RecipePage 实现
// ========================================================

RecipePage::RecipePage(QWidget* parent)
    : QWidget(parent)
    , m_recipeId(0)
    , m_isEditing(false)
{
    // 初始化配方保存目录（使用应用程序数据目录）
    QString appDataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    m_recipeDir = appDataPath + "/recipes";
    QDir dir;
    if (!dir.exists(m_recipeDir)) {
        dir.mkpath(m_recipeDir);
    }
    
    setupUI();
    initStyle();
}

RecipePage::~RecipePage() = default;

void RecipePage::setupUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(20);
    
    // 页面顶部标题区域
    QWidget* titleWidget = new QWidget(this);
    QHBoxLayout* titleLayout = new QHBoxLayout(titleWidget);
    titleLayout->setContentsMargins(10, 10, 10, 10);
    titleLayout->setSpacing(30);

    m_titleProductLabel = new QLabel("产品: --", titleWidget);
    m_titleProductLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #3A96A8;");

    m_titleRecipeLabel = new QLabel("配方: --", titleWidget);
    m_titleRecipeLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #52C41A;");

    m_titleStatusLabel = new QLabel("", titleWidget);
    m_titleStatusLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #FF4D4F; background-color: #FFF2F0; padding: 2px 8px; border-radius: 4px;");
    m_titleStatusLabel->hide(); // 默认隐藏

    titleLayout->addWidget(m_titleProductLabel);
    titleLayout->addWidget(m_titleRecipeLabel);
    titleLayout->addWidget(m_titleStatusLabel);
    titleLayout->addStretch();
    
    mainLayout->addWidget(titleWidget);

    QScrollArea* scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    QWidget* scrollContent = new QWidget();
    QVBoxLayout* contentLayout = new QVBoxLayout(scrollContent);
    contentLayout->setContentsMargins(20, 20, 20, 20);
    contentLayout->setSpacing(20);

    // 创建可折叠区域
    m_detectionPanel = createDetectionPanel();
    CollapsibleBox* detectionBox = new CollapsibleBox("药片检测参数配置", m_detectionPanel, scrollContent);
    detectionBox->setExpanded(true);  // 默认展开
    contentLayout->addWidget(detectionBox);

    m_plcPanel = createPLCPanel();
    CollapsibleBox* plcBox = new CollapsibleBox("PLC 下位机控制参数", m_plcPanel, scrollContent);
    plcBox->setExpanded(true);  // 默认展开
    contentLayout->addWidget(plcBox);

    contentLayout->addStretch();

    // 底部按钮栏
    QGroupBox* bottomBar = new QGroupBox("基本信息", this);
    QHBoxLayout* btnLayout = new QHBoxLayout(bottomBar);
    btnLayout->setContentsMargins(20, 20, 20, 20);
    btnLayout->setSpacing(12);
    
    // 配方标识输入框（左侧）- 产品名称放在第一个
    QLabel* productLabel = new QLabel("产品名称:", bottomBar);
    productLabel->setStyleSheet("background-color: white;");
    btnLayout->addWidget(productLabel);

    m_productNameEdit = new QLineEdit(bottomBar);
    m_productNameEdit->setPlaceholderText("请输入产品名称");
    m_productNameEdit->setMaxLength(100);
    m_productNameEdit->setFixedWidth(220);
    btnLayout->addWidget(m_productNameEdit);
    
    // 连接信号以更新标题
    connect(m_productNameEdit, &QLineEdit::textChanged, this, &RecipePage::updateTitleLabels);
    
    QLabel* nameLabel = new QLabel("配方名称:", bottomBar);
    nameLabel->setStyleSheet("background-color: white;");
    btnLayout->addWidget(nameLabel);
    
    m_recipeNameEdit = new QLineEdit(bottomBar);
    m_recipeNameEdit->setPlaceholderText("请输入配方名称");
    m_recipeNameEdit->setMaxLength(50);
    m_recipeNameEdit->setFixedWidth(200);
    btnLayout->addWidget(m_recipeNameEdit);
    
    // 连接信号以更新标题
    connect(m_recipeNameEdit, &QLineEdit::textChanged, this, &RecipePage::updateTitleLabels);
    
    btnLayout->addStretch();

    m_btnModify = new QPushButton("修改", bottomBar);
    m_btnModify->setFixedSize(130, 40);
    m_btnModify->setStyleSheet(R"(
        QPushButton {
            background-color: #1AC46F;
            color: #ffffff;
            border: none;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #17B164;
        }
        QPushButton:pressed {
            background-color: #149E59;
        }
        QPushButton:disabled {
            background-color: #B3E6CC;
            color: #bfbfbf;
        }
    )");
    connect(m_btnModify, &QPushButton::clicked, this, &RecipePage::onModifyClicked);

    m_btnSave = new QPushButton("保存配方", bottomBar);
    m_btnSave->setFixedSize(130, 40);
    m_btnSave->setStyleSheet(R"(
        QPushButton {
            background-color: #52C41A;
            color: #ffffff;
            border: none;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #73d13d;
        }
        QPushButton:pressed {
            background-color: #389e0d;
        }
        QPushButton:disabled {
            background-color: #d9d9d9;
            color: #bfbfbf;
        }
    )");
    connect(m_btnSave, &QPushButton::clicked, this, &RecipePage::onSaveClicked);

    btnLayout->addWidget(m_btnModify);
    btnLayout->addWidget(m_btnSave);

    scrollArea->setWidget(scrollContent);
    mainLayout->addWidget(scrollArea);
    mainLayout->addWidget(bottomBar);

    // 初始化编辑状态
    updateEditState(false);
}

QWidget* RecipePage::createDetectionPanel()
{
    QWidget* container = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(container);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(20);

    // 基本信息区域
    QGroupBox* basicSection = new QGroupBox("基础设定", container);
    QVBoxLayout* basicLayout = new QVBoxLayout(basicSection);
    basicLayout->setContentsMargins(20, 20, 20, 20);
    basicLayout->setSpacing(20);

    QWidget* basicInfo = createBasicInfoPanel();
    basicLayout->addWidget(basicInfo);

    layout->addWidget(basicSection);

    // 质量指标区域
    QGroupBox* toleranceSection = new QGroupBox("质量容差指标", container);
    QVBoxLayout* toleranceLayout = new QVBoxLayout(toleranceSection);
    toleranceLayout->setContentsMargins(20, 20, 20, 20);
    toleranceLayout->setSpacing(20);

    // 表格布局
    QGridLayout* grid = new QGridLayout();
    grid->setSpacing(0);
    grid->setContentsMargins(0, 0, 0, 0);

    // 表头
    QStringList headers = { "指标项", "标准值", "允许上偏差", "允许下偏差", "不合格上限", "不合格下限" };
    for (int i = 0; i < headers.size(); ++i) {
        QLabel* h = new QLabel(headers[i]);
        h->setStyleSheet("font-weight: bold; color: #3A96A8; background-color: #F5F7FA; padding: 8px;");
        if (i > 0) h->setAlignment(Qt::AlignCenter);
        grid->addWidget(h, 0, i);
    }

    // 数据行
    addToleranceRow(grid, 1, "片重", "g", &m_weightStd, &m_weightUpDev, &m_weightLowDev, &m_weightUpLim, &m_weightLowLim);
    addToleranceRow(grid, 2, "厚度", "mm", &m_thickStd, &m_thickUpDev, &m_thickLowDev, &m_thickUpLim, &m_thickLowLim);
    addToleranceRow(grid, 3, "长度/直径", "mm", &m_lenStd, &m_lenUpDev, &m_lenLowDev, &m_lenUpLim, &m_lenLowLim);
    addToleranceRow(grid, 4, "硬度", "N", &m_hardStd, &m_hardUpDev, &m_hardLowDev, &m_hardUpLim, &m_hardLowLim);

    toleranceLayout->addLayout(grid);
    layout->addWidget(toleranceSection);

    return container;
}

QWidget* RecipePage::createBasicInfoPanel()
{
    QWidget* widget = new QWidget();
    QGridLayout* layout = new QGridLayout(widget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setHorizontalSpacing(20);
    layout->setVerticalSpacing(20);
    layout->setColumnStretch(1, 1);
    layout->setColumnStretch(3, 1);

    auto createLabel = [](QString t) {
        QLabel* l = new QLabel(t);
        return l;
        };

    // Row 0
    layout->addWidget(createLabel("药片片型"), 0, 0);
    m_shapeCombo = new QComboBox();
    m_shapeCombo->addItems({ "圆形", "长圆形", "椭圆形", "菱形", "三角形" });
    layout->addWidget(m_shapeCombo, 0, 1);

    layout->addWidget(createLabel("药片数量"), 0, 2);
    m_countSpin = new QSpinBox();
    m_countSpin->setRange(1, 10000);
    m_countSpin->setValue(100);
    m_countSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    layout->addWidget(m_countSpin, 0, 3);

    // Row 1
    layout->addWidget(createLabel("检测方式"), 1, 0);
    m_modeCombo = new QComboBox();
    m_modeCombo->addItems({ "默认全检", "只检重量" });
    layout->addWidget(m_modeCombo, 1, 1);

    layout->addWidget(createLabel("检测间隔"), 1, 2);
    m_intervalSpin = new QSpinBox();
    m_intervalSpin->setRange(0, 1440);
    m_intervalSpin->setValue(30);
    m_intervalSpin->setSuffix(" min");
    m_intervalSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    layout->addWidget(m_intervalSpin, 1, 3);

    // Row 2: 复选框
    m_sampleCheck = new QCheckBox("启用留样功能");
    layout->addWidget(m_sampleCheck, 2, 0);

    QWidget* sampleBox = new QWidget();
    QHBoxLayout* sLayout = new QHBoxLayout(sampleBox);
    sLayout->setContentsMargins(0, 0, 0, 0);
    sLayout->setSpacing(12);
    QLabel* sLabel = createLabel("留样杯号");
    sLabel->setEnabled(false);
    sLayout->addWidget(sLabel);
    m_sampleCupSpin = new QSpinBox();
    m_sampleCupSpin->setEnabled(false);
    m_sampleCupSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    sLayout->addWidget(m_sampleCupSpin);
    layout->addWidget(sampleBox, 2, 1);
    connect(m_sampleCheck, &QCheckBox::toggled, [=](bool checked) {
        m_sampleCupSpin->setEnabled(checked);
        sLabel->setEnabled(checked);
        });

    m_spareCheck = new QCheckBox("启用备料功能");
    layout->addWidget(m_spareCheck, 2, 2);

    QWidget* spareBox = new QWidget();
    QHBoxLayout* spLayout = new QHBoxLayout(spareBox);
    spLayout->setContentsMargins(0, 0, 0, 0);
    spLayout->setSpacing(12);
    QLabel* spLabel = createLabel("备料杯号");
    spLabel->setEnabled(false);
    spLayout->addWidget(spLabel);
    m_spareCupSpin = new QSpinBox();
    m_spareCupSpin->setEnabled(false);
    m_spareCupSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    spLayout->addWidget(m_spareCupSpin);
    layout->addWidget(spareBox, 2, 3);
    connect(m_spareCheck, &QCheckBox::toggled, [=](bool checked) {
        m_spareCupSpin->setEnabled(checked);
        spLabel->setEnabled(checked);
        });

    return widget;
}

void RecipePage::addToleranceRow(QGridLayout* layout, int row, const QString& title, const QString& unit,
    QDoubleSpinBox** std, QDoubleSpinBox** upDev, QDoubleSpinBox** lowDev,
    QDoubleSpinBox** upLim, QDoubleSpinBox** lowLim)
{
    QLabel* label = new QLabel(title);
    layout->addWidget(label, row, 0);

    auto createSpin = [&](QDoubleSpinBox** ptr) {
        *ptr = new QDoubleSpinBox();
        (*ptr)->setRange(0.00, 9999.99);
        (*ptr)->setDecimals(2);
        (*ptr)->setSuffix(" " + unit);
        (*ptr)->setAlignment(Qt::AlignCenter);
        (*ptr)->setButtonSymbols(QAbstractSpinBox::NoButtons);
        return *ptr;
        };

    layout->addWidget(createSpin(std), row, 1);
    layout->addWidget(createSpin(upDev), row, 2);
    layout->addWidget(createSpin(lowDev), row, 3);
    layout->addWidget(createSpin(upLim), row, 4);
    layout->addWidget(createSpin(lowLim), row, 5);
}

QWidget* RecipePage::createPLCPanel()
{
    QWidget* container = new QWidget();
    container->setStyleSheet("background-color: #F5F7FA;");
    QVBoxLayout* mainLayout = new QVBoxLayout(container);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(20);

    QLabel* info = new QLabel("在此配置与 PLC 寄存器 (D2000-D2050) 通讯的物理参数");
    mainLayout->addWidget(info);

    QGridLayout* layout = new QGridLayout();
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setVerticalSpacing(20);
    layout->setHorizontalSpacing(20);
    layout->setColumnStretch(1, 1);
    layout->setColumnStretch(3, 1);

    auto createLabel = [](QString t) {
        QLabel* l = new QLabel(t);
        return l;
        };

    auto addField = [&](QString name, QString suffix, int r, int c, int range = 100) {
        layout->addWidget(createLabel(name), r, c);
        QSpinBox* sb = new QSpinBox();
        sb->setRange(0, range);
        sb->setSuffix(suffix);
        sb->setButtonSymbols(QAbstractSpinBox::NoButtons);
        layout->addWidget(sb, r, c + 1);
        };

    addField("送料速度", " %", 0, 0);
    addField("振动频率", " Hz", 0, 2);

    layout->addWidget(createLabel("气缸压力"), 1, 0);
    QDoubleSpinBox* pressureSpin = new QDoubleSpinBox();
    pressureSpin->setRange(0, 10);
    pressureSpin->setSuffix(" bar");
    pressureSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    layout->addWidget(pressureSpin, 1, 1);

    mainLayout->addLayout(layout);
    return container;
}

void RecipePage::initStyle()
{
    setStyleSheet(R"(
        /* ==================== 整体背景设为浅蓝色 ==================== */
        QWidget {
            background-color: #F5F7FA;
        }

        /* ==================== GroupBox 样式 - 与主页面一致 ==================== */
        QGroupBox {
            font-weight: bold;
            border: 1px solid #ccc;
            border-radius: 6px;
            margin-top: 10px;
            padding-top: 15px;
            background-color: white;
        }
        QGroupBox::title {
            color: #3A96A8;
            subcontrol-origin: margin;
            subcontrol-position: top left;
            padding: 0 5px;
            left: 10px; 
        }
        
        /* ==================== 折叠面板标题栏 ==================== */
        QToolButton#CollapseHeader {
            background-color: #FFFFFF;
            border: 1px solid #ccc;
            border-radius: 6px;
            padding-left: 15px;
            font-size: 14px;
            font-weight: bold;
            color: #3A96A8;
            text-align: left;
        }
        QToolButton#CollapseHeader:hover {
            background-color: #FFFFFF;
        }
        QToolButton#CollapseHeader:checked {
            background-color: #FFFFFF;
            border-bottom: none;
            border-bottom-left-radius: 0px;
            border-bottom-right-radius: 0px;
        }
        QToolButton#CollapseHeader::menu-indicator {
            image: none;
        }
        
        /* ==================== 折叠面板内容区域 ==================== */
        QScrollArea {
            border: 1px solid #ccc;
            border-top: none;
            border-bottom-left-radius: 6px;
            border-bottom-right-radius: 6px;
            background-color: #fff;
        }
        QScrollArea > QWidget > QWidget {
            background-color: #fff;
        }
        
        /* ==================== 标签样式 ==================== */
        QLabel {
            font-size: 14px;
            background-color: #F5F7FA;
            color: #3A96A8;
        }
        
        /* ==================== 输入框样式 - 与主页面一致 ==================== */
        QLineEdit {
            padding: 5px;
            border: 1px solid #ccc;
            border-radius: 4px;
            font-size: 14px;
            background-color: #ffffff;
            color: #333333;
        }
        QLineEdit:focus {
            border: 1px solid #52C41A;
        }
        /* 只读状态样式 - 增强对比度 */
        QLineEdit:read-only {
            background-color: #ffffff;
            color: #000000;
            border: 1px solid #dee2e6;
            font-weight: bold;
        }
        
        /* ==================== 下拉框样式 ==================== */
        QComboBox {
            padding: 5px;
            border: 1px solid #ccc;
            border-radius: 4px;
            font-size: 14px;
            min-height: 20px;
            background-color: #ffffff;
            color: #333333;
        }
        QComboBox:focus {
            border: 1px solid #52C41A;
        }
        QComboBox::drop-down {
            border: none;
        }
        /* 禁用状态样式 - 增强对比度 */
        QComboBox:disabled {
            background-color: #ffffff;
            color: #000000;
            border: 1px solid #dee2e6;
            font-weight: bold;
        }
        
        /* ==================== 数字输入框样式 ==================== */
        QSpinBox, QDoubleSpinBox {
            padding: 5px;
            border: 1px solid #ccc;
            border-radius: 4px;
            font-size: 14px;
            background-color: #ffffff;
            color: #333333;
        }
        QSpinBox:focus, QDoubleSpinBox:focus {
            border: 1px solid #52C41A;
        }
        /* 只读状态样式 - 增强对比度 */
        QSpinBox:read-only, QDoubleSpinBox:read-only {
            background-color: #ffffff;
            color: #000000;
            border: 1px solid #dee2e6;
            font-weight: bold;
        }
        /* 禁用状态样式 */
        QSpinBox:disabled, QDoubleSpinBox:disabled {
            background-color: #f0f0f0;
            color: #999999;
        }
        
        /* ==================== 复选框样式 ==================== */
        QCheckBox {
            font-size: 14px;
            color: #333333;
            background-color: transparent;
        }
        /* 禁用状态样式 */
        QCheckBox:disabled {
            color: #495057;
        }
        QCheckBox::indicator {
            width: 18px;
            height: 18px;
            border: 1px solid #ccc;
            border-radius: 3px;
            background-color: #fff;
        }
        QCheckBox::indicator:checked {
            background-color: #3A96A8;
            border-color: #3A96A8;
        }
        QCheckBox::indicator:disabled {
            background-color: #f5f5f5;
        }
        
        /* ==================== 按钮样式 ==================== */
        QPushButton {
            padding: 8px 16px;
            border: 1px solid #ccc;
            border-radius: 4px;
            font-size: 14px;
            background-color: #f0f0f0;
            color: #333;
        }
        QPushButton:hover {
            background-color: #e0e0e0;
            border-color: #999;
        }
        QPushButton:pressed {
            background-color: #d0d0d0;
        }
        
        /* ==================== 滚动条样式 ==================== */
        QScrollBar:vertical {
            border: none;
            background-color: #f0f0f0;
            width: 12px;
            border-radius: 6px;
            margin: 0;
        }
        QScrollBar::handle:vertical {
            background-color: #ccc;
            border-radius: 6px;
            min-height: 30px;
        }
        QScrollBar::handle:vertical:hover {
            background-color: #999;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            border: none;
            background: none;
            height: 0px;
        }
    )");
}

void RecipePage::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);

    // 页面真正显示后，再让所有已展开的折叠面板按实际内容高度重新计算一次
    QTimer::singleShot(0, this, [this]() {
        const auto boxes = findChildren<CollapsibleBox*>();
        for (CollapsibleBox* box : boxes) {
            if (box && box->isExpanded()) {
                box->refreshContentHeight();
            }
        }
    });
}

void RecipePage::onSampleCheckToggled(bool checked)
{
    m_sampleCupSpin->setEnabled(checked);
}

void RecipePage::onSpareCheckToggled(bool checked)
{
    m_spareCupSpin->setEnabled(checked);
}

void RecipePage::onSaveClicked()
{
    // 验证配方名称
    QString recipeName = m_recipeNameEdit->text().trimmed();
    if (recipeName.isEmpty()) {
        QMessageBox::warning(this, "保存失败", "请输入配方名称！");
        m_recipeNameEdit->setFocus();
        return;
    }

    // 如果是新配方（ID为0），生成唯一ID
    if (m_recipeId == 0) {
        m_recipeId = generateUniqueRecipeId();
    }

    // 生成文件名（配方ID_配方名称.json）
    QString fileName = QString("Recipe_%1_%2.json")
        .arg(m_recipeId, 6, 10, QChar('0'))
        .arg(recipeName);

    // 清理文件名中的非法字符
    fileName = fileName.replace(QRegularExpression("[\\\\/:*?\"<>|]"), "_");

    QString filePath = m_recipeDir + "/" + fileName;

    // 询问是否加密保存
    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        "保存配方",
        QString("是否加密保存配方？\n\n配方名称：%1\n配方ID：%2\n保存路径：%3")
            .arg(recipeName)
            .arg(m_recipeId)
            .arg(filePath),
        QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel
    );

    if (reply == QMessageBox::Cancel) {
        return;
    }

    bool encrypt = (reply == QMessageBox::Yes);

    // 保存文件
    if (saveRecipeToFile(filePath, encrypt)) {
        QMessageBox::information(this, "保存成功",
            QString("配方已成功保存！\n\n文件路径：%1\n加密状态：%2")
                .arg(filePath)
                .arg(encrypt ? "已加密" : "未加密"));

        qDebug() << "=== 配方保存成功 ===";
        qDebug() << "配方名称:" << recipeName;
        qDebug() << "配方ID:" << m_recipeId;
        qDebug() << "文件路径:" << filePath;
        qDebug() << "加密状态:" << (encrypt ? "已加密" : "未加密");

        // 保存成功后退出编辑模式
        updateEditState(false);
    }
}

void RecipePage::onModifyClicked()
{
    if (m_isEditing) {
        // 如果当前是编辑模式，点击按钮表示"取消修改"
        QMessageBox::StandardButton result = QMessageBox::question(
            this,
            "取消修改",
            "确定要取消修改吗？\n未保存的更改将丢失。",
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No);

        if (result == QMessageBox::Yes) {
            // 恢复到上一次加载的配方（如果存在）
            if (!m_lastLoadedRecipePath.isEmpty()) {
                restoreLastLoadedRecipe();
            } else {
                // 如果是新建配方且未保存，则清空
                newRecipe(); 
                // newRecipe 会自动进入编辑模式，所以这里需要手动强制退出编辑模式
                // 或者，我们可以简单地清空并禁用
                // 更好的做法是：如果是新建的，取消修改应该回到什么状态？
                // 也许回到"无配方"状态？或者保持新建状态但只读？
                // 简单起见，恢复到初始只读状态
                updateEditState(false);
            }
            updateEditState(false);
        }
    } else {
        // 如果当前是查看模式，点击按钮表示"修改"
        // 获取当前配方名称
        QString recipeName = m_recipeNameEdit->text().trimmed();
        if (recipeName.isEmpty() && m_recipeId == 0) {
             // 如果是空配方，直接进入编辑模式（相当于新建）
             updateEditState(true);
             return;
        }

        // 提示用户确认是否要对当前配方进行修改
        QMessageBox::StandardButton result = QMessageBox::question(
            this,
            "修改确认",
            QString("确定要对配方“%1”进行修改吗？").arg(recipeName.isEmpty() ? "当前配方" : recipeName),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No);

        if (result == QMessageBox::Yes) {
            updateEditState(true);
        }
    }
}

void RecipePage::onCancelClicked()
{
    qDebug() << "取消修改操作";
}

QJsonObject RecipePage::toJsonObject() const
{
    QJsonObject root;
    
    // 配方基本信息
    root["recipeId"] = m_recipeId;
    root["recipeName"] = m_recipeNameEdit->text();
    root["productName"] = m_productNameEdit ? m_productNameEdit->text() : "";
    root["createTime"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    root["version"] = "1.0";
    
    // 基础设定
    QJsonObject basic;
    basic["shape"] = m_shapeCombo->currentText();
    basic["shapeIndex"] = m_shapeCombo->currentIndex();
    basic["count"] = m_countSpin->value();
    basic["detectionMode"] = m_modeCombo->currentText();
    basic["detectionModeIndex"] = m_modeCombo->currentIndex();
    basic["interval"] = m_intervalSpin->value();
    basic["enableSample"] = m_sampleCheck->isChecked();
    basic["sampleCupNo"] = m_sampleCupSpin->value();
    basic["enableSpare"] = m_spareCheck->isChecked();
    basic["spareCupNo"] = m_spareCupSpin->value();
    root["basic"] = basic;
    
    // 质量容差指标
    QJsonObject tolerance;
    
    QJsonObject weight;
    weight["std"] = m_weightStd ? m_weightStd->value() : 0.0;
    weight["upDev"] = m_weightUpDev ? m_weightUpDev->value() : 0.0;
    weight["lowDev"] = m_weightLowDev ? m_weightLowDev->value() : 0.0;
    weight["upLim"] = m_weightUpLim ? m_weightUpLim->value() : 0.0;
    weight["lowLim"] = m_weightLowLim ? m_weightLowLim->value() : 0.0;
    tolerance["weight"] = weight;
    
    QJsonObject thick;
    thick["std"] = m_thickStd ? m_thickStd->value() : 0.0;
    thick["upDev"] = m_thickUpDev ? m_thickUpDev->value() : 0.0;
    thick["lowDev"] = m_thickLowDev ? m_thickLowDev->value() : 0.0;
    thick["upLim"] = m_thickUpLim ? m_thickUpLim->value() : 0.0;
    thick["lowLim"] = m_thickLowLim ? m_thickLowLim->value() : 0.0;
    tolerance["thickness"] = thick;
    
    QJsonObject length;
    length["std"] = m_lenStd ? m_lenStd->value() : 0.0;
    length["upDev"] = m_lenUpDev ? m_lenUpDev->value() : 0.0;
    length["lowDev"] = m_lenLowDev ? m_lenLowDev->value() : 0.0;
    length["upLim"] = m_lenUpLim ? m_lenUpLim->value() : 0.0;
    length["lowLim"] = m_lenLowLim ? m_lenLowLim->value() : 0.0;
    tolerance["length"] = length;
    
    QJsonObject hardness;
    hardness["std"] = m_hardStd ? m_hardStd->value() : 0.0;
    hardness["upDev"] = m_hardUpDev ? m_hardUpDev->value() : 0.0;
    hardness["lowDev"] = m_hardLowDev ? m_hardLowDev->value() : 0.0;
    hardness["upLim"] = m_hardUpLim ? m_hardUpLim->value() : 0.0;
    hardness["lowLim"] = m_hardLowLim ? m_hardLowLim->value() : 0.0;
    tolerance["hardness"] = hardness;
    
    root["tolerance"] = tolerance;
    
    return root;
}

bool RecipePage::saveRecipeToFile(const QString& filePath, bool encrypt)
{
    // 验证配方名称
    QString recipeName = m_recipeNameEdit->text().trimmed();
    if (recipeName.isEmpty()) {
        QMessageBox::warning(this, "保存失败", "配方名称不能为空！");
        return false;
    }
    
    // 生成JSON对象
    QJsonObject jsonObj = toJsonObject();
    QJsonDocument doc(jsonObj);
    
    // 转换为JSON字符串
    QByteArray jsonData = doc.toJson(QJsonDocument::Indented);
    
    // 如果需要加密
    if (encrypt) {
        jsonData = encryptJson(jsonData);
        if (jsonData.isEmpty()) {
            QMessageBox::warning(this, "保存失败", "数据加密失败！");
            return false;
        }
    }
    
    // 写入文件
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "保存失败", 
            QString("无法创建文件：\n%1\n%2").arg(filePath, file.errorString()));
        return false;
    }
    
    file.write(jsonData);
    file.close();
    m_lastLoadedRecipePath = filePath;
    
    return true;
}

bool RecipePage::loadRecipeFromFile(const QString& filePath, bool encrypted)
{
    // 读取文件
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "加载失败", 
            QString("无法读取文件：\n%1\n%2").arg(filePath, file.errorString()));
        return false;
    }
    
    QByteArray fileData = file.readAll();
    file.close();
    
    // 如果需要解密
    if (encrypted) {
        fileData = decryptJson(fileData);
        if (fileData.isEmpty()) {
            QMessageBox::warning(this, "加载失败", "数据解密失败！");
            return false;
        }
    }
    
    // 解析JSON
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(fileData, &error);
    
    if (error.error != QJsonParseError::NoError) {
        QMessageBox::critical(this, "加载失败", 
            QString("JSON解析错误：\n%1").arg(error.errorString()));
        return false;
    }
    
    QJsonObject root = doc.object();
    
    // 加载配方基本信息
    if (root.contains("recipeId") && root["recipeId"].isDouble()) {
        m_recipeId = root["recipeId"].toInt();
    }
    if (root.contains("recipeName") && root["recipeName"].isString()) {
        m_recipeNameEdit->setText(root["recipeName"].toString());
    }
    if (root.contains("productName") && root["productName"].isString()) {
        if (m_productNameEdit) {
            m_productNameEdit->setText(root["productName"].toString());
        }
    } else if (m_productNameEdit) {
        m_productNameEdit->clear();
    }
    
    // 更新标题显示
    updateTitleLabels();

    // 隐藏"新增"状态标识（因为这是加载现有配方）
    if (m_titleStatusLabel) {
        m_titleStatusLabel->hide();
    }
    
    // 加载基础设定
    if (root.contains("basic") && root["basic"].isObject()) {
        QJsonObject basic = root["basic"].toObject();
        
        if (basic.contains("shapeIndex") && basic["shapeIndex"].isDouble()) {
            int index = basic["shapeIndex"].toInt();
            if (index >= 0 && index < m_shapeCombo->count()) {
                m_shapeCombo->setCurrentIndex(index);
            }
        }
        
        if (basic.contains("count") && basic["count"].isDouble()) {
            m_countSpin->setValue(basic["count"].toInt());
        }
        
        if (basic.contains("detectionModeIndex") && basic["detectionModeIndex"].isDouble()) {
            int index = basic["detectionModeIndex"].toInt();
            if (index >= 0 && index < m_modeCombo->count()) {
                m_modeCombo->setCurrentIndex(index);
            }
        }
        
        if (basic.contains("interval") && basic["interval"].isDouble()) {
            m_intervalSpin->setValue(basic["interval"].toInt());
        }
        
        if (basic.contains("enableSample") && basic["enableSample"].isBool()) {
            m_sampleCheck->setChecked(basic["enableSample"].toBool());
        }
        
        if (basic.contains("sampleCupNo") && basic["sampleCupNo"].isDouble()) {
            m_sampleCupSpin->setValue(basic["sampleCupNo"].toInt());
        }
        
        if (basic.contains("enableSpare") && basic["enableSpare"].isBool()) {
            m_spareCheck->setChecked(basic["enableSpare"].toBool());
        }
        
        if (basic.contains("spareCupNo") && basic["spareCupNo"].isDouble()) {
            m_spareCupSpin->setValue(basic["spareCupNo"].toInt());
        }
    }
    
    // 加载质量容差指标
    if (root.contains("tolerance") && root["tolerance"].isObject()) {
        QJsonObject tolerance = root["tolerance"].toObject();
        
        // 片重
        if (tolerance.contains("weight") && tolerance["weight"].isObject()) {
            QJsonObject weight = tolerance["weight"].toObject();
            if (m_weightStd) m_weightStd->setValue(weight["std"].toDouble(0.0));
            if (m_weightUpDev) m_weightUpDev->setValue(weight["upDev"].toDouble(0.0));
            if (m_weightLowDev) m_weightLowDev->setValue(weight["lowDev"].toDouble(0.0));
            if (m_weightUpLim) m_weightUpLim->setValue(weight["upLim"].toDouble(0.0));
            if (m_weightLowLim) m_weightLowLim->setValue(weight["lowLim"].toDouble(0.0));
        }
        
        // 厚度
        if (tolerance.contains("thickness") && tolerance["thickness"].isObject()) {
            QJsonObject thick = tolerance["thickness"].toObject();
            if (m_thickStd) m_thickStd->setValue(thick["std"].toDouble(0.0));
            if (m_thickUpDev) m_thickUpDev->setValue(thick["upDev"].toDouble(0.0));
            if (m_thickLowDev) m_thickLowDev->setValue(thick["lowDev"].toDouble(0.0));
            if (m_thickUpLim) m_thickUpLim->setValue(thick["upLim"].toDouble(0.0));
            if (m_thickLowLim) m_thickLowLim->setValue(thick["lowLim"].toDouble(0.0));
        }
        
        // 长度/直径
        if (tolerance.contains("length") && tolerance["length"].isObject()) {
            QJsonObject length = tolerance["length"].toObject();
            if (m_lenStd) m_lenStd->setValue(length["std"].toDouble(0.0));
            if (m_lenUpDev) m_lenUpDev->setValue(length["upDev"].toDouble(0.0));
            if (m_lenLowDev) m_lenLowDev->setValue(length["lowDev"].toDouble(0.0));
            if (m_lenUpLim) m_lenUpLim->setValue(length["upLim"].toDouble(0.0));
            if (m_lenLowLim) m_lenLowLim->setValue(length["lowLim"].toDouble(0.0));
        }
        
        // 硬度
        if (tolerance.contains("hardness") && tolerance["hardness"].isObject()) {
            QJsonObject hardness = tolerance["hardness"].toObject();
            if (m_hardStd) m_hardStd->setValue(hardness["std"].toDouble(0.0));
            if (m_hardUpDev) m_hardUpDev->setValue(hardness["upDev"].toDouble(0.0));
            if (m_hardLowDev) m_hardLowDev->setValue(hardness["lowDev"].toDouble(0.0));
            if (m_hardUpLim) m_hardUpLim->setValue(hardness["upLim"].toDouble(0.0));
            if (m_hardLowLim) m_hardLowLim->setValue(hardness["lowLim"].toDouble(0.0));
        }
    }
    
    
    // 加载完成后进入查看模式
    updateEditState(false);
    return true;
}

QByteArray RecipePage::encryptJson(const QByteArray& jsonData, const QString& key)
{
    // 预留加密接口
    // 当前使用简单的XOR加密作为示例，实际项目中应使用AES等加密算法
    
    QString encryptionKey = key.isEmpty() ? "PharmQCS_DefaultKey_2024" : key;
    QByteArray keyBytes = encryptionKey.toUtf8();
    QByteArray encrypted = jsonData;
    
    for (int i = 0; i < encrypted.size(); ++i) {
        encrypted[i] = encrypted[i] ^ keyBytes[i % keyBytes.size()];
    }
    
    // 添加加密标识头（可选）
    QByteArray header = "ENCRYPTED:";
    return header + encrypted.toBase64();
}

QByteArray RecipePage::decryptJson(const QByteArray& encryptedData, const QString& key)
{
    // 预留解密接口
    
    // 检查是否有加密标识
    if (!encryptedData.startsWith("ENCRYPTED:")) {
        return encryptedData; // 未加密，直接返回
    }
    
    QByteArray data = encryptedData.mid(10); // 跳过 "ENCRYPTED:" 头
    data = QByteArray::fromBase64(data);
    
    QString decryptionKey = key.isEmpty() ? "PharmQCS_DefaultKey_2024" : key;
    QByteArray keyBytes = decryptionKey.toUtf8();
    QByteArray decrypted = data;
    
    for (int i = 0; i < decrypted.size(); ++i) {
        decrypted[i] = decrypted[i] ^ keyBytes[i % keyBytes.size()];
    }
    
    return decrypted;
}

bool RecipePage::loadRecipeFromFilePath(const QString& filePath)
{
    // 判断文件是否加密（检查文件开头）
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "无法读取文件:" << filePath << file.errorString();
        return false;
    }
    
    QByteArray fileData = file.readAll();
    file.close();
    
    bool encrypted = fileData.startsWith("ENCRYPTED:");
    
    // 加载配方（不显示成功消息，因为是从主页面同步过来的）
    bool success = loadRecipeFromFile(filePath, encrypted);
    if (success) {
        m_lastLoadedRecipePath = filePath;
    }
    return success;
}

void RecipePage::newRecipe()
{
    QMessageBox::StandardButton result = QMessageBox::question(
        this,
        "新建配方确认",
        "新建配方将清空当前页面内容。\n确定要继续吗？",
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);
    if (result != QMessageBox::Yes) {
        return;
    }

    // 清空配方名称
    m_recipeNameEdit->clear();
    if (m_productNameEdit) {
        m_productNameEdit->clear();
    }

    // 重置配方ID为0（新建状态，保存时自动生成）
    m_recipeId = 0;

    // 重置基本信息
    m_shapeCombo->setCurrentIndex(0);
    m_countSpin->setValue(1);
    m_modeCombo->setCurrentIndex(0);
    m_intervalSpin->setValue(1);
    m_sampleCheck->setChecked(false);
    m_sampleCupSpin->setValue(1);
    m_spareCheck->setChecked(false);
    m_spareCupSpin->setValue(1);

    // 重置所有质量容差指标为0
    if (m_weightStd) m_weightStd->setValue(0.0);
    if (m_weightUpDev) m_weightUpDev->setValue(0.0);
    if (m_weightLowDev) m_weightLowDev->setValue(0.0);
    if (m_weightUpLim) m_weightUpLim->setValue(0.0);
    if (m_weightLowLim) m_weightLowLim->setValue(0.0);

    if (m_thickStd) m_thickStd->setValue(0.0);
    if (m_thickUpDev) m_thickUpDev->setValue(0.0);
    if (m_thickLowDev) m_thickLowDev->setValue(0.0);
    if (m_thickUpLim) m_thickUpLim->setValue(0.0);
    if (m_thickLowLim) m_thickLowLim->setValue(0.0);

    if (m_lenStd) m_lenStd->setValue(0.0);
    if (m_lenUpDev) m_lenUpDev->setValue(0.0);
    if (m_lenLowDev) m_lenLowDev->setValue(0.0);
    if (m_lenUpLim) m_lenUpLim->setValue(0.0);
    if (m_lenLowLim) m_lenLowLim->setValue(0.0);

    if (m_hardStd) m_hardStd->setValue(0.0);
    if (m_hardUpDev) m_hardUpDev->setValue(0.0);
    if (m_hardLowDev) m_hardLowDev->setValue(0.0);
    if (m_hardUpLim) m_hardUpLim->setValue(0.0);
    if (m_hardLowLim) m_hardLowLim->setValue(0.0);

    // 更新标题显示
    updateTitleLabels();

    qDebug() << "已清空配方页面，进入新建配方模式";

    // 新建配方自动进入编辑模式，并标记为新建
    updateEditState(true, true);
}

bool RecipePage::restoreLastLoadedRecipe()
{
    if (m_lastLoadedRecipePath.isEmpty()) {
        return false;
    }
    return loadRecipeFromFilePath(m_lastLoadedRecipePath);
}

int RecipePage::generateUniqueRecipeId() const
{
    // 扫描配方目录，找到最大的ID，然后+1
    QDir dir(m_recipeDir);
    if (!dir.exists()) {
        return 1; // 如果目录不存在，返回1
    }
    
    QStringList filters;
    filters << "*.json";
    QFileInfoList fileList = dir.entryInfoList(filters, QDir::Files);
    
    int maxId = 0;
    
    // 遍历所有配方文件，找到最大ID
    for (const QFileInfo& fileInfo : fileList) {
        QString filePath = fileInfo.absoluteFilePath();
        
        // 读取文件
        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            continue;
        }
        
        QByteArray fileData = file.readAll();
        file.close();
        
        // 检查是否加密
        bool encrypted = fileData.startsWith("ENCRYPTED:");
        
        // 如果加密，解密
        if (encrypted) {
            fileData = decryptJson(fileData);
            if (fileData.isEmpty()) {
                continue;
            }
        }
        
        // 解析JSON
        QJsonParseError error;
        QJsonDocument doc = QJsonDocument::fromJson(fileData, &error);
        
        if (error.error != QJsonParseError::NoError) {
            continue;
        }
        
        QJsonObject root = doc.object();
        
        // 读取配方ID
        if (root.contains("recipeId") && root["recipeId"].isDouble()) {
            int id = root["recipeId"].toInt();
            if (id > maxId) {
                maxId = id;
            }
        }
    }
    
    // 返回最大ID+1
    return maxId + 1;
}

void RecipePage::updateTitleLabels()
{
    // 更新产品名称标题
    QString productName = m_productNameEdit ? m_productNameEdit->text().trimmed() : "";
    if (productName.isEmpty()) {
        m_titleProductLabel->setText("产品: --");
    } else {
        m_titleProductLabel->setText(QString("产品: %1").arg(productName));
    }

    // 更新配方名称标题
    QString recipeName = m_recipeNameEdit->text().trimmed();
    if (recipeName.isEmpty()) {
        m_titleRecipeLabel->setText("配方: --");
    } else {
        m_titleRecipeLabel->setText(QString("配方: %1").arg(recipeName));
    }

    // 如果是新建配方且配方名称为空，显示"新增"状态
    if (m_recipeId == 0 && recipeName.isEmpty() && m_titleStatusLabel) {
        m_titleStatusLabel->setText("新增");
        m_titleStatusLabel->show();
    } else if (m_titleStatusLabel && m_titleStatusLabel->text() == "新增" && !recipeName.isEmpty()) {
        // 如果用户开始输入配方名称，隐藏"新增"状态
        m_titleStatusLabel->hide();
    }
}

void RecipePage::updateEditState(bool editable, bool isNewRecipe)
{
    m_isEditing = editable;

    // 1. 更新输入控件状态
    // 将输入框设置为只读来禁用输入，这样可以防止虚拟键盘弹出
    if (m_productNameEdit) {
        m_productNameEdit->setReadOnly(!editable);
        if (!editable) {
            m_productNameEdit->clearFocus();
        }
    }
    if (m_recipeNameEdit) {
        m_recipeNameEdit->setReadOnly(!editable);
        if (!editable) {
            m_recipeNameEdit->clearFocus();
        }
    }

    if (m_detectionPanel) {
        m_detectionPanel->setEnabled(editable);
        // 禁用检测面板中所有输入控件的编辑
        if (!editable) {
            setReadOnlyForChildren(m_detectionPanel, true);
        } else {
            setReadOnlyForChildren(m_detectionPanel, false);
        }
    }
    if (m_plcPanel) {
        m_plcPanel->setEnabled(editable);
        // 禁用PLC面板中所有输入控件的编辑
        if (!editable) {
            setReadOnlyForChildren(m_plcPanel, true);
        } else {
            setReadOnlyForChildren(m_plcPanel, false);
        }
    }

    // 2. 更新按钮状态
    if (m_btnModify) {
        m_btnModify->setText(editable ? "取消修改" : "修改");
        // 设置不同的样式以区分
        if (editable) {
            // 编辑状态：红色
            m_btnModify->setStyleSheet(R"(
                QPushButton {
                    background-color: #FF4D4F;
                    color: #ffffff;
                    border: none;
                    font-weight: bold;
                }
                QPushButton:hover {
                    background-color: #ff7875;
                }
                QPushButton:pressed {
                    background-color: #cf1322;
                }
            )");
        } else {
            // 查看状态：绿色（即使锁定也要显示颜色）
            m_btnModify->setStyleSheet(R"(
                QPushButton {
                    background-color: #1AC46F;
                    color: #ffffff;
                    border: none;
                    font-weight: bold;
                }
                QPushButton:hover {
                    background-color: #17B164;
                }
                QPushButton:pressed {
                    background-color: #149E59;
                }
            )");
        }
    }

    if (m_btnSave) {
        m_btnSave->setEnabled(editable);
    }

    // 3. 更新状态标签
    if (m_titleStatusLabel) {
        if (editable) {
            if (isNewRecipe) {
                // 新建配方状态
                m_titleStatusLabel->setText("新建");
                m_titleStatusLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #FF4D4F; background-color: #FFF2F0; padding: 2px 8px; border-radius: 4px;");
            } else {
                // 编辑现有配方状态
                m_titleStatusLabel->setText("编辑中");
                m_titleStatusLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #FAAD14; background-color: #FFFBE6; padding: 2px 8px; border-radius: 4px;");
            }
            m_titleStatusLabel->show();
        } else {
            m_titleStatusLabel->hide();
        }
    }
}

void RecipePage::onPrintRecipeClicked()
{
    // 发出打印配方请求信号
    emit requestPrintRecipe();
}

void RecipePage::setReadOnlyForChildren(QWidget* parent, bool readOnly)
{
    if (!parent) return;

    // 设置所有 QLineEdit 的只读状态
    QList<QLineEdit*> lineEdits = parent->findChildren<QLineEdit*>();
    for (QLineEdit* edit : lineEdits) {
        edit->setReadOnly(readOnly);
        if (readOnly) {
            edit->clearFocus();
        }
    }

    // 设置所有 QSpinBox 的只读状态
    QList<QSpinBox*> spinBoxes = parent->findChildren<QSpinBox*>();
    for (QSpinBox* spin : spinBoxes) {
        spin->setReadOnly(readOnly);
        if (readOnly) {
            spin->clearFocus();
        }
    }

    // 设置所有 QDoubleSpinBox 的只读状态
    QList<QDoubleSpinBox*> doubleSpinBoxes = parent->findChildren<QDoubleSpinBox*>();
    for (QDoubleSpinBox* spin : doubleSpinBoxes) {
        spin->setReadOnly(readOnly);
        if (readOnly) {
            spin->clearFocus();
        }
    }

    // 注意：QComboBox 不支持只读，只能通过禁用
    QList<QComboBox*> comboBoxes = parent->findChildren<QComboBox*>();
    for (QComboBox* combo : comboBoxes) {
        combo->setEnabled(!readOnly);
        if (readOnly) {
            combo->clearFocus();
        }
    }
}

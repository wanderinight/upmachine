#include "RecipePage.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFrame>
#include <QDebug>
#include <QGraphicsOpacityEffect>
#include <QApplication>
#include <QTimer>

// ========================================================
// CollapsibleBox 实现
// ========================================================
CollapsibleBox::CollapsibleBox(const QString& title, QWidget* content, QWidget* parent)
    : QWidget(parent), m_contentWidget(content)
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // 1. 标题栏按钮
    m_toggleBtn = new QToolButton(this);
    m_toggleBtn->setText(title);
    m_toggleBtn->setCheckable(true);
    m_toggleBtn->setChecked(false);
    m_toggleBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_toggleBtn->setArrowType(Qt::RightArrow);
    m_toggleBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_toggleBtn->setFixedHeight(54);
    m_toggleBtn->setCursor(Qt::PointingHandCursor);
    m_toggleBtn->setObjectName("CollapseHeader");

    // 2. 内容区域包装器
    m_contentArea = new QScrollArea(this);
    m_contentArea->setWidget(m_contentWidget);
    m_contentArea->setFrameShape(QFrame::NoFrame);
    m_contentArea->setWidgetResizable(true);
    m_contentArea->setMaximumHeight(0);
    m_contentArea->setMinimumHeight(0);
    m_contentArea->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Maximum);
    m_contentArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_contentArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    // 3. 动画设置
    m_animGroup = new QParallelAnimationGroup(this);
    m_heightAnim = new QPropertyAnimation(this, "contentHeight");
    m_heightAnim->setDuration(350);
    m_heightAnim->setEasingCurve(QEasingCurve::InOutCubic);
    m_animGroup->addAnimation(m_heightAnim);

    mainLayout->addWidget(m_toggleBtn);
    mainLayout->addWidget(m_contentArea);

    connect(m_toggleBtn, &QToolButton::toggled, this, &CollapsibleBox::onToggled);
}

void CollapsibleBox::onToggled(bool checked)
{
    m_toggleBtn->setArrowType(checked ? Qt::DownArrow : Qt::RightArrow);

    if (checked) {
        // 展开：确保内容完全显示
        // 强制刷新布局
        m_contentWidget->adjustSize();
        m_contentWidget->updateGeometry();

        // 延迟一帧确保布局完成
        QTimer::singleShot(10, this, [this]() {
            // 获取内容实际高度
            int contentHeight = m_contentWidget->sizeHint().height();

            // 如果 sizeHint 不可靠，尝试其他方法
            if (contentHeight < 200) {
                contentHeight = m_contentWidget->minimumSizeHint().height();
            }
            if (contentHeight < 200 && m_contentWidget->layout()) {
                contentHeight = m_contentWidget->layout()->sizeHint().height();
            }

            // 添加额外余量（防止内容被截断）
            contentHeight += 40;

            // 限制最大高度，避免超大内容
            int maxAllowedHeight = 900;
            contentHeight = qMin(contentHeight, maxAllowedHeight);

            qDebug() << "折叠面板展开，计算高度:" << contentHeight;

            // 执行动画
            m_heightAnim->setStartValue(0);
            m_heightAnim->setEndValue(contentHeight);
            m_animGroup->start();
            });
    }
    else {
        // 折叠
        int currentHeight = m_contentArea->maximumHeight();
        m_heightAnim->setStartValue(currentHeight);
        m_heightAnim->setEndValue(0);
        m_animGroup->start();
    }
}

void CollapsibleBox::setContentHeight(int h)
{
    m_contentHeight = h;
    m_contentArea->setMaximumHeight(h);
    m_contentArea->setMinimumHeight(h);
}

void CollapsibleBox::setExpanded(bool expanded)
{
    m_toggleBtn->setChecked(expanded);
}

// ========================================================
// RecipePage 实现
// ========================================================

RecipePage::RecipePage(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
    initStyle();
}

RecipePage::~RecipePage() = default;

void RecipePage::setupUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    QScrollArea* scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    QWidget* scrollContent = new QWidget();
    scrollContent->setObjectName("PageContent");
    QVBoxLayout* contentLayout = new QVBoxLayout(scrollContent);
    contentLayout->setContentsMargins(36, 32, 36, 32);
    contentLayout->setSpacing(20);

    // 创建可折叠区域
    QWidget* detectionPanel = createDetectionPanel();
    CollapsibleBox* detectionBox = new CollapsibleBox("📋 药片检测参数配置", detectionPanel);
    detectionBox->setExpanded(true);
    contentLayout->addWidget(detectionBox);

    QWidget* plcPanel = createPLCPanel();
    CollapsibleBox* plcBox = new CollapsibleBox("⚙️ PLC 下位机控制参数", plcPanel);
    contentLayout->addWidget(plcBox);

    contentLayout->addStretch();

    // 底部按钮栏
    QWidget* bottomBar = new QWidget(this);
    bottomBar->setObjectName("BottomBar");
    bottomBar->setFixedHeight(82);
    QHBoxLayout* btnLayout = new QHBoxLayout(bottomBar);
    btnLayout->setContentsMargins(36, 16, 36, 16);
    btnLayout->setSpacing(16);
    btnLayout->addStretch();

    QPushButton* btnCancel = new QPushButton("取消修改", this);
    btnCancel->setFixedSize(130, 44);
    btnCancel->setObjectName("BtnCancel");
    btnCancel->setCursor(Qt::PointingHandCursor);
    connect(btnCancel, &QPushButton::clicked, this, &RecipePage::onCancelClicked);

    QPushButton* btnSave = new QPushButton("保存配方", this);
    btnSave->setFixedSize(130, 44);
    btnSave->setObjectName("BtnSave");
    btnSave->setCursor(Qt::PointingHandCursor);
    connect(btnSave, &QPushButton::clicked, this, &RecipePage::onSaveClicked);

    btnLayout->addWidget(btnCancel);
    btnLayout->addWidget(btnSave);

    scrollArea->setWidget(scrollContent);
    mainLayout->addWidget(scrollArea);
    mainLayout->addWidget(bottomBar);
}

QWidget* RecipePage::createDetectionPanel()
{
    QWidget* container = new QWidget();
    container->setObjectName("CardWidget");
    QVBoxLayout* layout = new QVBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // 基本信息区域
    QWidget* basicSection = new QWidget();
    basicSection->setObjectName("ContentSection");
    QVBoxLayout* basicLayout = new QVBoxLayout(basicSection);
    basicLayout->setContentsMargins(32, 28, 32, 28);
    basicLayout->setSpacing(24);

    QLabel* subTitle1 = new QLabel("基础设定");
    subTitle1->setObjectName("SubTitle");
    basicLayout->addWidget(subTitle1);

    QWidget* basicInfo = createBasicInfoPanel();
    basicLayout->addWidget(basicInfo);

    layout->addWidget(basicSection);

    // 分割线
    QFrame* line = new QFrame();
    line->setFrameShape(QFrame::HLine);
    line->setObjectName("SectionDivider");
    layout->addWidget(line);

    // 质量指标区域
    QWidget* toleranceSection = new QWidget();
    toleranceSection->setObjectName("ContentSection");
    QVBoxLayout* toleranceLayout = new QVBoxLayout(toleranceSection);
    toleranceLayout->setContentsMargins(32, 28, 32, 32);
    toleranceLayout->setSpacing(24);

    QLabel* subTitle2 = new QLabel("质量容差指标");
    subTitle2->setObjectName("SubTitle");
    toleranceLayout->addWidget(subTitle2);

    // 表格布局
    QGridLayout* grid = new QGridLayout();
    grid->setSpacing(0);
    grid->setContentsMargins(0, 0, 0, 0);

    // 表头
    QStringList headers = { "指标项", "标准值", "允许上偏差", "允许下偏差", "不合格上限", "不合格下限" };
    for (int i = 0; i < headers.size(); ++i) {
        QLabel* h = new QLabel(headers[i]);
        h->setObjectName("TableHeader");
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
    layout->setHorizontalSpacing(48);
    layout->setVerticalSpacing(22);
    layout->setColumnStretch(1, 1);
    layout->setColumnStretch(3, 1);

    auto createLabel = [](QString t) {
        QLabel* l = new QLabel(t);
        l->setObjectName("FieldLabel");
        return l;
        };

    // Row 0
    layout->addWidget(createLabel("药片片型"), 0, 0);
    m_shapeCombo = new QComboBox();
    m_shapeCombo->setObjectName("StyledCombo");
    m_shapeCombo->addItems({ "圆形", "长圆形", "椭圆形", "菱形", "三角形" });
    m_shapeCombo->setCursor(Qt::PointingHandCursor);
    layout->addWidget(m_shapeCombo, 0, 1);

    layout->addWidget(createLabel("药片数量"), 0, 2);
    m_countSpin = new QSpinBox();
    m_countSpin->setObjectName("StyledSpin");
    m_countSpin->setRange(1, 10000);
    m_countSpin->setValue(100);
    m_countSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    layout->addWidget(m_countSpin, 0, 3);

    // Row 1
    layout->addWidget(createLabel("检测方式"), 1, 0);
    m_modeCombo = new QComboBox();
    m_modeCombo->setObjectName("StyledCombo");
    m_modeCombo->addItems({ "默认全检", "只检重量" });
    m_modeCombo->setCursor(Qt::PointingHandCursor);
    layout->addWidget(m_modeCombo, 1, 1);

    layout->addWidget(createLabel("检测间隔"), 1, 2);
    m_intervalSpin = new QSpinBox();
    m_intervalSpin->setObjectName("StyledSpin");
    m_intervalSpin->setRange(0, 1440);
    m_intervalSpin->setValue(30);
    m_intervalSpin->setSuffix(" min");
    m_intervalSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    layout->addWidget(m_intervalSpin, 1, 3);

    // Row 2: 复选框
    m_sampleCheck = new QCheckBox("启用留样功能");
    m_sampleCheck->setObjectName("StyledCheck");
    m_sampleCheck->setCursor(Qt::PointingHandCursor);
    layout->addWidget(m_sampleCheck, 2, 0);

    QWidget* sampleBox = new QWidget();
    QHBoxLayout* sLayout = new QHBoxLayout(sampleBox);
    sLayout->setContentsMargins(0, 0, 0, 0);
    sLayout->setSpacing(12);
    QLabel* sLabel = createLabel("留样杯号");
    sLabel->setObjectName("DependentLabel");
    sLabel->setEnabled(false);
    sLayout->addWidget(sLabel);
    m_sampleCupSpin = new QSpinBox();
    m_sampleCupSpin->setObjectName("StyledSpin");
    m_sampleCupSpin->setEnabled(false);
    m_sampleCupSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    sLayout->addWidget(m_sampleCupSpin);
    layout->addWidget(sampleBox, 2, 1);
    connect(m_sampleCheck, &QCheckBox::toggled, [=](bool checked) {
        m_sampleCupSpin->setEnabled(checked);
        sLabel->setEnabled(checked);
        });

    m_spareCheck = new QCheckBox("启用备料功能");
    m_spareCheck->setObjectName("StyledCheck");
    m_spareCheck->setCursor(Qt::PointingHandCursor);
    layout->addWidget(m_spareCheck, 2, 2);

    QWidget* spareBox = new QWidget();
    QHBoxLayout* spLayout = new QHBoxLayout(spareBox);
    spLayout->setContentsMargins(0, 0, 0, 0);
    spLayout->setSpacing(12);
    QLabel* spLabel = createLabel("备料杯号");
    spLabel->setObjectName("DependentLabel");
    spLabel->setEnabled(false);
    spLayout->addWidget(spLabel);
    m_spareCupSpin = new QSpinBox();
    m_spareCupSpin->setObjectName("StyledSpin");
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
    label->setObjectName("RowHeader");
    layout->addWidget(label, row, 0);

    auto createSpin = [&](QDoubleSpinBox** ptr) {
        *ptr = new QDoubleSpinBox();
        (*ptr)->setObjectName("TableSpin");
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
    container->setObjectName("CardWidget");
    QVBoxLayout* mainLayout = new QVBoxLayout(container);
    mainLayout->setContentsMargins(32, 28, 32, 32);
    mainLayout->setSpacing(24);

    QLabel* info = new QLabel("💡 在此配置与 PLC 寄存器 (D2000-D2050) 通讯的物理参数");
    info->setObjectName("InfoLabel");
    mainLayout->addWidget(info);

    QGridLayout* layout = new QGridLayout();
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setVerticalSpacing(22);
    layout->setHorizontalSpacing(48);
    layout->setColumnStretch(1, 1);
    layout->setColumnStretch(3, 1);

    auto createLabel = [](QString t) {
        QLabel* l = new QLabel(t);
        l->setObjectName("FieldLabel");
        return l;
        };

    auto addField = [&](QString name, QString suffix, int r, int c, int range = 100) {
        layout->addWidget(createLabel(name), r, c);
        QSpinBox* sb = new QSpinBox();
        sb->setObjectName("StyledSpin");
        sb->setRange(0, range);
        sb->setSuffix(suffix);
        sb->setButtonSymbols(QAbstractSpinBox::NoButtons);
        layout->addWidget(sb, r, c + 1);
        };

    addField("送料速度", " %", 0, 0);
    addField("振动频率", " Hz", 0, 2);

    layout->addWidget(createLabel("气缸压力"), 1, 0);
    QDoubleSpinBox* pressureSpin = new QDoubleSpinBox();
    pressureSpin->setObjectName("StyledSpin");
    pressureSpin->setRange(0, 10);
    pressureSpin->setSuffix(" bar");
    pressureSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    layout->addWidget(pressureSpin, 1, 1);

    mainLayout->addLayout(layout);
    return container;
}

void RecipePage::initStyle()
{
    const QString qss = R"(
        /* ==================== 全局样式 ==================== */
        QWidget#PageContent {
            background-color: #F0F2F5;
        }

        /* ==================== 折叠面板标题栏 ==================== */
        QToolButton#CollapseHeader {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #FFFFFF, stop:1 #FAFAFA);
            border: 1px solid #D9D9D9;
            border-radius: 8px;
            padding-left: 20px;
            font-size: 16px;
            font-weight: 600;
            color: #262626;
            text-align: left;
        }
        QToolButton#CollapseHeader:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #F5FAFF, stop:1 #E6F7FF);
            border-color: #40A9FF;
        }
        QToolButton#CollapseHeader:checked {
            background-color: #FFFFFF;
            border-bottom: none;
            border-bottom-left-radius: 0px;
            border-bottom-right-radius: 0px;
            color: #1890FF;
            border-color: #1890FF;
            border-width: 2px;
            padding-left: 19px;
        }
        QToolButton#CollapseHeader::menu-indicator {
            image: none;
        }

        /* ==================== 卡片容器 ==================== */
        QWidget#CardWidget {
            background-color: #FFFFFF;
            border: 2px solid #1890FF;
            border-top: none;
            border-bottom-left-radius: 8px;
            border-bottom-right-radius: 8px;
        }

        QWidget#ContentSection {
            background-color: transparent;
        }

        /* ==================== 分割线 ==================== */
        QFrame#SectionDivider {
            background-color: #F0F0F0;
            min-height: 1px;
            max-height: 1px;
            border: none;
        }

        /* ==================== 标签样式 ==================== */
        QLabel#SubTitle {
            font-size: 15px;
            font-weight: 600;
            color: #1890FF;
            padding: 0 0 12px 0;
            border-bottom: 2px solid #BAE7FF;
        }
        QLabel#FieldLabel {
            font-size: 14px;
            color: #262626;
            font-weight: 500;
            min-width: 80px;
        }
        QLabel#DependentLabel {
            font-size: 14px;
            color: #262626;
            font-weight: 500;
        }
        QLabel#DependentLabel:disabled {
            color: #BFBFBF;
        }
        QLabel#TableHeader {
            color: #595959;
            font-size: 13px;
            font-weight: 600;
            padding: 12px 16px;
            background-color: #FAFAFA;
            border: 1px solid #F0F0F0;
        }
        QLabel#RowHeader {
            font-size: 14px;
            font-weight: 600;
            color: #262626;
            padding: 12px 16px;
            background-color: #F5F5F5;
            border: 1px solid #F0F0F0;
        }
        QLabel#InfoLabel {
            color: #595959;
            font-size: 14px;
            padding: 14px 18px;
            background-color: #E6F7FF;
            border-left: 4px solid #1890FF;
            border-radius: 4px;
        }

        /* ==================== 下拉框样式 ==================== */
        QComboBox#StyledCombo {
            min-height: 42px;
            border: 2px solid #D9D9D9;
            border-radius: 6px;
            padding: 8px 40px 8px 16px;
            background-color: #FFFFFF;
            font-size: 14px;
            color: #262626;
        }
        QComboBox#StyledCombo:hover {
            border-color: #40A9FF;
            background-color: #F5FAFF;
        }
        QComboBox#StyledCombo:focus {
            border-color: #1890FF;
            border-width: 2px;
            background-color: #FFFFFF;
        }
        QComboBox#StyledCombo:disabled {
            background-color: #F5F5F5;
            color: #BFBFBF;
            border-color: #D9D9D9;
        }
        QComboBox#StyledCombo::drop-down {
            subcontrol-origin: padding;
            subcontrol-position: center right;
            width: 38px;
            border: none;
            background: transparent;
        }
        QComboBox#StyledCombo::down-arrow {
            image: none;
            border-left: 6px solid transparent;
            border-right: 6px solid transparent;
            border-top: 7px solid #8C8C8C;
            width: 0;
            height: 0;
            margin-right: 12px;
        }
        QComboBox#StyledCombo::down-arrow:hover {
            border-top-color: #1890FF;
        }
        QComboBox#StyledCombo QAbstractItemView {
            background-color: #FFFFFF;
            border: 2px solid #1890FF;
            border-radius: 6px;
            outline: none;
            padding: 6px 0;
            selection-background-color: #E6F7FF;
            selection-color: #1890FF;
        }
        QComboBox#StyledCombo QAbstractItemView::item {
            min-height: 40px;
            padding: 0 16px;
            color: #262626;
        }
        QComboBox#StyledCombo QAbstractItemView::item:hover {
            background-color: #F5F5F5;
        }
        QComboBox#StyledCombo QAbstractItemView::item:selected {
            background-color: #E6F7FF;
            color: #1890FF;
            font-weight: 600;
        }

        /* ==================== 数字输入框样式 ==================== */
        QSpinBox#StyledSpin, QDoubleSpinBox#StyledSpin {
            min-height: 42px;
            border: 2px solid #D9D9D9;
            border-radius: 6px;
            padding: 8px 16px;
            background-color: #FFFFFF;
            font-size: 14px;
            color: #262626;
        }
        QSpinBox#StyledSpin:hover, QDoubleSpinBox#StyledSpin:hover {
            border-color: #40A9FF;
            background-color: #F5FAFF;
        }
        QSpinBox#StyledSpin:focus, QDoubleSpinBox#StyledSpin:focus {
            border-color: #1890FF;
            border-width: 2px;
            background-color: #FFFFFF;
        }
        QSpinBox#StyledSpin:disabled, QDoubleSpinBox#StyledSpin:disabled {
            background-color: #F5F5F5;
            color: #BFBFBF;
            border-color: #D9D9D9;
        }

        /* ==================== 表格内数字框 ==================== */
        QDoubleSpinBox#TableSpin {
            min-height: 38px;
            border: 1px solid #E8E8E8;
            border-radius: 0px;
            padding: 8px 12px;
            background-color: #FFFFFF;
            font-size: 14px;
            color: #262626;
        }
        QDoubleSpinBox#TableSpin:hover {
            border-color: #40A9FF;
            background-color: #F5FAFF;
            border-width: 2px;
            padding: 7px 11px;
        }
        QDoubleSpinBox#TableSpin:focus {
            border-color: #1890FF;
            border-width: 2px;
            padding: 7px 11px;
            background-color: #FFFFFF;
        }

        /* ==================== 复选框样式 ==================== */
        QCheckBox#StyledCheck {
            spacing: 10px;
            color: #262626;
            font-size: 14px;
            font-weight: 500;
        }
        QCheckBox#StyledCheck::indicator {
            width: 20px;
            height: 20px;
            border-radius: 4px;
            border: 2px solid #D9D9D9;
            background-color: #FFFFFF;
        }
        QCheckBox#StyledCheck::indicator:hover {
            border-color: #40A9FF;
            background-color: #F5FAFF;
        }
        QCheckBox#StyledCheck::indicator:checked {
            background-color: #1890FF;
            border-color: #1890FF;
            image: url(data:image/svg+xml;base64,PHN2ZyB3aWR0aD0iMTQiIGhlaWdodD0iMTAiIHZpZXdCb3g9IjAgMCAxNCAxMCIgZmlsbD0ibm9uZSIgeG1sbnM9Imh0dHA6Ly93d3cudzMub3JnLzIwMDAvc3ZnIj48cGF0aCBkPSJNMSA1TDUgOUwxMyAxIiBzdHJva2U9IndoaXRlIiBzdHJva2Utd2lkdGg9IjIuNSIgc3Ryb2tlLWxpbmVjYXA9InJvdW5kIiBzdHJva2UtbGluZWpvaW49InJvdW5kIi8+PC9zdmc+);
        }
        QCheckBox#StyledCheck::indicator:checked:hover {
            background-color: #40A9FF;
        }

        /* ==================== 底部栏 ==================== */
        QWidget#BottomBar {
            background-color: #FFFFFF;
            border-top: 2px solid #E8E8E8;
        }

        /* ==================== 按钮样式 ==================== */
        QPushButton#BtnSave {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #40A9FF, stop:1 #1890FF);
            color: #FFFFFF;
            border: none;
            border-radius: 6px;
            font-weight: 600;
            font-size: 15px;
        }
        QPushButton#BtnSave:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #69C0FF, stop:1 #40A9FF);
        }
        QPushButton#BtnSave:pressed {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #1890FF, stop:1 #096DD9);
        }

        QPushButton#BtnCancel {
            background-color: #FFFFFF;
            color: #595959;
            border: 2px solid #D9D9D9;
            border-radius: 6px;
            font-size: 15px;
            font-weight: 500;
        }
        QPushButton#BtnCancel:hover {
            color: #1890FF;
            border-color: #40A9FF;
            background-color: #F0F5FF;
        }
        QPushButton#BtnCancel:pressed {
            color: #096DD9;
            border-color: #096DD9;
            background-color: #D6E4FF;
        }

        /* ==================== 滚动条样式 ==================== */
        QScrollBar:vertical {
            background-color: transparent;
            width: 10px;
            margin: 0;
        }
        QScrollBar::handle:vertical {
            background-color: #BFBFBF;
            min-height: 40px;
            border-radius: 5px;
            margin: 2px;
        }
        QScrollBar::handle:vertical:hover {
            background-color: #8C8C8C;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0;
        }
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
            background: none;
        }
    )";
    setStyleSheet(qss);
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
    qDebug() << "=== 保存配方数据 ===";
    qDebug() << "药片片型:" << m_shapeCombo->currentText();
    qDebug() << "药片数量:" << m_countSpin->value();
    qDebug() << "检测方式:" << m_modeCombo->currentText();
    qDebug() << "检测间隔:" << m_intervalSpin->value() << "分钟";
    qDebug() << "标准片重:" << (m_weightStd ? m_weightStd->value() : 0.0) << "g";
    qDebug() << "标准厚度:" << (m_thickStd ? m_thickStd->value() : 0.0) << "mm";
    qDebug() << "==================";
}

void RecipePage::onCancelClicked()
{
    qDebug() << "取消修改操作";
}
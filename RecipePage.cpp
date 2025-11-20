#include "RecipePage.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFrame>
#include <QDebug>
#include <QGraphicsOpacityEffect>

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
    m_toggleBtn->setChecked(false); // 默认折叠
    m_toggleBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_toggleBtn->setArrowType(Qt::RightArrow); // 默认箭头向右
    m_toggleBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_toggleBtn->setFixedHeight(48); // 舒适的点击高度
    m_toggleBtn->setCursor(Qt::PointingHandCursor);
    m_toggleBtn->setObjectName("CollapseHeader"); // 用于CSS样式

    // 2. 内容区域包装器 (ScrollArea 用于裁剪和动画)
    m_contentArea = new QScrollArea(this);
    m_contentArea->setWidget(m_contentWidget);
    m_contentArea->setFrameShape(QFrame::NoFrame);
    m_contentArea->setWidgetResizable(true);
    // 初始高度为0 (折叠状态)
    m_contentArea->setMaximumHeight(0);
    m_contentArea->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    // 3. 动画设置
    m_animGroup = new QParallelAnimationGroup(this);
    m_heightAnim = new QPropertyAnimation(this, "contentHeight");
    m_heightAnim->setDuration(300); // 300ms 动画时长
    m_heightAnim->setEasingCurve(QEasingCurve::OutQuad); // 缓动曲线
    m_animGroup->addAnimation(m_heightAnim);

    mainLayout->addWidget(m_toggleBtn);
    mainLayout->addWidget(m_contentArea);

    connect(m_toggleBtn, &QToolButton::toggled, this, &CollapsibleBox::onToggled);
}

void CollapsibleBox::onToggled(bool checked)
{
    m_toggleBtn->setArrowType(checked ? Qt::DownArrow : Qt::RightArrow);

    // 动态计算内容高度
    int contentHeight = m_contentWidget->sizeHint().height();
    // 给一点余量防止滚动条闪烁
    contentHeight += 10;

    m_heightAnim->setStartValue(checked ? 0 : contentHeight);
    m_heightAnim->setEndValue(checked ? contentHeight : 0);
    m_animGroup->start();
}

void CollapsibleBox::setContentHeight(int h)
{
    m_contentHeight = h;
    m_contentArea->setMaximumHeight(h);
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
    // 主布局
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // 滚动区
    QScrollArea* scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    QWidget* scrollContent = new QWidget();
    scrollContent->setObjectName("PageContent");
    QVBoxLayout* contentLayout = new QVBoxLayout(scrollContent);
    contentLayout->setContentsMargins(32, 32, 32, 32);
    contentLayout->setSpacing(24); // 块与块之间的间距

    // --- 1. 创建可折叠区域：药片检测参数 ---
    // 我们把“基本信息”和“详细指标”合并到一个大的折叠面板中，或者分开，这里演示合并
    QWidget* detectionPanel = createDetectionPanel();
    CollapsibleBox* detectionBox = new CollapsibleBox("药片检测参数配置", detectionPanel);
    detectionBox->setExpanded(true); // 默认展开
    contentLayout->addWidget(detectionBox);

    // --- 2. 创建可折叠区域：下位机控制 ---
    QWidget* plcPanel = createPLCPanel();
    CollapsibleBox* plcBox = new CollapsibleBox("PLC 下位机控制参数", plcPanel);
    contentLayout->addWidget(plcBox);

    contentLayout->addStretch(); // 顶起底部

    // --- 底部按钮栏 ---
    QWidget* bottomBar = new QWidget(this);
    bottomBar->setObjectName("BottomBar");
    bottomBar->setFixedHeight(80);
    QHBoxLayout* btnLayout = new QHBoxLayout(bottomBar);
    btnLayout->setContentsMargins(32, 10, 32, 10);
    btnLayout->setSpacing(16);
    btnLayout->addStretch();

    QPushButton* btnCancel = new QPushButton("取消修改", this);
    btnCancel->setFixedSize(120, 40);
    btnCancel->setObjectName("BtnCancel");
    connect(btnCancel, &QPushButton::clicked, this, &RecipePage::onCancelClicked);

    QPushButton* btnSave = new QPushButton("保存配方", this);
    btnSave->setFixedSize(120, 40);
    btnSave->setObjectName("BtnSave");
    connect(btnSave, &QPushButton::clicked, this, &RecipePage::onSaveClicked);

    btnLayout->addWidget(btnCancel);
    btnLayout->addWidget(btnSave);

    // 组装
    scrollArea->setWidget(scrollContent);
    mainLayout->addWidget(scrollArea);
    mainLayout->addWidget(bottomBar);
}

// 创建检测参数面板（包含基本信息和详细指标）
QWidget* RecipePage::createDetectionPanel()
{
    QWidget* container = new QWidget();
    container->setObjectName("CardWidget"); // 这是一个白色的卡片容器
    QVBoxLayout* layout = new QVBoxLayout(container);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(20);

    // --- A. 内部小标题：基本信息 ---
    QLabel* subTitle1 = new QLabel("基础设定", container);
    subTitle1->setObjectName("SubTitle");
    layout->addWidget(subTitle1);

    QWidget* basicInfo = createBasicInfoPanel();
    layout->addWidget(basicInfo);

    // 分割线
    QFrame* line = new QFrame();
    line->setFrameShape(QFrame::HLine);
    line->setObjectName("HLine");
    layout->addWidget(line);

    // --- B. 内部小标题：容差指标 ---
    QLabel* subTitle2 = new QLabel("质量容差指标", container);
    subTitle2->setObjectName("SubTitle");
    layout->addWidget(subTitle2);

    // 使用 Grid 布局排列所有指标
    QGridLayout* grid = new QGridLayout();
    grid->setSpacing(16);
    // 表头
    QStringList headers = { "指标项", "标准值", "允许上偏差", "允许下偏差", "不合格上限", "不合格下限" };
    for (int i = 0; i < headers.size(); ++i) {
        QLabel* h = new QLabel(headers[i]);
        h->setObjectName("TableHeader");
        if (i > 0) h->setAlignment(Qt::AlignCenter);
        grid->addWidget(h, 0, i);
    }

    // 添加行
    addToleranceRow(grid, 1, "片重", "g", &m_weightStd, &m_weightUpDev, &m_weightLowDev, &m_weightUpLim, &m_weightLowLim);
    addToleranceRow(grid, 2, "厚度", "mm", &m_thickStd, &m_thickUpDev, &m_thickLowDev, &m_thickUpLim, &m_thickLowLim);
    addToleranceRow(grid, 3, "长度/直径", "mm", &m_lenStd, &m_lenUpDev, &m_lenLowDev, &m_lenUpLim, &m_lenLowLim);
    addToleranceRow(grid, 4, "硬度", "N", &m_hardStd, &m_hardUpDev, &m_hardLowDev, &m_hardUpLim, &m_hardLowLim);

    layout->addLayout(grid);
    return container;
}

QWidget* RecipePage::createBasicInfoPanel()
{
    QWidget* widget = new QWidget();
    QGridLayout* layout = new QGridLayout(widget);
    layout->setContentsMargins(0, 10, 0, 10);
    layout->setHorizontalSpacing(40);
    layout->setVerticalSpacing(16);

    auto createLabel = [](QString t) { QLabel* l = new QLabel(t); l->setObjectName("FieldLabel"); return l; };

    // Row 0
    layout->addWidget(createLabel("药片片型"), 0, 0);
    m_shapeCombo = new QComboBox();
    m_shapeCombo->addItems({ "圆形", "长圆形", "椭圆形", "菱形", "三角形" });
    layout->addWidget(m_shapeCombo, 0, 1);

    layout->addWidget(createLabel("药片数量"), 0, 2);
    m_countSpin = new QSpinBox();
    m_countSpin->setRange(1, 10000); m_countSpin->setValue(100);
    layout->addWidget(m_countSpin, 0, 3);

    // Row 1
    layout->addWidget(createLabel("检测方式"), 1, 0);
    m_modeCombo = new QComboBox();
    m_modeCombo->addItems({ "默认全检", "只检重量" });
    layout->addWidget(m_modeCombo, 1, 1);

    layout->addWidget(createLabel("检测间隔"), 1, 2);
    m_intervalSpin = new QSpinBox();
    m_intervalSpin->setRange(0, 1440); m_intervalSpin->setSuffix(" min");
    layout->addWidget(m_intervalSpin, 1, 3);

    // Row 2: Checks
    m_sampleCheck = new QCheckBox("启用留样功能");
    layout->addWidget(m_sampleCheck, 2, 0);

    QWidget* sampleBox = new QWidget();
    QHBoxLayout* sLayout = new QHBoxLayout(sampleBox); sLayout->setContentsMargins(0, 0, 0, 0);
    sLayout->addWidget(createLabel("留样杯号:"));
    m_sampleCupSpin = new QSpinBox(); m_sampleCupSpin->setEnabled(false);
    sLayout->addWidget(m_sampleCupSpin);
    layout->addWidget(sampleBox, 2, 1);
    connect(m_sampleCheck, &QCheckBox::toggled, this, &RecipePage::onSampleCheckToggled);

    m_spareCheck = new QCheckBox("启用备料功能");
    layout->addWidget(m_spareCheck, 2, 2);

    QWidget* spareBox = new QWidget();
    QHBoxLayout* spLayout = new QHBoxLayout(spareBox); spLayout->setContentsMargins(0, 0, 0, 0);
    spLayout->addWidget(createLabel("备料杯号:"));
    m_spareCupSpin = new QSpinBox(); m_spareCupSpin->setEnabled(false);
    spLayout->addWidget(m_spareCupSpin);
    layout->addWidget(spareBox, 2, 3);
    connect(m_spareCheck, &QCheckBox::toggled, this, &RecipePage::onSpareCheckToggled);

    return widget;
}

void RecipePage::addToleranceRow(QGridLayout* layout, int row, const QString& title, const QString& unit,
    QDoubleSpinBox** std, QDoubleSpinBox** upDev, QDoubleSpinBox** lowDev, QDoubleSpinBox** upLim, QDoubleSpinBox** lowLim)
{
    QLabel* label = new QLabel(title);
    label->setObjectName("RowHeader");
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
    container->setObjectName("CardWidget");
    QGridLayout* layout = new QGridLayout(container);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setVerticalSpacing(20);
    layout->setHorizontalSpacing(40);

    QLabel* info = new QLabel("在此配置与 PLC 寄存器 (D2000-D2050) 通讯的物理参数。");
    info->setStyleSheet("color: #8c8c8c; font-style: italic;");
    layout->addWidget(info, 0, 0, 1, 4);

    auto addField = [&](QString name, QString suffix, int r, int c) {
        layout->addWidget(new QLabel(name), r, c);
        QSpinBox* sb = new QSpinBox();
        sb->setRange(0, 100); sb->setSuffix(suffix);
        layout->addWidget(sb, r, c + 1);
        };

    addField("送料速度", " %", 1, 0);
    addField("振动频率", " Hz", 1, 2);
    addField("气缸压力", " bar", 2, 0);
    // ...更多PLC参数

    return container;
}

void RecipePage::initStyle()
{
    const QString qss = R"(
        /* 全局背景 */
        QWidget#PageContent {
            background-color: #F0F2F5; /* 浅灰底色 */
        }
        
        /* 卡片样式 (内容容器) */
        QWidget#CardWidget {
            background-color: #FFFFFF;
            border: 1px solid #E8E8E8;
            border-bottom-left-radius: 8px;
            border-bottom-right-radius: 8px;
            /* 如果想要阴影，可以在C++中使用 QGraphicsDropShadowEffect，QSS很难实现完美阴影 */
        }

        /* 折叠控件标题栏 (按钮) */
        QToolButton#CollapseHeader {
            background-color: #FFFFFF; 
            border: 1px solid #E8E8E8;
            border-radius: 8px; /* 默认圆角 */
            padding-left: 16px;
            font-size: 16px;
            font-weight: bold;
            color: #262626;
            text-align: left;
        }
        /* 展开时，底部变成直角以连接内容 */
        QToolButton#CollapseHeader:checked {
            background-color: #FAFAFA;
            border-bottom: none;
            border-bottom-left-radius: 0px;
            border-bottom-right-radius: 0px;
            color: #1890FF; /* 展开时高亮标题 */
        }
        QToolButton#CollapseHeader:hover {
            background-color: #FAFAFA;
        }

        /* 标签文字 */
        QLabel#SubTitle {
            font-size: 15px;
            font-weight: bold;
            color: #1890FF;
            padding-bottom: 8px;
            border-bottom: 2px solid #E6F7FF;
        }
        QLabel#FieldLabel {
            font-size: 14px;
            color: #595959;
        }
        QLabel#TableHeader {
            color: #8C8C8C;
            font-size: 12px;
            font-weight: bold;
        }
        QLabel#RowHeader {
            font-size: 14px;
            font-weight: bold;
            color: #262626;
        }
        
        /* 分割线 */
        QFrame#HLine {
            color: #E8E8E8;
        }

        /* 输入控件通用样式 */
        QComboBox, QSpinBox, QDoubleSpinBox {
            min-height: 32px;
            border: 1px solid #D9D9D9;
            border-radius: 4px;
            padding: 0 8px;
            background: #FFFFFF;
            selection-background-color: #1890FF;
        }
        QComboBox:hover, QSpinBox:hover, QDoubleSpinBox:hover {
            border-color: #40A9FF;
        }
        QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus {
            border-color: #1890FF;
        }
        QSpinBox:disabled, QDoubleSpinBox:disabled {
            background-color: #F5F5F5;
            color: #BFBFBF;
        }

        /* 底部栏 */
        QWidget#BottomBar {
            background-color: #FFFFFF;
            border-top: 1px solid #E8E8E8;
        }
        
        /* 按钮 */
        QPushButton#BtnSave {
            background-color: #1890FF;
            color: white;
            border: none;
            border-radius: 4px;
            font-weight: bold;
            font-size: 14px;
        }
        QPushButton#BtnSave:hover { background-color: #40A9FF; }
        QPushButton#BtnSave:pressed { background-color: #096DD9; }

        QPushButton#BtnCancel {
            background-color: white;
            color: #595959;
            border: 1px solid #D9D9D9;
            border-radius: 4px;
            font-size: 14px;
        }
        QPushButton#BtnCancel:hover { color: #1890FF; border-color: #40A9FF; }
    )";
    setStyleSheet(qss);
}

// Slot implementations (unchanged logic)
void RecipePage::onSampleCheckToggled(bool checked) { m_sampleCupSpin->setEnabled(checked); }
void RecipePage::onSpareCheckToggled(bool checked) { m_spareCupSpin->setEnabled(checked); }
void RecipePage::onSaveClicked() { qDebug() << "Saving..."; }
void RecipePage::onCancelClicked() { qDebug() << "Cancelled"; }
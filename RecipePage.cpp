#include "RecipePage.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QFrame>
#include <QGroupBox>
#include <QGridLayout>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QPushButton>
#include <QDebug>

RecipePage::RecipePage(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
    initStyle();
}

RecipePage::~RecipePage() = default;

void RecipePage::setupUI()
{
    // 1. 主框架
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // 2. 可滚动区域
    QScrollArea* scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    QWidget* scrollContent = new QWidget();
    scrollContent->setObjectName("ScrollContent");
    QVBoxLayout* contentLayout = new QVBoxLayout(scrollContent);
    contentLayout->setContentsMargins(40, 30, 40, 30);
    contentLayout->setSpacing(24);

    // 3. 添加卡片
    contentLayout->addWidget(createBasicGroup());

    // 指标分组 - 使用更宽松的间距
    QGridLayout* gridLayout = new QGridLayout();
    gridLayout->setSpacing(24);

    gridLayout->addWidget(createToleranceGroup("标准片重", "g",
        &m_weightStd, &m_weightUpDev, &m_weightLowDev, &m_weightUpLim, &m_weightLowLim), 0, 0);

    gridLayout->addWidget(createToleranceGroup("厚度", "mm",
        &m_thickStd, &m_thickUpDev, &m_thickLowDev, &m_thickUpLim, &m_thickLowLim), 0, 1);

    gridLayout->addWidget(createToleranceGroup("长度/直径", "mm",
        &m_lenStd, &m_lenUpDev, &m_lenLowDev, &m_lenUpLim, &m_lenLowLim), 1, 0);

    gridLayout->addWidget(createToleranceGroup("硬度", "N",
        &m_hardStd, &m_hardUpDev, &m_hardLowDev, &m_hardUpLim, &m_hardLowLim), 1, 1);

    contentLayout->addLayout(gridLayout);
    contentLayout->addWidget(createPLCGroup());

    // 底部按钮 - 增加顶部间距
    contentLayout->addSpacing(30);

    QHBoxLayout* btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(16);
    btnLayout->addStretch();

    QPushButton* btnCancel = new QPushButton("取消修改", this);
    btnCancel->setFixedSize(140, 44);
    btnCancel->setObjectName("BtnCancel");
    btnCancel->setCursor(Qt::PointingHandCursor);
    connect(btnCancel, &QPushButton::clicked, this, &RecipePage::onCancelClicked);

    QPushButton* btnSave = new QPushButton("保存配方", this);
    btnSave->setFixedSize(140, 44);
    btnSave->setObjectName("BtnSave");
    btnSave->setCursor(Qt::PointingHandCursor);
    connect(btnSave, &QPushButton::clicked, this, &RecipePage::onSaveClicked);

    btnLayout->addWidget(btnCancel);
    btnLayout->addWidget(btnSave);
    btnLayout->addStretch();

    contentLayout->addLayout(btnLayout);
    contentLayout->addSpacing(20);
    contentLayout->addStretch();

    scrollArea->setWidget(scrollContent);
    mainLayout->addWidget(scrollArea);
}

QGroupBox* RecipePage::createBasicGroup()
{
    QGroupBox* group = new QGroupBox("基本信息", this);
    QGridLayout* layout = new QGridLayout(group);
    layout->setContentsMargins(28, 36, 28, 28);
    layout->setVerticalSpacing(20);
    layout->setHorizontalSpacing(32);
    layout->setColumnStretch(1, 1);
    layout->setColumnStretch(3, 1);

    // 药片片型
    QLabel* shapeLabel = new QLabel("药片片型", group);
    shapeLabel->setObjectName("FieldLabel");
    layout->addWidget(shapeLabel, 0, 0);
    m_shapeCombo = new QComboBox(group);
    m_shapeCombo->addItems({ "圆形", "长圆形", "椭圆形", "菱形", "三角形" });
    m_shapeCombo->setCursor(Qt::PointingHandCursor);
    layout->addWidget(m_shapeCombo, 0, 1);

    // 药片数量
    QLabel* countLabel = new QLabel("药片数量", group);
    countLabel->setObjectName("FieldLabel");
    layout->addWidget(countLabel, 0, 2);
    m_countSpin = new QSpinBox(group);
    m_countSpin->setRange(1, 10000);
    m_countSpin->setValue(100);
    m_countSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    layout->addWidget(m_countSpin, 0, 3);

    // 检测方式
    QLabel* modeLabel = new QLabel("检测方式", group);
    modeLabel->setObjectName("FieldLabel");
    layout->addWidget(modeLabel, 1, 0);
    m_modeCombo = new QComboBox(group);
    m_modeCombo->addItems({ "默认全检", "只检重量" });
    m_modeCombo->setCursor(Qt::PointingHandCursor);
    layout->addWidget(m_modeCombo, 1, 1);

    // 检测间隔
    QLabel* intervalLabel = new QLabel("检测间隔", group);
    intervalLabel->setObjectName("FieldLabel");
    layout->addWidget(intervalLabel, 1, 2);
    m_intervalSpin = new QSpinBox(group);
    m_intervalSpin->setRange(0, 1440);
    m_intervalSpin->setValue(30);
    m_intervalSpin->setSuffix(" min");
    m_intervalSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    layout->addWidget(m_intervalSpin, 1, 3);

    // 分割线
    QFrame* line = new QFrame(group);
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Plain);
    line->setStyleSheet("background-color: #E8E8E8; min-height: 1px; max-height: 1px;");
    layout->addWidget(line, 2, 0, 1, 4);

    // 留样
    m_sampleCheck = new QCheckBox("是否留样", group);
    m_sampleCheck->setCursor(Qt::PointingHandCursor);
    layout->addWidget(m_sampleCheck, 3, 0);

    QLabel* sampleCupLabel = new QLabel("留样杯序号", group);
    sampleCupLabel->setObjectName("FieldLabel");
    layout->addWidget(sampleCupLabel, 3, 2);
    m_sampleCupSpin = new QSpinBox(group);
    m_sampleCupSpin->setEnabled(false);
    m_sampleCupSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    layout->addWidget(m_sampleCupSpin, 3, 3);
    connect(m_sampleCheck, &QCheckBox::toggled, this, &RecipePage::onSampleCheckToggled);

    // 备料
    m_spareCheck = new QCheckBox("是否接备料杯", group);
    m_spareCheck->setCursor(Qt::PointingHandCursor);
    layout->addWidget(m_spareCheck, 4, 0);

    QLabel* spareCupLabel = new QLabel("备料杯序号", group);
    spareCupLabel->setObjectName("FieldLabel");
    layout->addWidget(spareCupLabel, 4, 2);
    m_spareCupSpin = new QSpinBox(group);
    m_spareCupSpin->setEnabled(false);
    m_spareCupSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    layout->addWidget(m_spareCupSpin, 4, 3);
    connect(m_spareCheck, &QCheckBox::toggled, this, &RecipePage::onSpareCheckToggled);

    return group;
}

QGroupBox* RecipePage::createToleranceGroup(const QString& title, const QString& unit,
    QDoubleSpinBox** std, QDoubleSpinBox** upDev,
    QDoubleSpinBox** lowDev, QDoubleSpinBox** upLim,
    QDoubleSpinBox** lowLim)
{
    QGroupBox* group = new QGroupBox(title, this);
    QGridLayout* layout = new QGridLayout(group);
    layout->setContentsMargins(28, 36, 28, 28);
    layout->setVerticalSpacing(18);
    layout->setHorizontalSpacing(16);
    layout->setColumnStretch(1, 1);

    auto createSpin = [=](QDoubleSpinBox** ptr) {
        *ptr = new QDoubleSpinBox(group);
        (*ptr)->setRange(0.00, 9999.99);
        (*ptr)->setDecimals(2);
        (*ptr)->setSuffix(" " + unit);
        (*ptr)->setButtonSymbols(QAbstractSpinBox::NoButtons);
        (*ptr)->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        return *ptr;
        };

    auto createLabel = [=](const QString& text) {
        QLabel* label = new QLabel(text, group);
        label->setObjectName("FieldLabel");
        return label;
        };

    layout->addWidget(createLabel("标准值"), 0, 0);
    layout->addWidget(createSpin(std), 0, 1);

    layout->addWidget(createLabel("允许上偏差"), 1, 0);
    layout->addWidget(createSpin(upDev), 1, 1);

    layout->addWidget(createLabel("允许下偏差"), 2, 0);
    layout->addWidget(createSpin(lowDev), 2, 1);

    layout->addWidget(createLabel("不合格上限"), 3, 0);
    layout->addWidget(createSpin(upLim), 3, 1);

    layout->addWidget(createLabel("不合格下限"), 4, 0);
    layout->addWidget(createSpin(lowLim), 4, 1);

    return group;
}

QGroupBox* RecipePage::createPLCGroup()
{
    QGroupBox* group = new QGroupBox("PLC 预留参数", this);
    group->setObjectName("PLCGroup");

    QGridLayout* layout = new QGridLayout(group);
    layout->setContentsMargins(28, 36, 28, 28);
    layout->setVerticalSpacing(20);
    layout->setHorizontalSpacing(32);
    layout->setColumnStretch(1, 1);
    layout->setColumnStretch(3, 1);

    auto createLabel = [=](const QString& text) {
        QLabel* label = new QLabel(text, group);
        label->setObjectName("FieldLabel");
        return label;
        };

    layout->addWidget(createLabel("送料速度"), 0, 0);
    QSpinBox* speedSpin = new QSpinBox(group);
    speedSpin->setRange(0, 100);
    speedSpin->setSuffix(" %");
    speedSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    layout->addWidget(speedSpin, 0, 1);

    layout->addWidget(createLabel("振动频率"), 0, 2);
    QSpinBox* freqSpin = new QSpinBox(group);
    freqSpin->setRange(0, 100);
    freqSpin->setSuffix(" Hz");
    freqSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    layout->addWidget(freqSpin, 0, 3);

    layout->addWidget(createLabel("气缸压力"), 1, 0);
    QDoubleSpinBox* pressureSpin = new QDoubleSpinBox(group);
    pressureSpin->setRange(0, 10);
    pressureSpin->setSuffix(" bar");
    pressureSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    layout->addWidget(pressureSpin, 1, 1);

    QLabel* note = new QLabel("说明：该区域参数后续可映射至 PLC 寄存器 D2000-D2050", group);
    note->setObjectName("NoteLabel");
    layout->addWidget(note, 2, 0, 1, 4);

    return group;
}

void RecipePage::initStyle()
{
    const QString qss = R"(
        /* ==================== 全局背景 ==================== */
        QWidget#ScrollContent { 
            background-color: #F0F2F5; 
        }
        QScrollArea { 
            border: none; 
            background-color: #F0F2F5; 
        }

        /* ==================== 组框样式 ==================== */
        QGroupBox {
            background-color: #FFFFFF;
            border: 1px solid #E8E8E8;
            border-radius: 8px;
            margin-top: 14px;
            font-family: "Microsoft YaHei", "PingFang SC", "Helvetica Neue", Arial, sans-serif;
            font-size: 14px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            left: 20px;
            padding: 0 8px;
            color: #1890FF;
            font-weight: 600;
            font-size: 15px;
            background-color: #FFFFFF;
        }
        
        /* PLC组特殊样式 */
        QGroupBox#PLCGroup {
            border: 1px dashed #D9D9D9;
            background-color: #FAFAFA;
        }
        QGroupBox#PLCGroup::title {
            color: #8C8C8C;
            background-color: #FAFAFA;
        }

        /* ==================== 标签样式 ==================== */
        QLabel#FieldLabel { 
            color: #262626; 
            font-size: 14px; 
            font-weight: 500;
            min-width: 90px;
        }
        QLabel#NoteLabel {
            color: #8C8C8C; 
            font-style: italic;
            font-size: 13px;
            padding: 8px 0;
        }

        /* ==================== 下拉框样式 ==================== */
        QComboBox {
            min-height: 38px;
            border: 1px solid #D9D9D9;
            border-radius: 4px;
            padding: 4px 32px 4px 12px;
            background-color: #FFFFFF;
            font-size: 14px;
            color: #262626;
        }
        QComboBox:hover { 
            border-color: #40A9FF;
            background-color: #FFFFFF;
        }
        QComboBox:focus { 
            border-color: #1890FF;
            background-color: #FFFFFF;
        }
        QComboBox:disabled {
            background-color: #F5F5F5;
            color: #BFBFBF;
            border-color: #D9D9D9;
        }
        
        /* 下拉箭头 */
        QComboBox::drop-down {
            subcontrol-origin: padding;
            subcontrol-position: center right;
            width: 30px;
            border: none;
            background: transparent;
        }
        QComboBox::down-arrow {
            image: none;
            border-left: 5px solid transparent;
            border-right: 5px solid transparent;
            border-top: 6px solid #8C8C8C;
            width: 0;
            height: 0;
            margin-right: 8px;
        }
        QComboBox::down-arrow:hover {
            border-top-color: #1890FF;
        }
        QComboBox::down-arrow:disabled {
            border-top-color: #D9D9D9;
        }
        
        /* 下拉列表 */
        QComboBox QAbstractItemView {
            background-color: #FFFFFF;
            border: 1px solid #D9D9D9;
            border-radius: 4px;
            outline: none;
            padding: 4px 0;
            selection-background-color: #E6F7FF;
            selection-color: #262626;
        }
        QComboBox QAbstractItemView::item {
            min-height: 36px;
            padding: 0 12px;
            color: #262626;
        }
        QComboBox QAbstractItemView::item:hover {
            background-color: #F5F5F5;
        }
        QComboBox QAbstractItemView::item:selected {
            background-color: #E6F7FF;
            color: #1890FF;
        }

        /* ==================== 数字输入框样式 ==================== */
        QSpinBox, QDoubleSpinBox {
            min-height: 38px;
            border: 1px solid #D9D9D9;
            border-radius: 4px;
            padding: 4px 12px;
            background-color: #FFFFFF;
            font-size: 14px;
            color: #262626;
        }
        QSpinBox:hover, QDoubleSpinBox:hover { 
            border-color: #40A9FF;
        }
        QSpinBox:focus, QDoubleSpinBox:focus {
            border-color: #1890FF;
            background-color: #FFFFFF;
        }
        QSpinBox:disabled, QDoubleSpinBox:disabled {
            background-color: #F5F5F5;
            color: #BFBFBF;
            border-color: #D9D9D9;
        }

        /* ==================== 复选框样式 ==================== */
        QCheckBox {
            spacing: 8px;
            color: #262626;
            font-size: 14px;
            font-weight: 500;
        }
        QCheckBox::indicator {
            width: 18px;
            height: 18px;
            border-radius: 3px;
            border: 1px solid #D9D9D9;
            background-color: #FFFFFF;
        }
        QCheckBox::indicator:hover {
            border-color: #1890FF;
        }
        QCheckBox::indicator:checked {
            background-color: #1890FF;
            border-color: #1890FF;
            image: url(data:image/svg+xml;base64,PHN2ZyB3aWR0aD0iMTIiIGhlaWdodD0iOSIgdmlld0JveD0iMCAwIDEyIDkiIGZpbGw9Im5vbmUiIHhtbG5zPSJodHRwOi8vd3d3LnczLm9yZy8yMDAwL3N2ZyI+PHBhdGggZD0iTTEgNEw0LjUgN0wxMSAxIiBzdHJva2U9IndoaXRlIiBzdHJva2Utd2lkdGg9IjIiIHN0cm9rZS1saW5lY2FwPSJyb3VuZCIgc3Ryb2tlLWxpbmVqb2luPSJyb3VuZCIvPjwvc3ZnPg==);
        }

        /* ==================== 按钮样式 ==================== */
        QPushButton#BtnSave {
            background-color: #1890FF;
            color: #FFFFFF;
            border: none;
            border-radius: 4px;
            font-size: 15px;
            font-weight: 600;
        }
        QPushButton#BtnSave:hover { 
            background-color: #40A9FF;
        }
        QPushButton#BtnSave:pressed { 
            background-color: #096DD9;
        }

        QPushButton#BtnCancel {
            background-color: #FFFFFF;
            color: #595959;
            border: 1px solid #D9D9D9;
            border-radius: 4px;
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
            background-color: #E6F7FF;
        }

        /* ==================== 滚动条样式 ==================== */
        QScrollBar:vertical {
            background-color: #F0F2F5;
            width: 10px;
            margin: 0;
        }
        QScrollBar::handle:vertical {
            background-color: #BFBFBF;
            min-height: 30px;
            border-radius: 5px;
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
    qDebug() << "保存配方:"
        << "片型Index:" << m_shapeCombo->currentIndex()
        << "标准重量:" << (m_weightStd ? m_weightStd->value() : 0.0);
}

void RecipePage::onCancelClicked()
{
    qDebug() << "取消修改";
}
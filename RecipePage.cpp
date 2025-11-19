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

    QWidget* scrollContent = new QWidget();
    scrollContent->setObjectName("ScrollContent");
    QVBoxLayout* contentLayout = new QVBoxLayout(scrollContent);
    contentLayout->setContentsMargins(30, 30, 30, 30);
    contentLayout->setSpacing(20);

    // 3. 添加卡片
    contentLayout->addWidget(createBasicGroup());

    // 指标分组
    QGridLayout* gridLayout = new QGridLayout();
    gridLayout->setSpacing(20);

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

    // 底部按钮
    QHBoxLayout* btnLayout = new QHBoxLayout();
    btnLayout->addStretch();

    QPushButton* btnSave = new QPushButton("保存配方", this);
    btnSave->setFixedSize(150, 50);
    btnSave->setObjectName("BtnSave");
    connect(btnSave, &QPushButton::clicked, this, &RecipePage::onSaveClicked);

    QPushButton* btnCancel = new QPushButton("取消修改", this);
    btnCancel->setFixedSize(150, 50);
    btnCancel->setObjectName("BtnCancel");
    connect(btnCancel, &QPushButton::clicked, this, &RecipePage::onCancelClicked);

    btnLayout->addWidget(btnCancel);
    btnLayout->addWidget(btnSave);

    contentLayout->addSpacing(20);
    contentLayout->addLayout(btnLayout);
    contentLayout->addStretch();

    scrollArea->setWidget(scrollContent);
    mainLayout->addWidget(scrollArea);
}

QGroupBox* RecipePage::createBasicGroup()
{
    QGroupBox* group = new QGroupBox("基本信息", this);
    QGridLayout* layout = new QGridLayout(group);
    layout->setContentsMargins(20, 30, 20, 20);
    layout->setVerticalSpacing(15);
    layout->setHorizontalSpacing(20);

    // 药片片型
    layout->addWidget(new QLabel("药片片型:"), 0, 0);
    m_shapeCombo = new QComboBox(group);
    m_shapeCombo->addItems({ "圆形", "长圆形", "椭圆形", "菱形", "三角形" });
    layout->addWidget(m_shapeCombo, 0, 1);

    // 药片数量
    layout->addWidget(new QLabel("药片数量:"), 0, 2);
    m_countSpin = new QSpinBox(group);
    m_countSpin->setRange(1, 10000);
    m_countSpin->setValue(100);
    layout->addWidget(m_countSpin, 0, 3);

    // 检测方式
    layout->addWidget(new QLabel("检测方式:"), 1, 0);
    m_modeCombo = new QComboBox(group);
    m_modeCombo->addItems({ "默认全检", "只检重量" });
    layout->addWidget(m_modeCombo, 1, 1);

    // 检测间隔
    layout->addWidget(new QLabel("检测间隔(min):"), 1, 2);
    m_intervalSpin = new QSpinBox(group);
    m_intervalSpin->setRange(0, 1440);
    m_intervalSpin->setValue(30);
    layout->addWidget(m_intervalSpin, 1, 3);

    // 分割线
    QFrame* line = new QFrame(group);
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    layout->addWidget(line, 2, 0, 1, 4);

    // 留样
    m_sampleCheck = new QCheckBox("是否留样", group);
    layout->addWidget(m_sampleCheck, 3, 0);

    layout->addWidget(new QLabel("留样杯序号:"), 3, 2);
    m_sampleCupSpin = new QSpinBox(group);
    m_sampleCupSpin->setEnabled(false);
    layout->addWidget(m_sampleCupSpin, 3, 3);
    connect(m_sampleCheck, &QCheckBox::toggled, this, &RecipePage::onSampleCheckToggled);

    // 备料
    m_spareCheck = new QCheckBox("是否接备料杯", group);
    layout->addWidget(m_spareCheck, 4, 0);

    layout->addWidget(new QLabel("备料杯序号:"), 4, 2);
    m_spareCupSpin = new QSpinBox(group);
    m_spareCupSpin->setEnabled(false);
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
    layout->setContentsMargins(20, 30, 20, 20);
    layout->setVerticalSpacing(12);

    auto createSpin = [=](QDoubleSpinBox** ptr) {
        *ptr = new QDoubleSpinBox(group);
        (*ptr)->setRange(0.00, 9999.99);
        (*ptr)->setDecimals(2);
        (*ptr)->setSuffix(" " + unit);
        (*ptr)->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        return *ptr;
        };

    layout->addWidget(new QLabel("标准值:"), 0, 0);
    layout->addWidget(createSpin(std), 0, 1);

    layout->addWidget(new QLabel("允许上偏差:"), 1, 0);
    layout->addWidget(createSpin(upDev), 1, 1);

    layout->addWidget(new QLabel("允许下偏差:"), 2, 0);
    layout->addWidget(createSpin(lowDev), 2, 1);

    layout->addWidget(new QLabel("不合格上限:"), 3, 0);
    layout->addWidget(createSpin(upLim), 3, 1);

    layout->addWidget(new QLabel("不合格下限:"), 4, 0);
    layout->addWidget(createSpin(lowLim), 4, 1);

    return group;
}

QGroupBox* RecipePage::createPLCGroup()
{
    QGroupBox* group = new QGroupBox("PLC 预留参数", this);
    group->setStyleSheet("QGroupBox { border: 1px dashed #999; }");

    QGridLayout* layout = new QGridLayout(group);
    layout->setContentsMargins(20, 30, 20, 20);

    layout->addWidget(new QLabel("送料速度:"), 0, 0);
    QSpinBox* speedSpin = new QSpinBox(group);
    speedSpin->setSuffix(" %");
    layout->addWidget(speedSpin, 0, 1);

    layout->addWidget(new QLabel("振动频率:"), 0, 2);
    QSpinBox* freqSpin = new QSpinBox(group);
    freqSpin->setSuffix(" Hz");
    layout->addWidget(freqSpin, 0, 3);

    layout->addWidget(new QLabel("气缸压力:"), 1, 0);
    QDoubleSpinBox* pressureSpin = new QDoubleSpinBox(group);
    pressureSpin->setSuffix(" bar");
    layout->addWidget(pressureSpin, 1, 1);

    QLabel* note = new QLabel("说明：该区域参数后续可映射至 PLC 寄存器 D2000-D2050", group);
    note->setStyleSheet("color: #666; font-style: italic;");
    layout->addWidget(note, 2, 0, 1, 4);

    return group;
}

void RecipePage::initStyle()
{
    const QString qss = R"(
        QWidget#ScrollContent { background-color: #F5F5F7; }
        QScrollArea { border: none; background-color: #F5F5F7; }

        QGroupBox {
            background-color: #FFFFFF;
            border: 1px solid #DCDFE6;
            border-radius: 8px;
            margin-top: 12px;
            font-family: "Microsoft YaHei";
            font-size: 14px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            left: 16px;
            padding: 0 5px;
            color: #1890FF;
            font-weight: bold;
            font-size: 15px;
        }

        QLabel { color: #606266; font-size: 14px; font-weight: 500; }

        QComboBox, QSpinBox, QDoubleSpinBox {
            min-height: 36px;
            border: 1px solid #DCDFE6;
            border-radius: 4px;
            padding-left: 8px;
            background-color: #FFFFFF;
            font-size: 14px;
        }
        QComboBox:hover, QSpinBox:hover, QDoubleSpinBox:hover { border-color: #409EFF; }
        QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus {
            border-color: #409EFF;
            background-color: #ECF5FF;
        }
        QSpinBox:disabled, QDoubleSpinBox:disabled, QComboBox:disabled {
            background-color: #F5F7FA;
            color: #C0C4CC;
        }

        QPushButton#BtnSave {
            background-color: #1890FF;
            color: white;
            border-radius: 4px;
            font-size: 16px;
            font-weight: bold;
        }
        QPushButton#BtnSave:hover { background-color: #40A9FF; }
        QPushButton#BtnSave:pressed { background-color: #096DD9; }

        QPushButton#BtnCancel {
            background-color: #FFFFFF;
            color: #606266;
            border: 1px solid #DCDFE6;
            border-radius: 4px;
            font-size: 16px;
        }
        QPushButton#BtnCancel:hover {
            color: #409EFF;
            border-color: #c6e2ff;
            background-color: #ecf5ff;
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
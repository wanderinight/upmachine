#include "MainPage.h"
#include <QDebug>

MainPage::MainPage(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    initStyle();

    // Timer for date update
    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, &MainPage::updateDateTime);
    m_timer->start(1000);
    updateDateTime();
}

MainPage::~MainPage()
{
}

void MainPage::setUserInfo(const UserInfo& userInfo)
{
    m_operatorLabel->setText(userInfo.username);
    // Join roles with comma if multiple
    m_permissionLabel->setText(userInfo.roleNames.join(", "));
}

void MainPage::updateDateTime()
{
    m_dateLabel->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
}

void MainPage::setupUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(20);

    // --- Top Info Section ---
    QGroupBox* infoGroup = new QGroupBox("System Status", this);
    QHBoxLayout* infoLayout = new QHBoxLayout(infoGroup);
    
    QLabel* lblOp = new QLabel("Operator:", this);
    m_operatorLabel = new QLabel("-", this);
    
    QLabel* lblPerm = new QLabel("Permission:", this);
    m_permissionLabel = new QLabel("-", this);
    
    QLabel* lblDate = new QLabel("Date:", this);
    m_dateLabel = new QLabel("-", this);

    infoLayout->addWidget(lblOp);
    infoLayout->addWidget(m_operatorLabel);
    infoLayout->addSpacing(20);
    infoLayout->addWidget(lblPerm);
    infoLayout->addWidget(m_permissionLabel);
    infoLayout->addStretch();
    infoLayout->addWidget(lblDate);
    infoLayout->addWidget(m_dateLabel);

    mainLayout->addWidget(infoGroup);

    // --- Product & Recipe Section ---
    QGroupBox* productGroup = new QGroupBox("Product Information", this);
    QGridLayout* productLayout = new QGridLayout(productGroup);
    
    productLayout->addWidget(new QLabel("Product Name:"), 0, 0);
    m_productNameEdit = new QLineEdit(this);
    m_productNameEdit->setReadOnly(true); // Read-only for now
    productLayout->addWidget(m_productNameEdit, 0, 1);

    productLayout->addWidget(new QLabel("Recipe:"), 0, 2);
    m_recipeEdit = new QLineEdit(this);
    m_recipeEdit->setReadOnly(true);
    productLayout->addWidget(m_recipeEdit, 0, 3);

    productLayout->addWidget(new QLabel("Run Mode:"), 1, 0);
    m_runModeEdit = new QLineEdit(this);
    m_runModeEdit->setReadOnly(true);
    productLayout->addWidget(m_runModeEdit, 1, 1);

    productLayout->addWidget(new QLabel("Sample Retention:"), 1, 2);
    m_sampleRetentionEdit = new QLineEdit(this);
    m_sampleRetentionEdit->setReadOnly(true);
    productLayout->addWidget(m_sampleRetentionEdit, 1, 3);

    mainLayout->addWidget(productGroup);

    // --- Real-time Data Section ---
    QGroupBox* dataGroup = new QGroupBox("Real-time Measurements", this);
    QGridLayout* dataLayout = new QGridLayout(dataGroup);

    // Helper to create big value labels
    auto createValueLabel = [this](const QString& title, QLabel*& labelPtr) {
        QFrame* frame = new QFrame(this);
        frame->setFrameStyle(QFrame::StyledPanel | QFrame::Sunken);
        frame->setStyleSheet("background-color: #f0f0f0; border-radius: 5px;");
        
        QVBoxLayout* v = new QVBoxLayout(frame);
        QLabel* titleLbl = new QLabel(title, frame);
        titleLbl->setAlignment(Qt::AlignCenter);
        titleLbl->setStyleSheet("color: #666; font-size: 14px;");
        
        labelPtr = new QLabel("0.00", frame);
        labelPtr->setAlignment(Qt::AlignCenter);
        labelPtr->setStyleSheet("color: #333; font-size: 24px; font-weight: bold;");
        
        v->addWidget(titleLbl);
        v->addWidget(labelPtr);
        return frame;
    };

    dataLayout->addWidget(createValueLabel("Weight (mg)", m_weightLabel), 0, 0);
    dataLayout->addWidget(createValueLabel("Thickness (mm)", m_thicknessLabel), 0, 1);
    dataLayout->addWidget(createValueLabel("Diameter (mm)", m_diameterLabel), 0, 2);
    dataLayout->addWidget(createValueLabel("Hardness (N)", m_hardnessLabel), 0, 3);

    mainLayout->addWidget(dataGroup);

    // --- Machine State Section ---
    QGroupBox* stateGroup = new QGroupBox("Machine State", this);
    QHBoxLayout* stateLayout = new QHBoxLayout(stateGroup);

    stateLayout->addWidget(new QLabel("Material Cup Index:"));
    m_materialCupLabel = new QLabel("0", this);
    m_materialCupLabel->setStyleSheet("font-weight: bold; font-size: 16px;");
    stateLayout->addWidget(m_materialCupLabel);
    
    stateLayout->addSpacing(30);
    
    stateLayout->addWidget(new QLabel("Sample Cup Index:"));
    m_sampleCupLabel = new QLabel("0", this);
    m_sampleCupLabel->setStyleSheet("font-weight: bold; font-size: 16px;");
    stateLayout->addWidget(m_sampleCupLabel);
    
    stateLayout->addStretch();

    mainLayout->addWidget(stateGroup);

    // --- Control Buttons ---
    QHBoxLayout* btnLayout = new QHBoxLayout();
    
    m_startBtn = new QPushButton("START", this);
    m_startBtn->setFixedSize(150, 60);
    m_startBtn->setStyleSheet("background-color: #52C41A; color: white; font-size: 20px; font-weight: bold; border-radius: 8px;");
    
    m_stopBtn = new QPushButton("STOP", this);
    m_stopBtn->setFixedSize(150, 60);
    m_stopBtn->setStyleSheet("background-color: #FF4D4F; color: white; font-size: 20px; font-weight: bold; border-radius: 8px;");

    btnLayout->addStretch();
    btnLayout->addWidget(m_startBtn);
    btnLayout->addSpacing(20);
    btnLayout->addWidget(m_stopBtn);
    btnLayout->addStretch();

    mainLayout->addLayout(btnLayout);
    
    // Connect buttons
    connect(m_startBtn, &QPushButton::clicked, this, &MainPage::onStartClicked);
    connect(m_stopBtn, &QPushButton::clicked, this, &MainPage::onStopClicked);
}

void MainPage::initStyle()
{
    // Basic styling for group boxes
    setStyleSheet(R"(
        QGroupBox {
            font-weight: bold;
            border: 1px solid #ccc;
            border-radius: 6px;
            margin-top: 10px;
            padding-top: 15px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            padding: 0 5px;
            left: 10px; 
        }
        QLabel {
            font-size: 14px;
        }
        QLineEdit {
            padding: 5px;
            border: 1px solid #ccc;
            border-radius: 4px;
        }
    )");
}

void MainPage::onStartClicked()
{
    qDebug() << "Start button clicked";
    // TODO: Implement start logic
}

void MainPage::onStopClicked()
{
    qDebug() << "Stop button clicked";
    // TODO: Implement stop logic
}

#include "CollapsibleBox.h"
#include <QTimer>
#include <QDebug>
#include <QVBoxLayout>
#include <QFrame>

CollapsibleBox::CollapsibleBox(const QString& title, QWidget* parent)
    : QWidget(parent)
    , m_toggleBtn(nullptr)
    , m_contentWidget(nullptr)
    , m_contentArea(nullptr)
    , m_animGroup(nullptr)
    , m_heightAnim(nullptr)
    , m_expanded(true)
    , m_contentHeight(200)
    , m_collapsedHeight(0)
{
    initUI(title);
}

// 兼容性构造函数，用于与RecipePage兼容
CollapsibleBox::CollapsibleBox(const QString& title, QWidget* content, QWidget* parent)
    : QWidget(parent)
    , m_toggleBtn(nullptr)
    , m_contentWidget(nullptr)
    , m_contentArea(nullptr)
    , m_animGroup(nullptr)
    , m_heightAnim(nullptr)
    , m_expanded(false)  // 默认折叠，与原始RecipePage行为一致
    , m_contentHeight(200)
    , m_collapsedHeight(0)
{
    initUI(title);
    if (content) {
        setContentWidget(content);
    }
}

void CollapsibleBox::initUI(const QString& title)
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // 1. 标题栏按钮
    m_toggleBtn = new QToolButton(this);
    m_toggleBtn->setText(title);
    m_toggleBtn->setCheckable(true);
    m_toggleBtn->setChecked(m_expanded);  // 使用m_expanded状态
    m_toggleBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_toggleBtn->setArrowType(m_expanded ? Qt::DownArrow : Qt::RightArrow);
    m_toggleBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_toggleBtn->setFixedHeight(40);
    m_toggleBtn->setCursor(Qt::PointingHandCursor);
    m_toggleBtn->setObjectName("CollapseHeader");

    // 2. 内容区域包装器
    m_contentArea = new QScrollArea(this);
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

void CollapsibleBox::setContentWidget(QWidget* widget)
{
    if (m_contentWidget) {
        m_contentWidget->deleteLater();
    }

    m_contentWidget = widget;
    if (m_contentWidget) {
        m_contentArea->setWidget(m_contentWidget);

        // 强制刷新布局，避免内容高度计算不完整
        m_contentWidget->adjustSize();
        m_contentWidget->updateGeometry();

        // 计算合适的高度
        int contentHeight = 0;
        if (m_contentWidget->layout()) {
            contentHeight = m_contentWidget->layout()->sizeHint().height();
        } else {
            contentHeight = m_contentWidget->sizeHint().height();
        }

        // 添加额外余量（防止内容被截断）
        contentHeight += 40;
        m_contentHeight = qMax(200, contentHeight);

        if (m_expanded) {
            m_contentArea->setMaximumHeight(m_contentHeight);
            m_contentArea->setMinimumHeight(m_contentHeight);
        }
    }
}

void CollapsibleBox::setExpanded(bool expanded)
{
    if (m_expanded == expanded) return;

    m_expanded = expanded;
    m_toggleBtn->setChecked(expanded);

    if (expanded) {
        m_toggleBtn->setArrowType(Qt::DownArrow);
        refreshContentHeight();
    } else {
        m_toggleBtn->setArrowType(Qt::RightArrow);
        int currentHeight = m_contentArea->maximumHeight();
        m_heightAnim->setStartValue(currentHeight);
        m_heightAnim->setEndValue(0);
        m_animGroup->start();
    }
}

void CollapsibleBox::refreshContentHeight()
{
    if (!m_contentWidget || !m_expanded) {
        return;
    }

    // 强制刷新布局，避免内容高度计算不完整
    m_contentWidget->adjustSize();
    m_contentWidget->updateGeometry();

    // 延迟一帧确保布局完成
    QTimer::singleShot(0, this, [this]() {
        int contentHeight = 0;

        // 优先使用布局的 sizeHint（更接近实际完整高度）
        if (m_contentWidget->layout()) {
            contentHeight = m_contentWidget->layout()->sizeHint().height();
        } else {
            contentHeight = m_contentWidget->sizeHint().height();
        }

        // 添加额外余量（防止内容被截断）
        contentHeight += 40;

        qDebug() << "折叠面板重新计算高度:" << contentHeight;

        // 执行动画：从当前高度平滑过渡到目标高度
        int currentHeight = m_contentArea->maximumHeight();
        m_heightAnim->setStartValue(currentHeight);
        m_heightAnim->setEndValue(contentHeight);
        m_animGroup->start();
    });
}

void CollapsibleBox::setContentHeight(int height)
{
    m_contentHeight = height;
    if (m_expanded) {
        m_contentArea->setMaximumHeight(height);
        m_contentArea->setMinimumHeight(height);
    }
}

void CollapsibleBox::toggleCollapsed()
{
    setExpanded(!m_expanded);
}

void CollapsibleBox::onToggled(bool checked)
{
    m_toggleBtn->setArrowType(checked ? Qt::DownArrow : Qt::RightArrow);

    if (checked) {
        // 展开：确保内容完全显示
        refreshContentHeight();
    } else {
        // 折叠
        int currentHeight = m_contentArea->maximumHeight();
        m_heightAnim->setStartValue(currentHeight);
        m_heightAnim->setEndValue(0);
        m_animGroup->start();
    }
}
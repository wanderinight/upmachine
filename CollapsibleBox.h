#pragma once

#include <QWidget>
#include <QScrollArea>
#include <QToolButton>
#include <QParallelAnimationGroup>
#include <QPropertyAnimation>
#include <QVBoxLayout>
#include <QHBoxLayout>

class CollapsibleBox : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(int contentHeight READ contentHeight WRITE setContentHeight)

public:
    explicit CollapsibleBox(const QString& title, QWidget* parent = nullptr);
    // 兼容性构造函数，用于与RecipePage兼容
    explicit CollapsibleBox(const QString& title, QWidget* content, QWidget* parent);
    void setContentWidget(QWidget* widget);
    void setExpanded(bool expanded);
    bool isExpanded() const { return m_expanded; }
    void refreshContentHeight();

    int contentHeight() const { return m_contentHeight; }
    void setContentHeight(int height);

private slots:
    void toggleCollapsed();
    void onToggled(bool checked);

private:
    void initUI(const QString& title);

    QToolButton* m_toggleBtn;
    QWidget* m_contentWidget;
    QScrollArea* m_contentArea;
    QParallelAnimationGroup* m_animGroup;
    QPropertyAnimation* m_heightAnim;
    bool m_expanded;
    int m_contentHeight;
    int m_collapsedHeight;
};
#pragma once

#include <QtWidgets/QMainWindow>
#include <QTimer>
#include <QLabel>
#include <QPushButton>
#include <QToolButton>
#include <QStackedWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMap>
#include <QCloseEvent>

// 前向声明
class RecipePage;

// 定义模块数据的结构体
struct ModuleData {
    QString name;
    QString icon;
    QString color;
};

class PharmQCS : public QMainWindow
{
    Q_OBJECT

public:
    PharmQCS(QWidget* parent = nullptr);
    ~PharmQCS();

protected:
    // 核心功能：拦截关闭事件，防止退出
    void closeEvent(QCloseEvent* event) override;

private slots:
    void updateDateTime();

    // 槽函数：点击主菜单项
    void onMainMenuSelected(int index);

    // 槽函数：点击返回按钮
    void onBackToHome();

private:
    // UI组件
    QWidget* m_topContainer;    // 顶部黑色区域
    QHBoxLayout* m_topLayout;   // 顶部布局（需要动态增删控件）

    QWidget* m_statusBar;       // 中间灰色状态条
    QStackedWidget* m_stackedWidget; // 白色内容区

    QLabel* m_userLabel;     // 用户名
    QLabel* m_dateTimeLabel; // 时间
    QLabel* m_breadCrumb;    // 面包屑导航 (Menu / Template)

    QTimer* m_timer;
    
    RecipePage* m_recipePage; // 配方页面指针

    // 数据配置：存储每个模块的信息 (Key: Index)
    QMap<int, ModuleData> m_modules;

    // 初始化系列函数
    void initData();     // 初始化菜单数据
    void setupUI();
    void initTopHeader();
    void initStatusBar();
    void initContentPages();
    void initStyle();

    // 核心逻辑：根据状态刷新顶部导航栏
    // isSubPage: true=显示子页面模式(返回+当前), false=显示主菜单模式(全部)
    // currentIndex: 当前选中的页面索引
    void updateTopHeader(bool isSubPage, int currentIndex = -1);

    // 辅助函数：创建导航项 Widget
    // isBackBtn: 是否为返回按钮（样式特殊）
    QWidget* createNavItem(const QString& labelText, const QString& iconText, int pageIndex, const QString& colorBar, bool isBackBtn = false);

    // 辅助函数：清空布局中的所有控件
    void clearLayout(QLayout* layout);
};
#pragma once

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QStandardPaths>
#include <QJsonObject>
#include <QJsonDocument>

/**
 * @brief 配方列表页面，提供查看、刷新、修改、删除功能
 */
class RecipeListPage : public QWidget
{
    Q_OBJECT

public:
    explicit RecipeListPage(QWidget* parent = nullptr);

    /**
     * @brief 对外刷新接口，进入页面或删除后可调用
     */
    void refreshRecipes();

signals:
    /**
     * @brief 请求外部载入指定路径的配方
     */
    void requestEditRecipe(const QString& recipePath);

private:
    void setupUI();
    void loadRecipes();
    bool parseRecipeFile(const QString& filePath, QString& recipeName, QString& productName,
        QString& createTime, bool& encrypted) const;
    QWidget* buildActionCell(const QString& filePath);

    QTableWidget* m_tableWidget;
    QLabel* m_emptyHint;
    QPushButton* m_refreshBtn;
    QString m_recipeDir;
};



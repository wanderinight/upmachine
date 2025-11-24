#pragma once

#include <QDialog>
#include <QTableWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QHeaderView>
#include <QFileInfo>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QMessageBox>

/**
 * @brief 配方列表对话框
 * @details 显示所有保存的配方，供用户选择
 */
class RecipeListDialog : public QDialog
{
    Q_OBJECT

public:
    explicit RecipeListDialog(QWidget* parent = nullptr);
    ~RecipeListDialog() = default;

    /**
     * @brief 获取用户选择的配方文件路径
     * @return 如果用户选择了配方，返回文件路径；否则返回空字符串
     */
    QString getSelectedRecipePath() const { return m_selectedPath; }

private slots:
    void onItemDoubleClicked(QTableWidgetItem* item);
    void onOpenClicked();
    void onCancelClicked();
    void refreshRecipeList();

private:
    void setupUI();
    void loadRecipes();
    bool parseRecipeFile(const QString& filePath, QString& recipeId, QString& recipeName, QString& createTime, bool& encrypted);

    QTableWidget* m_tableWidget;
    QPushButton* m_openBtn;
    QPushButton* m_cancelBtn;
    QPushButton* m_refreshBtn;
    QString m_selectedPath;
    QString m_recipeDir;
};


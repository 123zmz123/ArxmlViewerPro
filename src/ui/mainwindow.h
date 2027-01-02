#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMap>
#include <QPoint>

class ArxmlParser;
class ArxmlDatabase;
class QDomElement;
class QStandardItem;
class QTreeView;
class QLineEdit;
class QPushButton;
class QStandardItemModel;
class QDockWidget;
class ChainSearchPanel;

namespace Ui { class MainWindow; }

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    void openDirectory(const QString &dirPath);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private slots:
    void onSearch();
    void onOpenFolder();
    void onFileClicked(const QModelIndex &index);
    void onTreeContextMenu(const QPoint &pos);
    void onBack();
    void onForward();

private:
    enum ItemRolePos {
        RoleUuid     = Qt::UserRole,
        RoleTag      = Qt::UserRole + 1,  // QString  标签名
        RoleFilePath = Qt::UserRole + 2,  // QString  所属文件完整路径
        RoleCurPath  = Qt::UserRole + 3,  // QString  节点短名路径
        RoleFullText = Qt::UserRole + 4,  // QString  引用全路径/文本
    };
    struct NavPosition {
        QString filePath;
        QString curPath;
    };

    void buildTreeFromParser(ArxmlParser &parser, const QString &filePath);
    void walkDomNode(const QDomElement &el, QStandardItem *parent,
                     const QString &pathPrefix, const QString &filePath);
    void setupTitleBar();
    void loadStyleSheet();
    void recordCurrentPosition();
    void navigateToPosition(const NavPosition &pos);
    void showTextDialog(const QString &title, const QString &text);
    QList<NavPosition> searchAllParsersContent(const QString &needle, bool exact, bool caseSensitive);
    void showContentResultsDialog(const QList<NavPosition> &results);
    ArxmlParser *findParserByKeyword(const QString &fileKeyword);
    void showChainSearchDock();

    Ui::MainWindow *ui;
    QString m_currentDir;
    QString m_currentFilePath;

    // 自定义标题栏
    QWidget *m_titleBar;
    QPoint m_dragPos;

    QTreeView *m_fileTree;
    QTreeView *m_treeView;
    QLineEdit *m_searchInput;
    QStandardItemModel *m_fileModel;
    QStandardItemModel *m_treeModel;

    QList<NavPosition> m_backStack;
    QList<NavPosition> m_forwardStack;

    ArxmlDatabase *m_db;
    QMap<QString, ArxmlParser *> m_parsers;

    QDockWidget *m_chainSearchDock = nullptr;
    QPushButton *m_insightBtn  = nullptr;
    ChainSearchPanel *m_chainSearch    = nullptr;
};

#endif // MAINWINDOW_H
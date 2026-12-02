#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>
#include <QResizeEvent>

class QStackedWidget;
class QLineEdit;
class QPushButton;
class QTableView;
class QSqlTableModel;
class QSqlQueryModel;
class QLabel;
class QToolBar;
class QWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onLogin();            // 登录控制
    void onAddPatient();       // 新增患者
    void onDeletePatient();    // 删除患者（带确认）
    void onSaveChanges();      // 提交表格中的修改
    void onRefresh();          // 刷新
    void onSearch();           // 通用查询（QSqlQueryModel）
    void onShowAll();          // 显示全部患者

protected:
    void resizeEvent(QResizeEvent *event) override;  // 窗口缩放时界面元素等比适配

private:
    void buildLoginPage();
    void buildManagePage();
    void applyUiScale();       // 按当前窗口尺寸等比设置卡片宽度与各控件字号
    void setupPatientModel();
    void applyPatientModel();  // 应用患者表模型（隐藏ID列、设置代理、列宽）
    void refreshPatientView(); // 增删改后刷新视图

    QStackedWidget *m_stack = nullptr;

    // 登录页
    QWidget     *m_loginPage  = nullptr;
    QWidget     *m_loginCard  = nullptr;
    QLabel      *m_loginTitle = nullptr;
    QLabel      *m_loginSub   = nullptr;
    QLabel      *m_userLabel  = nullptr;
    QLabel      *m_pwdLabel   = nullptr;
    QLabel      *m_loginDev   = nullptr;
    QLineEdit   *m_userEdit   = nullptr;
    QLineEdit   *m_pwdEdit    = nullptr;
    QPushButton *m_loginBtn   = nullptr;

    // 管理页
    QWidget        *m_managePage = nullptr;
    QToolBar       *m_toolBar    = nullptr;
    QLineEdit      *m_searchEdit = nullptr;
    QTableView     *m_view       = nullptr;
    QSqlTableModel *m_model      = nullptr;
    QSqlQueryModel *m_queryModel = nullptr;
    QLabel         *m_statusLabel = nullptr;

    QString m_currentUser;
};

#endif // MAINWINDOW_H

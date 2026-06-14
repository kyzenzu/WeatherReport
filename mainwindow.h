#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>
#include <QMenu>
#include <QAction>

namespace Ui {
class MainWindow;
}

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = 0);
    ~MainWindow();

protected:
    /* 实现右键退出 */
    void contextMenuEvent(QContextMenuEvent *event) override;

    /* 实现窗口拖动 */
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;

private slots:
    void slotExitApp();
private:
    Ui::MainWindow *ui;

    QMenu* menuExit;
    QAction* actionExit;

    QPoint m_Pos; // 实现窗口拖动会用到的中间值
};

#endif // MAINWINDOW_H

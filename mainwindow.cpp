#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMouseEvent>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    /* 窗口初始化 */
//    this->setWindowFlags(Qt::FramelessWindowHint); // 设置窗口属性无边框
    this->setFixedSize(this->width(), this->height()); // 设置固定宽高
    this->setWindowTitle("【Qt】天气预报");

    /* 添加右击菜单退出操作 */
    menuExit = new QMenu(this);

    actionExit = new QAction(menuExit);
    actionExit->setText("退出");
    actionExit->setIcon(QIcon(":/icons/close.png"));
    connect(actionExit, SIGNAL(triggered(bool)), this, SLOT(slotExitApp()));

    menuExit->addAction(actionExit);
}

MainWindow::~MainWindow()
{
    delete ui;
}

/* 捕获右击菜单事件 */
void MainWindow::contextMenuEvent(QContextMenuEvent *event)
{
    menuExit->exec(QCursor::pos()); // QMenu.exec()以模态形式显示菜单
    event->accept(); // 设置event状态为已解决
}

void MainWindow::mousePressEvent(QMouseEvent *event)
{
    /* 下面提到的所有坐标以及获取坐标的函数都是以整块屏幕左上角作为原点 */
    /* 得到鼠标按下时,鼠标坐标与窗口坐标的差值 */
    m_Pos = (event->globalPos()) - (this->pos());
}

void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    /* 每次鼠标移动要保证
     * 窗口的坐标与鼠标实时坐标的差值
     * 与 mousePressEvent 的得到差值
     * 保持不变 */
    /* 即保证它们的差值是一个定值,这个定值就是前面得到的 m_Pos */
    QPoint movePoint = (event->globalPos()) - m_Pos;
    this->move(movePoint);
}

void MainWindow::slotExitApp()
{
    qApp->exit(0);
}

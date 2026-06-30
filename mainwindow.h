#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>
#include <QMenu>
#include <QAction>
#include <QList>
#include <QLabel>
#include <QNetworkAccessManager>
#include <QTimer>
#include "weathertool.h"
#include "weatherdata.h"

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

    /* 获取和解析API天气数据 */
    void getWeatherInfo(QNetworkAccessManager* manager);
    void parseJson(QByteArray&);

    /* 更新UI界面数据 */
    void updateUIData();

    /* 绘制曲线 */
public:
    bool eventFilter(QObject *watched, QEvent *event) override;
protected:
    void drawSunRiseAndSet();
    void drawTempCurve();

private slots:
    void slotExitApp();
    void slotNetworkRequestFinished(QNetworkReply*);
    void on_toolButtonRefresh_clicked();

    void on_toolButtonSearch_clicked();

    void on_lineEditCity_returnPressed();

private:
    Ui::MainWindow *ui;

    QMenu* menuExit;
    QAction* actionExit;

    QPoint m_Pos; // 实现窗口拖动会用到的中间值

    /* UI */
    QList<QLabel *> forecast_week_labelList;    // 星期
    QList<QLabel *> forecast_date_labelList;    // 日期
    QList<QLabel *> forecast_aqi_labelList;    // 天气指数
    QList<QLabel *> forecast_type_labelList;    // 天气
    QList<QLabel *> forecast_typeIco_labelList;    // 天气图标
    QList<QLabel *> forecast_high_labelList;    // 高温
    QList<QLabel *> forecast_low_labelList;    // 低温

    /* 网络请求 */
    QNetworkAccessManager* networkAccessManager;
    QString url; // 接口链接
    QString city; // 访问的城市
    QString cityTmp; // 临时存放城市名，防止输入错误的城市覆盖原来城市
    WeatherTool weatherTool;

    /* 天气数据 */
    Today today;
    Forecast forecast[6];

    static const QPoint sun[2]; // 日出日落底线
    static const QRect sunRiseAndSet[2]; // 日出日落时间
    static const QRect rect[2]; // 日出日落圆弧

    QTimer* sunTimer;
};

#endif // MAINWINDOW_H

#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMouseEvent>
#include <QMessageBox>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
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

    /* UI初始化 */
    forecast_week_list << ui->labelWeek_0 << ui->labelWeek_1 << ui->labelWeek_2 << ui->labelWeek_3 << ui->labelWeek_4 << ui->labelWeek_5;
    forecast_date_list << ui->labelDate_0 << ui->labelDate_1 << ui->labelDate_2 << ui->labelDate_3 << ui->labelDate_4 << ui->labelDate_5;
    forecast_aqi_list << ui->labelQuality_0 << ui->labelQuality_1 << ui->labelQuality_2 << ui->labelQuality_3 << ui->labelQuality_4 << ui->labelQuality_5;
    forecast_type_list << ui->labelWeatherType_0 << ui->labelWeatherType_1 << ui->labelWeatherType_2 << ui->labelWeatherType_3 << ui->labelWeatherType_4 << ui->labelWeatherType_5;
    forecast_typeIco_list << ui->labelIconWeatherType_0 << ui->labelIconWeatherType_1 << ui->labelIconWeatherType_2 << ui->labelIconWeatherType_3 << ui->labelIconWeatherType_4 << ui->labelIconWeatherType_5;
    forecast_high_list << ui->labelMaxTemp_0 << ui->labelMaxTemp_1 << ui->labelMaxTemp_2 << ui->labelMaxTemp_3 << ui->labelMaxTemp_4 << ui->labelMaxTemp_5;
    forecast_low_list << ui->labelMinTemp_0 << ui->labelMinTemp_1 << ui->labelMinTemp_2 << ui->labelMinTemp_3 << ui->labelMinTemp_4 << ui->labelMinTemp_5;

    // labelWeek和labelDate样式表设置
    for (int i = 0; i < 6; i++) {
        forecast_date_list[i]->setStyleSheet("background-color: rgba(0, 255, 255, 100);");
        forecast_week_list[i]->setStyleSheet("background-color: rgba(0, 255, 255, 100);");
    }
    ui->lineEditCity->setStyleSheet(
        "QLineEdit {"
            "border: 1px solid gray; border-radius: 4px; "
            "background:rgba(47, 47, 47, 130); "
            "color:rgb(255, 255, 255);"
        "}"
        "QLineEdit: hover{border-color:rgb(101, 255, 106);}"
    );

    /* 网络请求初始化 */
    url = "http://t.weather.itboy.net/api/weather/city/";
    city = "长沙";
    cityTmp = city;
    networkAccessManager = new QNetworkAccessManager(this);
    connect(networkAccessManager, SIGNAL(finished(QNetworkReply*)),
            this, SLOT(slotNetworkRequestFinished(QNetworkReply*)));
    this->getWeatherInfo(networkAccessManager);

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

void MainWindow::getWeatherInfo(QNetworkAccessManager* manager) {
    QString citycode = this->weatherTool[this->city];
    if (citycode == "000000000") {
        QMessageBox::warning(this, "错误", "天气：指定城市不存在", QMessageBox::Ok);
        return;
    }
    QUrl url(this->url + citycode);
    manager->get(QNetworkRequest(url));
}

void MainWindow::parseJson(QByteArray &jsonBytes)
{
    QJsonParseError jsonParseError;
    QJsonDocument jsonDocument = QJsonDocument::fromJson(jsonBytes, &jsonParseError);
    if (jsonParseError.error != QJsonParseError::NoError) {
        QMessageBox::warning(this, "错误", "Json解析错误", QMessageBox::Ok);
        return;
    }

    QJsonObject jsonObject = jsonDocument.object();
    QString message = jsonObject.value("message").toString();
    if (!message.contains("success")) {
        QMessageBox::information(this, tr("The information of Json_desc"), "天气: 城市错误", QMessageBox::Ok);
        city = cityTmp;
        return;
    }
    qDebug() << jsonObject;
    this->today = jsonObject; // 赋值运算重载

    // 提取属性data
    QJsonObject data = jsonObject.value("data").toObject();

    // 解析data中的yesterday数据
    QJsonObject yesterday = data.value("yesterday").toObject();
    this->forecast[0] = yesterday;

    // 解析data的forecast数据
    QJsonArray forecastArray = data.value("forecast").toArray();
    for (int i = 0; i < 5; i++) {
        this->forecast[i + 1] = forecastArray[i].toObject();
    }
}

void MainWindow::slotNetworkRequestFinished(QNetworkReply* reply)
{
    QVariant status_code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
    if (reply->error() != QNetworkReply::NoError || status_code != 200) {
        QMessageBox::warning(this, "错误", "天气：请求数据错误，检查网络连接", QMessageBox::Ok);
        return;
    }

    QByteArray jsonBytes = reply->readAll();
    parseJson(jsonBytes);
}



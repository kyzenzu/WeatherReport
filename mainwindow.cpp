#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMouseEvent>
#include <QMessageBox>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QPainter>
#include <QDebug>

#define SPAN_INDEX 3 // 温度曲线间隔指数
#define ORIGIN_SIZE 3 // 温度曲线原点大小
#define TEMPERATURE_STARTING_COORDINATE 30 // 高温平均值起始坐标

// 日出日落底线
const QPoint MainWindow::sun[2] = {
    QPoint(20, 75),
    QPoint(130, 75)
};

// 日出日落时间
const QRect MainWindow::sunRiseAndSet[2] = {
    QRect(0, 80, 50, 20),
    QRect(100, 80, 50, 20)
};

// 日出日落圆弧
const QRect MainWindow::rect[2] = {
    QRect(25, 25, 100, 100), // 虚线圆弧
    QRect(50, 80, 50, 20) // 日出日落文本
};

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
    forecast_week_labelList << ui->labelWeek_0 << ui->labelWeek_1 << ui->labelWeek_2 << ui->labelWeek_3 << ui->labelWeek_4 << ui->labelWeek_5;
    forecast_date_labelList << ui->labelDate_0 << ui->labelDate_1 << ui->labelDate_2 << ui->labelDate_3 << ui->labelDate_4 << ui->labelDate_5;
    forecast_aqi_labelList << ui->labelQuality_0 << ui->labelQuality_1 << ui->labelQuality_2 << ui->labelQuality_3 << ui->labelQuality_4 << ui->labelQuality_5;
    forecast_type_labelList << ui->labelWeatherType_0 << ui->labelWeatherType_1 << ui->labelWeatherType_2 << ui->labelWeatherType_3 << ui->labelWeatherType_4 << ui->labelWeatherType_5;
    forecast_typeIco_labelList << ui->labelIconWeatherType_0 << ui->labelIconWeatherType_1 << ui->labelIconWeatherType_2 << ui->labelIconWeatherType_3 << ui->labelIconWeatherType_4 << ui->labelIconWeatherType_5;
    forecast_high_labelList << ui->labelMaxTemp_0 << ui->labelMaxTemp_1 << ui->labelMaxTemp_2 << ui->labelMaxTemp_3 << ui->labelMaxTemp_4 << ui->labelMaxTemp_5;
    forecast_low_labelList << ui->labelMinTemp_0 << ui->labelMinTemp_1 << ui->labelMinTemp_2 << ui->labelMinTemp_3 << ui->labelMinTemp_4 << ui->labelMinTemp_5;

    // labelWeek和labelDate样式表设置
    for (int i = 0; i < 6; i++) {
        forecast_date_labelList[i]->setStyleSheet("background-color: rgba(0, 255, 255, 100);");
        forecast_week_labelList[i]->setStyleSheet("background-color: rgba(0, 255, 255, 100);");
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
    city = "北京";
    cityTmp = city;
    networkAccessManager = new QNetworkAccessManager(this);
    connect(networkAccessManager, SIGNAL(finished(QNetworkReply*)),
            this, SLOT(slotNetworkRequestFinished(QNetworkReply*)));
    this->getWeatherInfo(networkAccessManager);

    /* Label::update会触发label的Paint事件
     * 由于label安装了MainWindow的事件过滤器
     * 因此触发了Paint事件的label在Label::event()函数中会调用MainWindow::eventFilter()
     * Label::event()处理好所有的eventFilter后会继续调用真正的事件处理函数paintEvent(),但是这个项目用不到,上面直接拦截了
     * 又由于绘制引擎只有在Label::event()中准备好,所以不能在自己写的函数中直接创建QPainter */

    sunTimer = new QTimer(ui->labelSunRiseAndSet);
    connect(sunTimer, SIGNAL(timeout()), ui->labelSunRiseAndSet, SLOT(update()));
//    connect(sunTimer, SIGNAL(timeout()), ui->labelTempCurve, SLOT(update()));

    ui->labelSunRiseAndSet->installEventFilter(this);
    ui->labelTempCurve->installEventFilter(this);
    sunTimer->start(1000);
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

// 自动update
void MainWindow::getWeatherInfo(QNetworkAccessManager* manager) {
    QString citycode = this->weatherTool[this->city];
    if (citycode == "000000000") {
        QMessageBox::warning(this, "错误", "天气：指定城市不存在", QMessageBox::Ok);
        return;
    }
    QUrl url(this->url + citycode);
    manager->get(QNetworkRequest(url));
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
    updateUIData();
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

/* 更新UI界面数据 */
void MainWindow::updateUIData()
{
    // 更新当天情况
    ui->labelDate->setText(today.date);
    ui->labelTemp->setText(today.wendu);
    ui->labelCity->setText(today.city);
    ui->labelWeatherType->setText(today.type);
    ui->labelIconWeatherType->setStyleSheet(tr("image: url(:/weather-icons/day/%1.png);").arg(today.type)+"background-color: rgba(60, 60, 60, 0);");
    ui->labelNotice->setText(today.notice);
    ui->labelHumidity->setText(today.shidu);
    ui->labelPM25->setText(today.pm25);
    ui->labelWindDirection->setText(today.fx);
    ui->labelWindPower->setText(today.fl);
    ui->textBrowserColdIndex->setText(today.ganmao);

    // 更新预报情况
    for (int i = 0; i < 6; i++) {
        forecast_week_labelList[i]->setText(forecast[i].week.right(3));
        forecast_date_labelList[i]->setText(forecast[i].date.left(3));
        forecast_type_labelList[i]->setText(forecast[i].type);
        forecast_high_labelList[i]->setText(forecast[i].high.split(" ").at(1));
        forecast_low_labelList[i]->setText(forecast[i].low.split(" ").at(1));
        forecast_typeIco_labelList[i]->setStyleSheet(tr("image: url(:/weather-icons/day/%1.png)").arg(forecast[i].type));

        if (forecast[i].aqi.toInt() >= 0 && forecast[i].aqi.toInt() <= 50) {
            forecast_aqi_labelList[i]->setText(u8"优质");
            forecast_aqi_labelList[i]->setStyleSheet("color: rgb(0, 255, 0);");
        }
        else if (forecast[i].aqi.toInt() > 50 && forecast[i].aqi.toInt() <= 100) {
            forecast_aqi_labelList[i]->setText(u8"良好");
            forecast_aqi_labelList[i]->setStyleSheet("color: rgb(255, 255, 0);");
        }
        else if (forecast[i].aqi.toInt() > 100 && forecast[i].aqi.toInt() <= 150) {
            forecast_aqi_labelList[i]->setText(u8"轻度污染");
            forecast_aqi_labelList[i]->setStyleSheet("color: rgb(255, 170, 0);");
        }
        else if (forecast[i].aqi.toInt() > 150 && forecast[i].aqi.toInt() <= 200) {
            forecast_aqi_labelList[i]->setText(u8"重度污染");
            forecast_aqi_labelList[i]->setStyleSheet("color: rgb(255, 0, 0);");
        }
        else {
            forecast_aqi_labelList[i]->setText(u8"严重污染");
            forecast_aqi_labelList[i]->setStyleSheet("color: rgb(170, 0, 0);");
        }
    }
    ui->labelTempCurve->update();
}

void MainWindow::drawSunRiseAndSet()
{
    QPainter painter(ui->labelSunRiseAndSet); // 指明在某个label上绘制
    painter.setRenderHint(QPainter::Antialiasing, true); // 设置抗锯齿
//---------------------------------------------------------
    painter.save(); // 保存当前画笔状态 到painter内部栈

    /* 临时改变画笔状态,开始绘制黄色底线 */
    QPen pen = painter.pen();
    pen.setWidthF(0.5); // 设置线条宽度浮点数
    pen.setColor(Qt::yellow);
    painter.setPen(pen);
    painter.drawLine(sun[0], sun[1]);

    painter.restore(); // 恢复画笔状态
//---------------------------------------------------------
    painter.save(); // 保存当前画笔状态

    /* 临时改变画笔状态,开始写底部文字 */
    painter.setFont(QFont("Microsoft Yahei", 8, QFont::Normal));
    painter.setPen(Qt::white);
    if (!today.sunrise.isEmpty() && !today.sunset.isEmpty()) {
        /* 在指定区域绘制文字 */
        painter.drawText(sunRiseAndSet[0], Qt::AlignCenter, today.sunrise);
        painter.drawText(sunRiseAndSet[1], Qt::AlignCenter, today.sunset);
    }
    painter.drawText(rect[1], Qt::AlignCenter, "日出日落");

    painter.restore(); // 恢复画笔状态
//---------------------------------------------------------
    painter.save(); // 保存当前画笔状态

    /* 临时改变画笔状态,开始绘制圆弧 */
    pen.setWidthF(0.5); // 设置线条宽度浮点数
    pen.setColor(Qt::green);
    pen.setStyle(Qt::DotLine);
    painter.setPen(pen);
    painter.drawArc(rect[0], 0 * 16, 180 * 16); // Qt的角度的基数是16分之一

    painter.restore(); // 恢复画笔状态
//---------------------------------------------------------
    /* 填充日升日落圆弧 */
    if (!today.sunrise.isEmpty() && !today.sunset.isEmpty()) {
        painter.setPen(Qt::NoPen); // 关闭笔,就不会绘制出边框
        painter.setBrush(QColor(255, 85, 0, 100)); // 设置笔刷的颜色

        int startAngle, spanAngle; // 起始角度和跨越角度
        QString sunsetTime = today.date + " " + today.sunset;
        if (QDateTime::currentDateTime() > QDateTime::fromString(sunsetTime, "yyyy-MM-dd hh:mm")) {
            startAngle = 0 * 16;
            spanAngle = 180 * 16;
        } else {
            /* 计算起始角度和跨越角度 */
            static QStringList sunriseTime = today.sunrise.split(":");
            static QString sunriseHour = sunriseTime.at(0);
            static QString sunriseMinute = sunriseTime.at(1);

            static QStringList sunsetTime = today.sunset.split(":");
            static QString sunsetHour = sunsetTime.at(0);
            static QString sunsetMinute = sunsetTime.at(1);

            static int sunrise = sunriseHour.toInt() * 60 + sunriseMinute.toInt();
            static int sunset = sunsetHour.toInt() * 60 + sunsetMinute.toInt();
            int now = QTime::currentTime().hour() * 60 + QTime::currentTime().minute();

            startAngle = ((double)(sunset-now) / (sunset-sunrise)) * 180 * 16;
            spanAngle = ((double)(now-sunrise) / (sunset-sunrise)) * 180 * 16;
        }
        if (startAngle >= 0 && spanAngle >= 0)
            painter.drawPie(rect[0], startAngle, spanAngle);
    }
}

void MainWindow::drawTempCurve()
{
    QPainter painter(ui->labelTempCurve);
    painter.setRenderHint(QPainter::Antialiasing, true);

    /* 取每天最高温和最低温的平均值作为绘画点 */
    int totalMaxTemp = 0;
    int maxTemp[6];
    int minTemp[6];

    QString high, low;
    for (int i = 0; i < 6; i++) {
        high = forecast[i].high.split(" ").at(1).split("℃").at(0);
        maxTemp[i] = (int)high.toDouble();
        totalMaxTemp += maxTemp[i];

        low = forecast[i].low.split(" ").at(1).split("℃").at(0);
        minTemp[i] = (int)low.toDouble();
    }
    int averageMaxTemp = (int)(totalMaxTemp / 6.0);

    /* 计算各个点的坐标 */
    int pointX[6] = {35, 103, 172, 241, 310, 379}; // 各个点的x坐标
    int pointYH[6];
    int pointYL[6];
    for (int i = 0; i < 6; i++) {
        pointYH[i] = TEMPERATURE_STARTING_COORDINATE - ( (maxTemp[i] - averageMaxTemp) * SPAN_INDEX);
        qDebug() << pointYH[i];
        pointYL[i] = TEMPERATURE_STARTING_COORDINATE + ( (averageMaxTemp - minTemp[i]) * SPAN_INDEX);
    }

    /* 开始绘制曲线 */
    QPen pen = painter.pen();
    pen.setWidth(1);

    /* 绘制高温曲线 */
    painter.save();
    // 绘制高温曲线起始点
    pen.setColor(QColor(255, 170, 0));
    pen.setStyle(Qt::DotLine);
    painter.setPen(pen);
    painter.setBrush(QColor(255, 170, 0));
    painter.drawEllipse(QPoint(pointX[0], pointYH[0]), ORIGIN_SIZE, ORIGIN_SIZE);
    painter.drawEllipse(QPoint(pointX[1], pointYH[1]), ORIGIN_SIZE, ORIGIN_SIZE);
    painter.drawLine(QPoint(pointX[0], pointYH[0]), QPoint(pointX[1], pointYH[1]));

    pen.setStyle(Qt::SolidLine);
    pen.setWidth(1);
    painter.setPen(pen);
    for (int i = 1; i < 5; i++) {
        painter.drawEllipse(QPoint(pointX[i+1], pointYH[i+1]), ORIGIN_SIZE, ORIGIN_SIZE);
        painter.drawLine(QPoint(pointX[i], pointYH[i]), QPoint(pointX[i+1], pointYH[i+1]));
    }
    painter.restore();

    /* 绘制低温曲线 */
    pen.setColor(QColor(0, 255, 255));
    pen.setStyle(Qt::DotLine);
    painter.setPen(pen);
    painter.setBrush(QColor(0, 255, 255));
    painter.drawEllipse(QPoint(pointX[0], pointYL[0]), ORIGIN_SIZE, ORIGIN_SIZE);
    painter.drawEllipse(QPoint(pointX[1], pointYL[1]), ORIGIN_SIZE, ORIGIN_SIZE);
    painter.drawLine(QPoint(pointX[0], pointYL[0]), QPoint(pointX[1], pointYL[1]));

    pen.setStyle(Qt::SolidLine);
    pen.setWidth(1);
    painter.setPen(pen);
    for (int i = 1; i < 5; i++) {
        painter.drawEllipse(QPoint(pointX[i+1], pointYL[i+1]), ORIGIN_SIZE, ORIGIN_SIZE);
        painter.drawLine(QPoint(pointX[i], pointYL[i]), QPoint(pointX[i+1], pointYL[i+1]));
    }
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == ui->labelSunRiseAndSet && event->type() == QEvent::Paint) {
        drawSunRiseAndSet();
    }
    if (watched == ui->labelTempCurve && event->type() == QEvent::Paint) {
        drawTempCurve();
    }
    return QWidget::eventFilter(watched, event);
}

void MainWindow::on_toolButtonSearch_clicked()
{
    cityTmp = city;
    city = ui->lineEditCity->text();
    getWeatherInfo(this->networkAccessManager);
}

void MainWindow::on_toolButtonRefresh_clicked()
{
    getWeatherInfo(this->networkAccessManager);
}

void MainWindow::on_lineEditCity_returnPressed()
{
    on_toolButtonSearch_clicked();
}

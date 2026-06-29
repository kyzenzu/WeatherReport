#include "weatherdata.h"
#include <QJsonDocument>
#include <QJsonValue>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonParseError>
#include <QDateTime>

Today::Today() {
    date = "0000-00-00";
    city = "null";
    fl = u8"无数据";
    fx = u8"无数据";
    ganmao = u8"无数据";
    notice = u8"无数据";
    pm25 = u8"无数据";
    quality = u8"无数据";
    shidu = u8"无数据";
    sunrise = "00:00";
    sunset = "00:00";
    wendu = "null";
    type = u8"无数据";
}

Today::Today(const QJsonObject& jsonObj)
{
    *this = jsonObj;
}

/* Today today = QJsonObject jsonObj */
Today &Today::operator=(const QJsonObject & jsonObj)
{
    QString dateStr = jsonObj.value("date").toString();
    this->date = QDate::fromString(dateStr,"yyyyMMdd").toString("yyyy-MM-dd");
    this->city =jsonObj.value("cityInfo").toObject().value("city").toString();

    // 解析 data
    QJsonObject dataObj = jsonObj.value("data").toObject();

    this->shidu = dataObj.value("shidu").toString();
    this->pm25 = QString::number( dataObj.value("pm25").toDouble() );
    this->quality = dataObj.value("quality").toString();
    this->wendu = dataObj.value("wendu").toString() + u8"℃";
    this->ganmao = dataObj.value("ganmao").toString();

    QJsonArray forecastArr = dataObj.value("forecast").toArray();
    QJsonObject todayObj = forecastArr.at(0).toObject();

    this->fx = todayObj.value("fx").toString();
    this->fl = todayObj.value("fl").toString();
    this->type = todayObj.value("type").toString();
    this->sunrise = todayObj.value("sunrise").toString();
    this->sunset = todayObj.value("sunset").toString();
    this->notice = todayObj.value("notice").toString();

    return *this;
}

Forecast::Forecast()
{
    aqi = "0";
    date = u8"00 日星期0";
    week = u8"星期0";
    high = u8"高温 0.0℃";
    low = u8"低温 0.0℃";
    type = "undefined";
}

Forecast::Forecast(const QJsonObject &jsonObj)
{
    *this = jsonObj;
}

Forecast &Forecast::operator=(const QJsonObject &jsonObj)
{
    this->date = jsonObj.value("date").toString();
    this->week = jsonObj.value("week").toString();
    this->high = jsonObj.value("high").toString();
    this->low = jsonObj.value("low").toString();
    this->aqi = QString::number( jsonObj.value("aqi").toDouble() );
    this->type = jsonObj.value("type").toString();

    return *this;
}

/*
接口获取JSON对象示例
{
    "message": "success感谢又拍云(upyun.com)提供CDN赞助",
    "status": 200,
    "date": "20260619",
    "time": "2026-06-19 15:21:05",
    "cityInfo": {
        "city": "天津市",
        "citykey": "101030100",
        "parent": "天津",
        "updateTime": "11:22"
    },
    "data": {
        "shidu": "63%",
        "pm25": 33,
        "pm10": 51,
        "quality": "良",
        "wendu": "27.5",
        "ganmao": "极少数敏感人群应减少户外活动",
        "forecast": Array[15],
        "yesterday": Object{...}
    }
}
 */

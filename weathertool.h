#ifndef WEATHERTOOL_H
#define WEATHERTOOL_H

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QJsonArray>
#include <QJsonParseError>
#include <map>
#include <QFile>
#include <QCoreApplication>

class WeatherTool {
public:
    WeatherTool() {
        /* 从citycode.json中读取原始JSON数据 */
        QString fileName = QCoreApplication::applicationDirPath();
        qDebug() << fileName;
        fileName += "/citycode.json";

        QFile file(fileName);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            qDebug() << "打开失败：" << file.errorString();
            qDebug() << "路径：" << fileName;
            qDebug() << "文件是否存在：" << file.exists();
            return;
        }

        QByteArray json = file.readAll();
        qDebug() << fileName;
        file.close();

        /* 先用JDoc读取原始JSON数据 */
        QJsonParseError err;
        QJsonDocument jsonDoc = QJsonDocument::fromJson(json, &err);

        QJsonArray cities = jsonDoc.array();
        for (const QJsonValue& jValue : cities) {
            QJsonObject city = jValue.toObject();
            QString city_code = city.value("city_code").toString();
            QString city_name = city.value("city_name").toString();
            if (!city_code.isEmpty())
                m_CityNameToCode.insert(std::pair<QString, QString>(city_name, city_code));
        }
    }
    QString operator[](const QString& city_name) {
        std::map<QString, QString>::iterator it = m_CityNameToCode.find(city_name);
        if (it != m_CityNameToCode.end())
            return it->second;
        return "000000000";
    }

private:
    std::map<QString, QString> m_CityNameToCode;
};

#endif // WEATHERTOOL_H

#include "mainwindow.h"
#include <QApplication>
#include <QDebug>

int main(int argc, char *argv[])
{
    if(QT_VERSION >= QT_VERSION_CHECK(5,6,0))
        QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling, true);
    QApplication a(argc, argv);
    MainWindow w;
    w.show();

    QString fileName = QCoreApplication::applicationDirPath();
    qDebug() << fileName;

    return a.exec();
}

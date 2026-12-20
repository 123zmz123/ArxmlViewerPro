#include <QApplication>
#include <QIcon>
#include "ui/mainwindow.h"

#include <QCoreApplication>
#include <QDebug>
#include "arxmlparser.h"
#include <QDir>

int main(int argc, char *argv[])
{
    #if 0
        QCoreApplication app(argc, argv);
        qDebug().noquote() << "CWD        :" << QDir::currentPath();
        ArxmlParser parser;
        if(!parser.parseFile("./test1.arxml")) {
            qWarning() << "parse failed";
            return 1;
        }

        qDebug().noquote() << "parsed:" << parser.filePath();

        const QStringList paths = parser.searchContent("Abstr_CanIf_TxConfirmation_Notify",true);
        qDebug() << "matches:" << paths.size();
        for(const QString &p : paths)
            qDebug().noquote() << "  " << p;
        return 0;

    #else
    QApplication app(argc, argv);
    app.setWindowIcon(QIcon(":/ui/icon.png"));

    MainWindow w;
    w.show();

    // 可选：启动时自动打开上次目录
    // w.openDirectory("/home/zmz/cprj/ArxmlViewerPro/AutoSar");

    return app.exec();
    #endif
}
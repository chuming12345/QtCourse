#include "serverwindow.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QCommandLineOption>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setApplicationVersion("多线程聊天室服务器 v1.0  Qt5 / C++  开发者：邬婧文 2024414300230");
    ServerWindow w;

    // 辅助调试：支持命令行自动启动，便于无人值守并发测试
    // 用法：ChatServer.exe --auto --port 8888
    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption autoOpt("auto", "自动启动监听（辅助调试）");
    QCommandLineOption portOpt("port", "监听端口", "port", "8888");
    parser.addOption(autoOpt);
    parser.addOption(portOpt);
    parser.process(a);

    w.show();
    if (parser.isSet(autoOpt))
        w.autoStart(parser.value(portOpt).toUShort());

    return a.exec();
}

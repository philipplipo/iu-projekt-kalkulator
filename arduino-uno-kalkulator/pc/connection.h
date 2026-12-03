#pragma once
#include <QSerialPort>
#include <QTimer>
#include <QStringList>
#include <functional>

class Connection {
public:
    QSerialPort port;
    QTimer timeout, startup;
    QStringList log;
    bool pending = false;
    std::function<void(QString)> update;
    Connection();
    void open(const QString &name);
    void close(const QString &reason);
    void send(const QByteArray &expression);
private:
    QByteArray buffer;
    QString sentExpression;
    void received();
    void record(const QString &direction, const QByteArray &text);
};

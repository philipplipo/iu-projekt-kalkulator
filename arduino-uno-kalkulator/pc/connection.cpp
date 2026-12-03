#include "connection.h"
#include <QDateTime>
#include <QRegularExpression>

Connection::Connection() {
    timeout.setSingleShot(true);
    startup.setSingleShot(true);
    QObject::connect(&startup, &QTimer::timeout, [this] { update("Port geöffnet"); });
    QObject::connect(&timeout, &QTimer::timeout, [this] {
        // Replies carry no request ID. Reconnect after a timeout so a late reply
        // cannot be assigned to the next calculation.
        close("Keine Antwort nach 5 s. Bitte neu verbinden.");
    });
    QObject::connect(&port, &QSerialPort::readyRead, [this] { received(); });
    QObject::connect(&port, &QSerialPort::errorOccurred, [this](QSerialPort::SerialPortError e) {
        if (e == QSerialPort::ResourceError && port.isOpen()) close(port.errorString());
    });
}

void Connection::open(const QString &name) {
    port.setPortName(name);
    port.setBaudRate(9600);
    port.setDataBits(QSerialPort::Data8);
    port.setParity(QSerialPort::NoParity);
    port.setStopBits(QSerialPort::OneStop);
    port.setFlowControl(QSerialPort::NoFlowControl);
    if (!port.open(QIODevice::ReadWrite)) { update(port.errorString()); return; }
    // The UNO bootloader may run briefly when the port is opened.
    startup.start(2000);
    update("Port geöffnet · Startpause …");
}
void Connection::close(const QString &reason) {
    startup.stop(); timeout.stop(); pending = false; buffer.clear();
    if (port.isOpen()) port.close();
    update(reason);
}
void Connection::record(const QString &direction, const QByteArray &text) {
    log << QDateTime::currentDateTime().toString(Qt::ISODateWithMs) + " " +
           direction + " " + QString::fromLatin1(text);
}
void Connection::send(const QByteArray &expression) {
    if (!port.isOpen() || pending || startup.isActive()) return;
    QByteArray line = expression + '\n';
    if (port.write(line) != line.size()) { close("Sendefehler"); return; }
    record("TX", expression);
    // Keep the submitted expression while the user edits the next calculation.
    sentExpression = QString::fromLatin1(expression);
    sentExpression.replace('*', QStringLiteral("×")).replace('/', QStringLiteral("÷"));
    pending = true; timeout.start(5000); update("Warte auf Antwort …");
}
void Connection::received() {
    // A serial read may contain a partial line or several complete replies.
    buffer += port.readAll();
    qsizetype end;
    while ((end = buffer.indexOf('\n')) >= 0) {
        QByteArray line = buffer.left(end); buffer.remove(0, end + 1);
        if (line.endsWith('\r')) line.chop(1);
        record("RX", line);
        if (!pending) continue;
        timeout.stop(); pending = false;
        static const QRegularExpression ok(R"(^OK (-?[0-9]+(?:\.[0-9]{1,6})?)$)");
        auto match = ok.match(QString::fromLatin1(line));
        if (match.hasMatch()) update(sentExpression + " = " + match.captured(1));
        else if (line.startsWith("ERR ")) update(sentExpression + " · Fehler: " + QString::fromLatin1(line.mid(4)));
        else close("Unerwartete Antwort. Bitte neu verbinden.");
    }
    if (buffer.size() > 128) close("Antwort ohne gültiges Zeilenende.");
}

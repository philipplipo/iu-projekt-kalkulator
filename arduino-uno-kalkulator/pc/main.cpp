#include "connection.h"
#include <QApplication>
#include <QButtonGroup>
#include <QComboBox>
#include <QFileDialog>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSerialPortInfo>
#include <QWidget>

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QWidget window;
    window.setWindowTitle("UNO R3 · Kalkulator");
    auto *grid = new QGridLayout(&window);
    auto button = [&](const QString &label, int row, int col, int span = 1) {
        auto *b = new QPushButton(label);
        b->setFocusPolicy(Qt::NoFocus);
        grid->addWidget(b, row, col, 1, span);
        return b;
    };
    auto *ports = new QComboBox;
    grid->addWidget(ports, 0, 0, 1, 2);
    auto *refresh = button("Ports suchen", 0, 2);
    auto *link = button("Verbinden", 0, 3);
    auto scan = [&] {
        ports->clear();
        for (const auto &p : QSerialPortInfo::availablePorts()) ports->addItem(p.portName());
    };
    scan();
    QObject::connect(refresh, &QPushButton::clicked, scan);
    QLineEdit *inputs[] = {new QLineEdit, new QLineEdit};
    // The keypad edits the last selected operand, even when a button has focus.
    int active = 0;
    for (int i = 0; i < 2; ++i) {
        inputs[i]->setReadOnly(true);
        inputs[i]->setMaxLength(28);
        grid->addWidget(new QLabel(QString("Zahl %1").arg(i+1)), 1, 2*i);
        grid->addWidget(inputs[i], 1, 2*i+1);
    }
    QObject::connect(&app, &QApplication::focusChanged, &window, [&](QWidget *, QWidget *now) {
        if (now == inputs[0]) active = 0;
        if (now == inputs[1]) active = 1;
    });
    char op = 0;
    QButtonGroup operations;
    const QStringList signs = {"+", "−", "×", "÷"};
    for (int i = 0; i < 4; ++i) {
        auto *b = button(signs[i], 2, i);
        b->setCheckable(true); operations.addButton(b);
        QObject::connect(b, &QPushButton::clicked, [&, i] {
            op = "+-*/"[i]; active = 1; inputs[1]->setFocus();
        });
    }
    const QStringList keys = {"7","8","9","⌫","4","5","6","±","1","2","3",".","0"};
    for (int i = 0; i < keys.size(); ++i) {
        const QString key = keys[i];
        auto *b = button(key, 3+i/4, i%4, key == "0" ? 4 : 1);
        QObject::connect(b, &QPushButton::clicked, [&, key] {
            QString v = inputs[active]->text();
            if (key == "⌫") v.chop(1);
            else if (key == "±") {
                if (v.startsWith('-')) v.remove(0, 1);
                else v.prepend('-');
            } else if (key == ".") {
                if (v.contains('.')) return;
                if (v.isEmpty() || v == "-") v += "0";
                v += ".";
            } else v += key;
            if (v.size() <= inputs[active]->maxLength()) inputs[active]->setText(v);
            inputs[active]->setFocus();
        });
    }
    auto *submit = button("Berechnen", 7, 0, 2);
    auto *save = button("Protokoll speichern", 7, 2, 2);
    auto *status = new QLabel;
    grid->addWidget(status, 8, 0, 1, 4);
    Connection session;
    session.update = [&](const QString &message) {
        status->setText(message);
        bool opened = session.port.isOpen();
        submit->setEnabled(opened && !session.pending && !session.startup.isActive());
        ports->setEnabled(!opened); refresh->setEnabled(!opened);
        link->setText(opened ? "Trennen" : "Verbinden");
    };
    session.update("COM-Port auswählen und verbinden.");
    QObject::connect(link, &QPushButton::clicked, [&] {
        if (session.port.isOpen()) session.close("Verbindung getrennt.");
        else if (!ports->currentText().isEmpty()) session.open(ports->currentText());
        else session.update("Kein Port verfügbar.");
    });
    QObject::connect(submit, &QPushButton::clicked, [&] {
        static const QRegularExpression decimal(R"(^-?[0-9]+(?:\.[0-9]+)?$)");
        for (auto *input : inputs) {
            if (!decimal.match(input->text()).hasMatch()) {
                input->setFocus(); session.update("Bitte die Zahl vervollständigen."); return;
            }
        }
        if (!op) { session.update("Bitte eine Rechenart wählen."); return; }
        session.send(inputs[0]->text().toLatin1() + ' ' + op + ' ' + inputs[1]->text().toLatin1());
    });
    QObject::connect(save, &QPushButton::clicked, [&] {
        const QString name = QFileDialog::getSaveFileName(&window, "Protokoll speichern", "Rechnungen.txt");
        if (name.isEmpty()) return;
        QSaveFile file(name);
        QByteArray data = session.log.join("\n").toUtf8();
        if (!data.isEmpty()) data += '\n';
        if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit())
            QMessageBox::warning(&window, "Speicherfehler", file.errorString());
    });
    window.show(); inputs[0]->setFocus();
    int result = app.exec();
    QObject::disconnect(&app, nullptr, &window, nullptr);
    session.close("Beendet");
    return result;
}

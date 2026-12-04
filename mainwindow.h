#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

///libreria:
#include <QTcpSocket>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    Ui::MainWindow *ui;

////////
private:

    QTcpSocket socket;
    QByteArray buffer;

    int N = 0;

    QVector<double> k;
    QVector<double> t;
    QVector<double> v;
    QVector<double> i;
    QVector<double> p;
    double Vrms;
    double Irms;
    double Phi;

    void separar_datos();
    void graficar();
    void calcular_energia();

    QByteArray doublesToBytes(double values);
    QVector<double> bytesToDoubles(QByteArray bytes);

private slots:

    void connect_tp_server();
    void socket_connect();
    void connection_lost();
    void sent_ready();
    void sent_data();
//////
};
#endif // MAINWINDOW_H

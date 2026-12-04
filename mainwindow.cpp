#include "mainwindow.h"
#include "ui_mainwindow.h"
///libreria:
#include <QDebug>
#include <QMessageBox>
#include <QPen>
#include <cmath>
#include <cstring>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    connect(ui->connect, &QPushButton::clicked,this, &MainWindow::connect_tp_server);
    connect(&socket, &QTcpSocket::connected,this, &MainWindow::socket_connect);
    connect(&socket, &QTcpSocket::disconnected,this, &MainWindow::connection_lost);
    connect(&socket, &QTcpSocket::readyRead,this, &MainWindow::sent_ready);
    connect(ui->enviar, &QPushButton::clicked,this, &MainWindow::sent_data);
}

MainWindow::~MainWindow()
{
    delete ui;
}

QByteArray MainWindow::doublesToBytes(double values)
{
    const int byteCount = sizeof(double);
    QByteArray result(byteCount, Qt::Uninitialized);
    std::memcpy(result.data(), &values, byteCount);
    return result;
}

QVector<double> MainWindow::bytesToDoubles(QByteArray bytes)
{
    const int count = bytes.size() / sizeof(double);
    QVector<double> result(count);

    if(count > 0)
    { std::memcpy(result.data(),bytes.constData(),  count * sizeof(double));
    }
    return result;
}

void MainWindow::connect_tp_server()
{
    if(ui->connect->text() == "connect")
    {
        QString ip = ui->serverip->text();
        int port = ui->port->text().toInt();
        qDebug() << "Conectando cliente";
        socket.connectToHost(ip, port);
    }
    else
    {
        socket.disconnectFromHost();
    }
}

void MainWindow::socket_connect()
{
    qDebug() << "Conexion exitosa";
    ui->connect->setText("disconnect");
}

void MainWindow::connection_lost()
{
    qDebug() << "Perdio la conexion";
    ui->connect->setText("connect");
}

void MainWindow::sent_data()
{
    N = ui->pantalla->text().toInt();
    if(N <= 0)
    {
        qDebug() << "Cant incorrect";
        return;
    }
    buffer.clear();
    double pedido = (double)N;
    QByteArray seleccion = doublesToBytes(pedido);
    socket.write(seleccion);
    qDebug() << "Envio cant:" << pedido;
    qDebug() << "Bytes envia:" << seleccion.size();
}

void MainWindow::sent_ready()
{
    qDebug() << "Recibio respuesta";

    buffer.append(socket.readAll());
    int cant = 3 + 3*N;
    int bytes_esperados = cant * sizeof(double);

    qDebug() << "Bytes:" << buffer.size();

    if(buffer.size() < bytes_esperados)
    {
        return;
    }
    QByteArray respuesta = buffer.left(bytes_esperados);
    buffer.remove(0, bytes_esperados);
    k = bytesToDoubles(respuesta);
    qDebug() << "Cant recibida:" << k.size();

    separar_datos();
    graficar();
    calcular_energia();
}

void MainWindow::separar_datos()
{
    Vrms = k[0];
    Irms = k[1];
    Phi = k[2];
    qDebug() << "Vrms:" << Vrms;
    qDebug() << "Irms:" << Irms;
    qDebug() << "Phi:" << Phi;

    t.clear();
    v.clear();
    i.clear();
    p.clear();

    for(int j = 0; j < N; j++)
    {
        t.append(k[3+j]);
    }

    for(int j = 0; j < N; j++)
    {
        v.append(k[3+N+j]);
    }

    for(int j = 0; j < N; j++)
    {
        i.append(k[3+2*N+j]);
    }

    for(int j = 0; j < N; j++)
    {
        double potencia = v[j] * i[j];
        p.append(potencia);
    }
}

void MainWindow::graficar()
{
    //primera grafica
    ui->grafico->clearGraphs();
    ui->grafico->addGraph();
    ui->grafico->graph(0)->setData(t, v);
    ui->grafico->graph(0)->setPen(QPen(Qt::red));
    ui->grafico->graph(0)->setName("Tension");
    ui->grafico->addGraph();
    ui->grafico->graph(1)->setData(t, i);
    ui->grafico->graph(1)->setPen(QPen(Qt::blue));
    ui->grafico->graph(1)->setName("Corriente");
    ui->grafico->legend->setVisible(true);
    ui->grafico->rescaleAxes();
    ui->grafico->replot();


    ///segunda grafica
    ui->grafico_2->clearGraphs();
    ui->grafico_2->addGraph();
    ui->grafico_2->graph(0)->setData(t, p);
    ui->grafico_2->graph(0)->setPen(QPen(Qt::green));
    ui->grafico_2->graph(0)->setName("Potencia");
    ui->grafico_2->legend->setVisible(true);
    ui->grafico_2->rescaleAxes();
    ui->grafico_2->replot();
}

void MainWindow::calcular_energia()
{
    if(N < 2)
        return;

    double energia_total = 0;

    for(int j = 0; j < N-1; j++)
    {
        double dt = t[j+1] - t[j];
        energia_total +=(p[j] + p[j+1]) / 2.0 * dt;
    }
    double tmin = t.first();
    double tmax = t.last();
    double energia_aprox =Vrms * Irms * cos(Phi) * (tmax-tmin);
    double error = 0;

    if(fabs(energia_total) > 0)
    {
        error = fabs(energia_total - energia_aprox)/ fabs(energia_total) * 100;
    }

    qDebug() << "Energia:" << energia_total;
    qDebug() << "Energia aprox:"<< energia_aprox;
    qDebug() << "Error relativo:"<< error <<"%";

    if(error <= 10)
    {
        qDebug() << "Calculo correcto";
    }
    else
    {
        qDebug() << "El error supera el 10%";
    }
}

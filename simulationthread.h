#ifndef SIMULATIONTHREAD_H
#define SIMULATIONTHREAD_H

#include <QThread>
#include <vector>
#include "kernelprocessmodel.h"

class Widget;
class SimulationThread : public QThread {
    Q_OBJECT
public:
    SimulationThread(int lenX, int lenY, int threads, int steps,
                     double F, double k, double Dv, double Du, double h, double dt,
                     QObject *parent = nullptr);

    // Геттеры, чтобы главное окно могло забрать результаты после завершения расчетов
    const std::vector<double>& getResultV() const { return resultV; }
    double getElapsedTime() const { return elapsedTime; }

signals:
    // Сигнал, который поток отправит в главное окно, когда полностью завершит расчет
    void simulationFinished();

protected:
    void run() override; // Точка входа в рабочий поток

private:
    int lenX, lenY, numThreads, steps;
    double F, k, Dv, Du, h, dt;
    std::vector<double> resultV;
    double elapsedTime;
};

#endif // SIMULATIONTHREAD_H

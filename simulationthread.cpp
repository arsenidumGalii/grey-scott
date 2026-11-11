#include "simulationthread.h"
#include "widget.h"
#include <QElapsedTimer>

SimulationThread::SimulationThread(int lenX, int lenY, int threads, int steps,
                                   double F, double k, double Dv, double Du, double h, double dt,
                                   QObject *parent)
    : QThread(parent), lenX(lenX), lenY(lenY), numThreads(threads), steps(steps),
    F(F), k(k), Dv(Dv), Du(Du), h(h), dt(dt), elapsedTime(0) {}

void SimulationThread::run() {

    KernelProcessModel model(lenX, lenY, numThreads, steps, F, k, Dv, Du, h, dt, qobject_cast<Widget*>(this->parent()));

    // Высокоточный таймер Qt для замера производительности (бенчмаркинга)
    QElapsedTimer timer;
    timer.start();

    // Запускаем ваше готовое параллельное Си-ядро расчетов на pthreads/std::thread
    model.ParallelProcess(lenX, lenY);

    // Фиксируем время выполнения в секундах
    elapsedTime = timer.nsecsElapsed() / 1e9;

    // Копируем финальную матрицу V, чтобы передать ее в GUI
    resultV = model.getResultV();

    // Оповещаем главное окно, что расчеты окончены
    emit simulationFinished();
}

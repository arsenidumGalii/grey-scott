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
    currentModel = &model;
    QElapsedTimer timer;
    timer.start();
    model.ParallelProcess();
    currentModel = nullptr;
    elapsedTime = timer.nsecsElapsed() / 1e9;
    resultV = model.getResultV();
    emit simulationFinished();
}



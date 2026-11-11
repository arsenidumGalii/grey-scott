#ifndef KERNELPROCESSMODEL_H
#define KERNELPROCESSMODEL_H

#include <vector>
#include <thread>
#include <pthread.h>

class Widget;

class KernelProcessModel {
public:
    KernelProcessModel(int, int, int, int, double, double, double, double, double, double, Widget*);
    const std::vector<double>& getResultU() const;
    const std::vector<double>& getResultV() const;
    void ParallelProcess(int, int);
    bool isStepReadyForRender;
private:
    double F, k, Dv, Du, h, dt;
    Widget* w;
    std::vector<double> U_new, U_old, V_new, V_old;
    int numThreads;
    int endTime;
    std::vector<std::thread> threads;
    pthread_barrier_t syncPoint;
    void Process(int, int, int, int, int, int);
};

#endif // KERNELPROCESSMODEL_H

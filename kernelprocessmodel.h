#ifndef KERNELPROCESSMODEL_H
#define KERNELPROCESSMODEL_H

#include <vector>
#include <thread>
#include <pthread.h>

class KernelProcessModel {
public:
    KernelProcessModel(int, int, int, int, double, double, double, double, double, double);
    const std::vector<double>& getResultU() const;
    const std::vector<double>& getResultV() const;
private:
    double F, k, Dv, Du, h, dt;
    std::vector<double> U_new, U_old, V_new, V_old;
    int numThreads;
    double endTime;
    std::vector<std::thread> threads;
    pthread_barrier_t syncPoint;
    void ParallelProcess(int, int);
    void Process(int, int, int, int);
};

#endif // KERNELPROCESSMODEL_H

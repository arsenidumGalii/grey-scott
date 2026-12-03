#ifndef KERNELPROCESSMODEL_H
#define KERNELPROCESSMODEL_H

#include <vector>
#include <thread>
#include <pthread.h>
#include <atomic>
#include <barrier>

class Widget;

class KernelProcessModel {
public:
    KernelProcessModel(int, int, int, int, double, double, double, double, double, double, Widget*);
    const std::vector<double>& getResultU() const;
    const std::vector<double>& getResultV() const;
    void ParallelProcess();
    bool isStepReadyForRender;
    void stop() { m_stopFlag.store(true, std::memory_order_relaxed); }
private:
    int lengthX, lengthY;
    double F, k, Dv, Du, h, dt;
    Widget* w;
    std::vector<double> U_new, U_old, V_new, V_old;
    int numThreads;
    int endTime;
    std::vector<std::thread> threads;
    std::barrier<> syncPoint;
    void Process(int, int, int, int, int, int);
    std::atomic<bool> m_stopFlag{false};
};

#endif //KERNELPROCESSMODEL_H

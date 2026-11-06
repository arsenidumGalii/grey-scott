#include "kernelprocessmodel.h"
#include <vector>
#include <thread>
#include <pthread.h>
#include <cmath>
using namespace std;

KernelProcessModel::KernelProcessModel(int lengthX, int lengthY, int numThreads, int endTime,
                                double F, double k, double Dv, double Du, double h, double dt){

    this->F = F;
    this->k = k;
    this->Dv = Dv;
    this->Du = Du;
    this->h = h;
    this->dt = dt;
    this->numThreads = numThreads;
    this->threads.resize(numThreads);
    pthread_barrier_init(&this->syncPoint, NULL, numThreads);
    this->endTime = endTime;

    U_old = vector<double>(lengthX * lengthY);
    V_old = vector<double>(lengthX * lengthY);

    for(int i = 0; i < lengthX; i++)
        for(int j = 0; j < lengthY; j++){
            if(abs(i - lengthX / 2) < 20 && abs(j - lengthY / 2) < 20) {
                U_old[i * lengthY + j] = 0.5;
                V_old[i * lengthY + j] = 0.25;
                continue;
            }
            U_old[i * lengthY + j] = 1.0;
            V_old[i * lengthY + j] = 0.0;
        }

    U_new = U_old;
    V_new = V_old;

    ParallelProcess(lengthX, lengthY);

    pthread_barrier_destroy(&this->syncPoint);
}

void KernelProcessModel::ParallelProcess(int lengthX, int lengthY){

    for(int x = 0; x < this->numThreads; x++){
        int beginRow = lengthX / this->numThreads * x;
        int endRow = lengthX / this->numThreads * (x + 1);
        if(x == 0) beginRow += 1;
        else if (x == this->numThreads - 1) endRow -= 1;
        threads[x] = thread(&KernelProcessModel::Process, this, x, beginRow, endRow, lengthY);
    }

    for(int x = 0; x < this->numThreads; x++){
        threads[x].join();
    }
}

void KernelProcessModel::Process(int threadId, int beginRow, int endRow, int countColumns){

    for(int t = 0; t < this->endTime; t += dt){
        for(int i = beginRow; i < endRow; i++){
            for(int j = 1; j < countColumns - 1; j++){

                double Lu = (U_old[(i - 1) * countColumns + j] + U_old[(i + 1) * countColumns + j]
                             + U_old[i * countColumns + j - 1] + U_old[i * countColumns + j + 1]
                             - 4 * U_old[i * countColumns + j]) / pow(h, 2.0);

                double Lv = (V_old[(i - 1) * countColumns + j] + V_old[(i + 1) * countColumns + j]
                             + V_old[i * countColumns + j - 1] + V_old[i * countColumns + j + 1]
                             - 4 * V_old[i * countColumns + j]) / pow(h, 2.0);

                U_new[i * countColumns + j] = U_old[i * countColumns + j] + dt * (Du * Lu
                                                     - U_old[i * countColumns + j] * pow(V_old[i * countColumns + j], 2.0)
                                                     + F * (1 - U_old[i * countColumns + j]));

                V_new[i * countColumns + j] = V_old[i * countColumns + j] + dt * (Dv * Lv
                                                     + U_old[i * countColumns + j] * pow(V_old[i * countColumns + j], 2.0)
                                                     - (F + k) * V_old[i * countColumns + j]);
            }
        }

        pthread_barrier_wait(&this->syncPoint);
        if (threadId == 0) {
            auto temp_u = U_old; U_old = U_new; U_new = temp_u;
            auto temp_v = V_old; V_old = V_new; V_new = temp_v;
        }
        pthread_barrier_wait(&this->syncPoint);
    }
}

const vector<double>& KernelProcessModel::getResultU() const {
    return this->U_old;
}
const vector<double>& KernelProcessModel::getResultV() const {
    return this->V_old;
}


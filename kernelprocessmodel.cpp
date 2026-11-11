#include "kernelprocessmodel.h"
#include "widget.h"
#include <vector>
#include <thread>
#include <pthread.h>
#include <cmath>
#include <QApplication>
using namespace std;

KernelProcessModel::KernelProcessModel(int lengthX, int lengthY, int numThreads, int steps,
                                       double F, double k, double Dv, double Du, double h, double dt, Widget* parentWidget = nullptr){

    this->F = F;
    this->k = k;
    this->Dv = Dv;
    this->Du = Du;
    this->h = h;
    this->dt = dt;
    this->numThreads = numThreads;
    this->threads.resize(numThreads);
    pthread_barrier_init(&this->syncPoint, NULL, numThreads);
    this->endTime = static_cast<int>(static_cast<double>(steps)/dt);
    this->w = parentWidget;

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
}

void KernelProcessModel::ParallelProcess(int lengthX, int lengthY){

    for(int x = 0; x < this->numThreads; x++){
        int q = static_cast<int>(sqrt(this->numThreads));
        int beginRow = (x % q) * lengthX / q;
        int endRow =  beginRow + lengthX / q;
        int beginColumn = (x / q) * lengthY / q;
        int endColumn = beginColumn + lengthY / q;
        if (beginRow == 0) beginRow = 1;
        if (endRow == lengthX) endRow = lengthX - 1;
        if (beginColumn == 0) beginColumn = 1;
        if (endColumn == lengthY) endColumn = lengthY - 1;
        threads[x] = thread(&KernelProcessModel::Process, this, x, beginRow, endRow, beginColumn, endColumn, lengthY);
    }

    for(int x = 0; x < this->numThreads; x++){
        threads[x].join();
    }

    pthread_barrier_destroy(&this->syncPoint);
}

void KernelProcessModel::Process(int threadId, int beginRow, int endRow, int beginColumn, int endColumn, int countColumns){

    for(int t = 0; t < this->endTime; t++){
        for(int i = beginRow; i < endRow; i++){
            for(int j = beginColumn; j < endColumn; j++){

                int idx = i * countColumns + j;

                double Lu = (U_old[idx - countColumns] + U_old[idx + countColumns]
                             + U_old[idx - 1] + U_old[idx + 1]
                             - 4.0 * U_old[idx]) / (h * h);

                double Lv = (V_old[idx - countColumns] + V_old[idx + countColumns]
                             + V_old[idx - 1] + V_old[idx + 1]
                             - 4.0 * V_old[idx]) / (h * h);

                double v2 = V_old[idx] * V_old[idx];
                double uv2 = U_old[idx] * v2;

                U_new[idx] = U_old[idx] + dt * (Du * Lu - uv2 + F * (1.0 - U_old[idx]));
                V_new[idx] = V_old[idx] + dt * (Dv * Lv + uv2 - (F + k) * V_old[idx]);
            }
        }

        pthread_barrier_wait(&this->syncPoint);
        if (threadId == 0) {
            auto temp_u = U_old; U_old = U_new; U_new = temp_u;
            auto temp_v = V_old; V_old = V_new; V_new = temp_v;
        }
        pthread_barrier_wait(&this->syncPoint); // Второй барьер пройден

        // === НАШЕ ДОБАВЛЕНИЕ ДЛЯ ПОКАДРОВОЙ АНИМАЦИИ В РЕАЛЬНОМ ВРЕМЕНИ ===
        // Раз в 200 шагов заставляем Поток 0 обновить экран
        if (threadId == 0 && t % 200 == 0 && this->w != nullptr) {

            // 1. Вызываем метод отрисовки текущей матрицы V_old на экран вашего виджета
            this->w->renderMatrixToLabel(this->V_old);

            // 2. ГЛАВНАЯ КОМАНДА: Принудительно просим Qt обработать графические события.
            // Без этой строчки окно бы зависло, а с ней — мгновенно отрисует кадр и продолжит счет!
            QCoreApplication::processEvents();
        }
    }
}

const vector<double>& KernelProcessModel::getResultU() const {
    return this->U_old;
}
const vector<double>& KernelProcessModel::getResultV() const {
    return this->V_old;
}


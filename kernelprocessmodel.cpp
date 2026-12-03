#include "kernelprocessmodel.h"
#include "widget.h"
#include <vector>
#include <thread>
#include <cmath>
#include <atomic>
#include <QApplication>

using namespace std;

KernelProcessModel::KernelProcessModel(int lengthX, int lengthY, int numThreads, int steps,
                                       double F, double k, double Dv, double Du, double h, double dt, Widget* parentWidget = nullptr): syncPoint(numThreads){

    //инициализация параметров
    this->lengthX = lengthX;
    this->lengthY = lengthY;
    this->F = F;
    this->k = k;
    this->Dv = Dv;
    this->Du = Du;
    this->h = h;
    this->dt = dt;
    this->numThreads = numThreads;
    this->threads.resize(numThreads);
    this->endTime = static_cast<int>(static_cast<double>(steps)/dt);
    this->w = parentWidget;

    //выделение память для массивов данных
    U_old = vector<double>(lengthX * lengthY);
    V_old = vector<double>(lengthX * lengthY);
    U_new = vector<double>(lengthX * lengthY);
    V_new = vector<double>(lengthX * lengthY);

    //инициализация массивов
    for(int i = 0; i < lengthX; i++)
        for(int j = 0; j < lengthY; j++){
            //в центре матриц задается квадрат, запускаюший реакцию
            if(abs(i - lengthX / 2) < 20 && abs(j - lengthY / 2) < 20) {
                U_old[i * lengthY + j] = 0.5;
                V_old[i * lengthY + j] = 0.25;
                continue;
            }
            //зона вне квадрата задана как полностью заполненная веществом U
            U_old[i * lengthY + j] = 1.0;
            V_old[i * lengthY + j] = 0.0;
        }


}

//запуск параллельного вычисления узоров
void KernelProcessModel::ParallelProcess(){

    for(int x = 0; x < this->numThreads; x++){

        //извлечение квадратного корень из числа потоков
        int q = static_cast<int>(sqrt(this->numThreads));

        //определение границ поля данных для каждого потока
        int beginRow = (x % q) * lengthX / q;
        int endRow =  beginRow + lengthX / q;
        int beginColumn = (x / q) * lengthY / q;
        int endColumn = beginColumn + lengthY / q;

        //на границах массива вычисление не происходит
        if (beginRow == 0) beginRow = 1;
        if (endRow == lengthX) endRow = lengthX - 1;
        if (beginColumn == 0) beginColumn = 1;
        if (endColumn == lengthY) endColumn = lengthY - 1;

        //запуск потоков
        threads[x] = thread(&KernelProcessModel::Process, this, x, beginRow, endRow, beginColumn, endColumn, lengthY);
    }

    //ожидание завершения потоков
    for(int x = 0; x < this->numThreads; x++){
        threads[x].join();
    }
}

//функция вычисления узоров
void KernelProcessModel::Process(int threadId, int beginRow, int endRow, int beginColumn, int endColumn, int countColumns){
    //итерация по времени
    for(int t = 0; t < this->endTime; t++){
        //остановка симуляцииЁ если пришел сигнал остановки
        if (m_stopFlag.load(std::memory_order_relaxed)) {
            break;
        }
        //вычисление значения концентрации в каждой ячейке массива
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
        //ожидание завершения подсчета
        syncPoint.arrive_and_wait();
        //замена значений в старом массиве
        if (threadId == 0) {
            U_old = U_new;
            V_old = V_new;
        }
        syncPoint.arrive_and_wait();
        //отправка сигнала об рендеринге и экспорте
        if (threadId == 0 && t % 200 == 0 && this->w != nullptr) {
            this->w->renderMatrixToLabel(this->V_old);
            this->w->callExportButton();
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


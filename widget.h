#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>
#include <QPushButton>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include "simulationthread.h"

class Widget : public QWidget {
    Q_OBJECT

public:
    Widget(QWidget *parent = nullptr);
    ~Widget();
    void renderMatrixToLabel(const std::vector<double>& matrixV);

private slots:
    void onStartButtonClicked();       // Слот нажатия на кнопку "Старт"
    void onSimulationFinished();       // Слот обработки окончания расчетов
    void onPresetChanged(int index);   // Слот быстрого переключения пресетов (Лабиринт/Коралл/Пятна)
    void onHSpinBoxChanged(double valueH); // Слот обработки изменения значения h
private:
    void updateUIPresets(double fVal, double kVal);
    double calculateMaxLimitDTValue(double valueH);

    // Элементы интерфейса
    QComboBox *presetCombo;
    QDoubleSpinBox *sbF, *sbK, *sbH, *sbDT;
    QSpinBox *sbThreads, *sbSteps;
    QPushButton *startBtn;
    QLabel *imageLabel;
    QLabel *statusLabel;

    // Указатель на рабочий поток
    SimulationThread *workerThread;

    // Константы размера сетки
    const int GRID_SIZE = 512;
};

#endif // WIDGET_H

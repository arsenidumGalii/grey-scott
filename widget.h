#ifndef WIDGET_H
#define WIDGET_H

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
    void callExportButton(){
        onExportButtonClicked();
    }
private slots:
    void onStartButtonClicked();       // Слот нажатия на кнопку "Старт"
    void onStopButtonClicked();        // Слот нажатия на кнопку "Стоп"
    void onExportButtonClicked();      // Слот нажатия на кнопку "Экспорт"
    void onSimulationFinished();       // Слот обработки окончания расчетов
    void onPresetChanged(int index);   // Слот быстрого переключения пресетов (Лабиринт/Коралл/Пятна)
    //void onHSpinBoxChanged(double valueH); // Слот обработки изменения значения h
private:
    void updateUIPresets(double fVal, double kVal);
    //double calculateMaxLimitDTValue(double valueH);

    QComboBox *presetCombo, *threadsCombo;
    QDoubleSpinBox *sbF, *sbK, *sbH, *sbDT, *sbDv, *sbDu;
    QSpinBox *sbSteps;
    QPushButton *startBtn, *stopBtn, *exportBtn;
    QLabel *imageLabel;
    QLabel *statusLabel;
    QLineEdit *txtField;

    SimulationThread *workerThread;

    const int GRID_SIZE = 512;
    int counter = 0;
};

#endif //WIDGET_H

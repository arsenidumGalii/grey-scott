#include "widget.h"
#include <stdio.h>
#include <cmath>
#include <QLineEdit>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QImage>
#include <QDateTime>
#include <QDir>
#include <QPixmap>
#include <QColor>

Widget::Widget(QWidget *parent) : QWidget(parent), workerThread(nullptr) {
    setWindowTitle("Симулятор модели Грея-Скотта (Бенчмарк)");
    resize(800, 600);

    QVBoxLayout *controlLayout = new QVBoxLayout();

    presetCombo = new QComboBox();
    presetCombo->addItems({"Пользовательский", "Лабиринт (Zebrafish)", "Коралл (Coral)", "Делящиеся пятна"});
    controlLayout->addWidget(new QLabel("Выбор режима (Пресет):"));
    controlLayout->addWidget(presetCombo);
    threadsCombo = new QComboBox();
    threadsCombo->addItems({"1","4","9","16"});
    controlLayout->addWidget(new QLabel("Выбор количества потоков:"));
    controlLayout->addWidget(threadsCombo);
    txtField = new QLineEdit(); txtField->setPlaceholderText("Имя симуляции"); txtField->setMaxLength(30);
    controlLayout->addWidget(txtField);

    QFormLayout *formLayout = new QFormLayout();
    sbF = new QDoubleSpinBox(); sbF->setRange(0.0, 0.1); sbF->setDecimals(4); sbF->setSingleStep(0.001);
    sbK = new QDoubleSpinBox(); sbK->setRange(0.0, 0.1); sbK->setDecimals(4); sbK->setSingleStep(0.001);
    sbH = new QDoubleSpinBox(); sbH->setRange(0.5, 2.0); sbH->setDecimals(1); sbH->setSingleStep(0.1); sbH->setValue(1.0);
    sbDv = new QDoubleSpinBox(); sbDv->setRange(0.00001, 1.0); sbDv->setDecimals(5); sbDv->setSingleStep(0.00001); sbDv->setValue(0.1);
    sbDu = new QDoubleSpinBox(); sbDu->setRange(0.00001, 1.0); sbDu->setDecimals(5); sbDu->setSingleStep(0.00001); sbDu->setValue(0.2);
    sbDT = new QDoubleSpinBox(); sbDT->setRange(0.1, 1.5); sbDT->setDecimals(1); sbDT->setSingleStep(0.1); sbDT->setValue(1.0);
    sbSteps = new QSpinBox(); sbSteps->setRange(1000, 1000000); sbSteps->setValue(5000); sbSteps->setSingleStep(5000);


    formLayout->addRow("Параметр F:", sbF);
    formLayout->addRow("Параметр k:", sbK);
    formLayout->addRow("Параметр Dv:", sbDv);
    formLayout->addRow("Параметр Du:", sbDu);
    formLayout->addRow("Параметр h", sbH);
    formLayout->addRow("Параметр dt", sbDT);
    //formLayout->addRow("Количество потоков:", sbThreads);
    formLayout->addRow("Шагов по времени:", sbSteps);
    controlLayout->addLayout(formLayout);

    startBtn = new QPushButton("Запустить симуляцию");
    startBtn->setStyleSheet("background-color: #2ecc71; color: white; font-weight: bold; height: 35px;");
    controlLayout->addWidget(startBtn);
    stopBtn = new QPushButton("Остановить симуляцию");
    stopBtn->setStyleSheet("background-color: #e74c3c; color: white; font-weight: bold; height: 35px;");
    controlLayout->addWidget(stopBtn);
    exportBtn = new QPushButton("Экспортировать рисунок");
    exportBtn->setStyleSheet("background-color: #3498db; color: white; font-weight: bold; height: 35px;");
    controlLayout->addWidget(exportBtn);

    stopBtn->setEnabled(false);
    exportBtn->setEnabled(false);

    statusLabel = new QLabel("Готов к расчету");
    statusLabel->setWordWrap(true);
    controlLayout->addWidget(statusLabel);
    controlLayout->addStretch();

    imageLabel = new QLabel();
    imageLabel->setFixedSize(GRID_SIZE, GRID_SIZE);
    imageLabel->setStyleSheet("border: 1px solid #bdc3c7; background-color: #000000;");
    imageLabel->setAlignment(Qt::AlignCenter);

    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->addLayout(controlLayout, 1);
    mainLayout->addWidget(imageLabel, 2);

    presetCombo->setCurrentIndex(1);
    updateUIPresets(0.0350, 0.0600);

    connect(presetCombo, SIGNAL(currentIndexChanged(int)), this, SLOT(onPresetChanged(int)));
    //connect(sbH, SIGNAL(valueChanged(double)), this, SLOT(onHSpinBoxChanged(double)));
    connect(startBtn, &QPushButton::clicked, this, &Widget::onStartButtonClicked);
    connect(stopBtn, &QPushButton::clicked, this, &Widget::onStopButtonClicked);
    connect(exportBtn, &QPushButton::clicked, this, &Widget::onExportButtonClicked);
}

Widget::~Widget() {
    if (workerThread) {
        workerThread->quit();
        workerThread->wait();
    }
}

/*void Widget::onHSpinBoxChanged(double valueH){
    sbDT->setRange(0.1, calculateMaxLimitDTValue(valueH));
}

double Widget::calculateMaxLimitDTValue(double valueH){
    return std::floor(std::pow(valueH, 2.0) * 1.5625 * 10) / 10;
}*/

void Widget::onPresetChanged(int index) {
    if (index == 1) updateUIPresets(0.0350, 0.0600);      // Лабиринт
    else if (index == 2) updateUIPresets(0.0545, 0.0620); // Коралл
    else if (index == 3) updateUIPresets(0.0250, 0.0530); // Делящиеся пятна
}

void Widget::updateUIPresets(double fVal, double kVal) {
    sbF->setValue(fVal);
    sbK->setValue(kVal);
}

void Widget::onStartButtonClicked() {
    startBtn->setEnabled(false);
    presetCombo->setEnabled(false);
    threadsCombo->setEnabled(false);
    txtField->setEnabled(false);
    stopBtn->setEnabled(true);
    exportBtn->setEnabled(false);
    statusLabel->setText("Выполняются параллельные вычисления ядра...");

    counter = 0;
    workerThread = new SimulationThread(GRID_SIZE, GRID_SIZE, threadsCombo->currentText().toInt(), sbSteps->value(),
                                        sbF->value(), sbK->value(), sbDv->value(), sbDu->value(), sbH->value(), sbDT->value(), this);

    connect(workerThread, &SimulationThread::simulationFinished, this, &Widget::onSimulationFinished);
    workerThread->start();
}

void Widget::onStopButtonClicked() {
    if (workerThread->isRunning()) {
        stopBtn->setEnabled(false);
        workerThread->stopSimulation();
    }
}

void Widget::onExportButtonClicked(){

    if(txtField->text().isEmpty()) return;

    QImage image = imageLabel->pixmap().toImage();

    QDir dir;
    if (!dir.exists(txtField->text())) {
        dir.mkpath(txtField->text());
    }

    char buffer[6];
    sprintf(buffer, "%05d", counter++);
    QString fileName = QString("%1/%2_%3.png").arg(txtField->text()).arg(txtField->text()).arg(buffer);

    image.save(fileName);
}

void Widget::onSimulationFinished() {
    statusLabel->setText(QString("Расчет завершен за %1 сек.\nПотоков: %2\nШагов: %3")
                             .arg(workerThread->getElapsedTime(), 0, 'f', 4)
                             .arg(threadsCombo->currentText().toInt())
                             .arg(sbSteps->value()));

    renderMatrixToLabel(workerThread->getResultV());

    workerThread->deleteLater();
    workerThread = nullptr;
    startBtn->setEnabled(true);
    presetCombo->setEnabled(true);
    threadsCombo->setEnabled(true);
    txtField->setEnabled(true);
    stopBtn->setEnabled(false);
    exportBtn->setEnabled(true);
}

void Widget::renderMatrixToLabel(const std::vector<double>& matrixV) {
    QImage image(GRID_SIZE, GRID_SIZE, QImage::Format_RGB32);

    for (int i = 0; i < GRID_SIZE; ++i) {
        for (int j = 0; j < GRID_SIZE; ++j) {
            double val = matrixV[i * GRID_SIZE + j];

            if (std::isnan(val) || std::isinf(val)) {
                image.setPixelColor(j, i, Qt::magenta);
                continue;
            }

            // int r = static_cast<int>(fmin(1.0, val * 3.0) * 255);
            // int g = static_cast<int>(fmin(1.0, fmax(0.0, val - 0.3) * 2.0) * 255);
            // int b = static_cast<int>(fmax(0.0, 0.5 - val) * 2.0 * 255);
            int r = static_cast<int>((1.0 - val) * 255);
            int g = static_cast<int>((1.0 - val) * 255);
            int b = static_cast<int>((1.0 - val) * 255);

            image.setPixelColor(j, i, QColor(r, g, b));
        }
    }

    imageLabel->setPixmap(QPixmap::fromImage(image));
}

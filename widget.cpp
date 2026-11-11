#include "widget.h"
#include <cmath>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QImage>
#include <QPixmap>
#include <QColor>

Widget::Widget(QWidget *parent) : QWidget(parent), workerThread(nullptr) {
    setWindowTitle("Симулятор модели Грея-Скотта (Бенчмарк)");
    resize(800, 600);

    // Левая панель управления
    QVBoxLayout *controlLayout = new QVBoxLayout();

    presetCombo = new QComboBox();
    presetCombo->addItems({"Пользовательский", "Лабиринт (Zebrafish)", "Коралл (Coral)", "Делящиеся пятна"});
    controlLayout->addWidget(new QLabel("Выбор режима (Пресет):"));
    controlLayout->addWidget(presetCombo);

    QFormLayout *formLayout = new QFormLayout();
    sbF = new QDoubleSpinBox(); sbF->setRange(0.0, 0.1); sbF->setDecimals(4); sbF->setSingleStep(0.001);
    sbK = new QDoubleSpinBox(); sbK->setRange(0.0, 0.1); sbK->setDecimals(4); sbK->setSingleStep(0.001);
    sbH = new QDoubleSpinBox(); sbH->setRange(0.5, 2.0); sbH->setDecimals(1); sbH->setSingleStep(0.1); sbH->setValue(1.0);
    sbDT = new QDoubleSpinBox(); sbDT->setRange(0.1, calculateMaxLimitDTValue(1.0)); sbDT->setDecimals(1); sbDT->setSingleStep(0.1); sbDT->setValue(1.0);
    sbThreads = new QSpinBox(); sbThreads->setRange(1, 16); sbThreads->setValue(4);
    sbThreads->setValue(4);
    sbSteps = new QSpinBox(); sbSteps->setRange(1000, 100000); sbSteps->setValue(20000); sbSteps->setSingleStep(5000);


    formLayout->addRow("Параметр F:", sbF);
    formLayout->addRow("Параметр k:", sbK);
    formLayout->addRow("Параметр h", sbH);
    formLayout->addRow("Параметр dt", sbDT);
    //formLayout->addRow("Количество потоков:", sbThreads);
    formLayout->addRow("Шагов по времени:", sbSteps);
    controlLayout->addLayout(formLayout);

    startBtn = new QPushButton("Запустить симуляцию");
    startBtn->setStyleSheet("background-color: #2ecc71; color: white; font-weight: bold; height: 35px;");
    controlLayout->addWidget(startBtn);

    statusLabel = new QLabel("Готов к расчету");
    statusLabel->setWordWrap(true);
    controlLayout->addWidget(statusLabel);
    controlLayout->addStretch();

    // Правая часть — вывод изображения
    imageLabel = new QLabel();
    imageLabel->setFixedSize(GRID_SIZE, GRID_SIZE);
    imageLabel->setStyleSheet("border: 1px solid #bdc3c7; background-color: #000000;");
    imageLabel->setAlignment(Qt::AlignCenter);

    // Главный компоновщик окна (Горизонтальный сплит)
    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->addLayout(controlLayout, 1);
    mainLayout->addWidget(imageLabel, 2);

    // Инициализация пресета по умолчанию (Лабиринт)
    presetCombo->setCurrentIndex(1);
    updateUIPresets(0.0350, 0.0600);

    // Связывание сигналов и слотов элементов GUI
    connect(presetCombo, SIGNAL(currentIndexChanged(int)), this, SLOT(onPresetChanged(int)));
    connect(sbH, SIGNAL(valueChanged(double)), this, SLOT(onHSpinBoxChanged(double)));
    connect(startBtn, &QPushButton::clicked, this, &Widget::onStartButtonClicked);
}

Widget::~Widget() {
    if (workerThread) {
        workerThread->quit();
        workerThread->wait();
    }
}

void Widget::onHSpinBoxChanged(double valueH){
    sbDT->setRange(0.1, calculateMaxLimitDTValue(valueH));
}

double Widget::calculateMaxLimitDTValue(double valueH){
    return std::floor(std::pow(valueH, 2.0) * 1.5625 * 10) / 10;
}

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
    // Блокируем интерфейс на время вычислений, чтобы пользователь не нажал кнопку повторно
    startBtn->setEnabled(false);
    presetCombo->setEnabled(false);
    statusLabel->setText("Выполняются параллельные вычисления ядра...");

    // Создаем и запускаем фоновый рабочий поток расчетов
    workerThread = new SimulationThread(GRID_SIZE, GRID_SIZE, sbThreads->value(), sbSteps->value(),
                                        sbF->value(), sbK->value(), 0.08, 0.16, sbH->value(), sbDT->value(), this);

    connect(workerThread, &SimulationThread::simulationFinished, this, &Widget::onSimulationFinished);
    workerThread->start(); // Запуск метода run() в SimulationThread
}

void Widget::onSimulationFinished() {
    statusLabel->setText(QString("Расчет завершен за %1 сек.\nПотоков: %2\nШагов: %3")
                             .arg(workerThread->getElapsedTime(), 0, 'f', 4)
                             .arg(sbThreads->value())
                             .arg(sbSteps->value()));

    // Отрисовываем полученную из pthreads-ядра матрицу на экран
    renderMatrixToLabel(workerThread->getResultV());

    // Освобождаем поток и разблокируем элементы GUI
    workerThread->deleteLater();
    workerThread = nullptr;
    startBtn->setEnabled(true);
    presetCombo->setEnabled(true);
}

// Перевод числовой матрицы V в цветное изображение QImage
void Widget::renderMatrixToLabel(const std::vector<double>& matrixV) {
    QImage image(GRID_SIZE, GRID_SIZE, QImage::Format_RGB32);

    for (int i = 0; i < GRID_SIZE; ++i) {
        for (int j = 0; j < GRID_SIZE; ++j) {
            double val = matrixV[i * GRID_SIZE + j];

            // Защита от NaN/Inf на случай вычислительного взрыва
            if (std::isnan(val) || std::isinf(val)) {
                image.setPixelColor(j, i, Qt::magenta); // Ошибки подсветим фиолетовым
                continue;
            }

            // Масштабируем значение от 0.0..1.0 в цветовую палитру "Inferno" (Черный -> Синий -> Красный -> Желтый)
            int r = static_cast<int>(fmin(1.0, val * 3.0) * 255);
            int g = static_cast<int>(fmin(1.0, fmax(0.0, val - 0.3) * 2.0) * 255);
            int b = static_cast<int>(fmax(0.0, 0.5 - val) * 2.0 * 255);

            image.setPixelColor(j, i, QColor(r, g, b));
        }
    }

    // Выводим QImage на форму через QLabel
    imageLabel->setPixmap(QPixmap::fromImage(image));
}

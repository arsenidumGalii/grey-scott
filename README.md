# grey-scott

Симулятор диффузионной модели Грея-Скотта

Стек: C++, Qt Framework, qmake

## Демонстрация

![Интерфейс приложниея](docs/demonstrate.png)

## Возможности

* Пользователь может сам задавать параметры модели
* Многопоточная реализация с использований std::thread и std::barrier
* Экспорт узора в формате PNG

## Запуск

```bash
mkdir build && cd build
qmake6 ../grey-scott.pro
make
./grey-scott
```

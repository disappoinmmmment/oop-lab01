#include "mainwindow.h"
#include <QApplication>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("Лабораторная 1 — Кнопки и Формы");
    MainWindow window;
    window.show();
    return app.exec(); // Цикл событий передаёт события обработчикам.
}

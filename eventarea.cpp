
#include "eventarea.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QResizeEvent>
#include <QTimer>
#include <algorithm>

EventArea::EventArea(QWidget *parent) : QFrame(parent) {
    setMinimumSize(300, 240);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true); // MouseMove приходит даже без зажатой кнопки.
}

void EventArea::setFigureColor(const QColor &color) {
    color_ = color;
    requestPaint(); // Просим Qt прислать Paint; рисуем только в paintEvent.
}

void EventArea::setFigureSize(int size) {
    size_ = size;
    requestPaint();
}

void EventArea::setSquare(bool square) {
    square_ = square;
    requestPaint();
}

void EventArea::requestPaint() {
    reportNextPaint_ = true;
    update();
}

void EventArea::paintEvent(QPaintEvent *event) {
    QFrame::paintEvent(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), QColor("#f3f6fa"));
    painter.setPen(QColor("#526279"));
    painter.drawText(QRect(16, 12, width() - 32, 70), Qt::TextWordWrap,
        tr("Щёлкните по свободному месту — появится кнопка.\n"
           "Левая кнопка: счётчик; правая: уничтожить эту кнопку.\n"
           "После щелчка здесь можно нажимать клавиши."));
    painter.setBrush(color_);
    painter.setPen(Qt::NoPen);
    const int side = std::min({size_, width() - 20, height() - 20});
    const QRect figure((width() - side) / 2, (height() - side) / 2, side, side);
    if (square_) painter.drawRect(figure);
    else painter.drawEllipse(figure);
    painter.setPen(QColor("#526279"));
    painter.drawText(16, height() - 14,
        tr("Paint #%1 • область %2 × %3").arg(++paintCount_).arg(width()).arg(height()));
    // Обновление самого журнала тоже может вызвать Paint. В журнал передаём
    // только первый Paint и перерисовки, запрошенные действием или Resize,
    // чтобы запись события не образовала бесконечную цепочку обновлений.
    // Счётчик на рисунке учитывает все фактические вызовы paintEvent.
    if (reportNextPaint_) {
        reportNextPaint_ = false;
        const QString message = tr("Paint: перерисовка #%1").arg(paintCount_);
        QTimer::singleShot(0, this, [this, message] { emit eventReported(message); });
    }
}

void EventArea::mousePressEvent(QMouseEvent *event) {
    setFocus();
    emit eventReported(tr("MousePress: кнопка %1, x=%2, y=%3")
        .arg(static_cast<int>(event->button())).arg(event->position().x()).arg(event->position().y()));
    if (event->button() == Qt::LeftButton) {
        const int number = ++nextButton_;
        auto *button = new QPushButton(tr("Кнопка %1: 0").arg(number), this);
        button->setObjectName(QString("dynamicButton%1").arg(number));
        // Область рисования светлая даже при тёмной теме macOS.
        // Задаём всю кнопку явно, чтобы системный стиль не оставил белый текст
        // на прозрачном фоне без видимой рамки.
        button->setStyleSheet(
            "QPushButton { background-color: #dbeafe; color: #172554;"
            " border: 2px solid #2563eb; border-radius: 6px; padding: 2px 6px; }"
            "QPushButton:hover { background-color: #bfdbfe; }"
            "QPushButton:pressed { background-color: #93c5fd; border-color: #1e40af; }"
            "QPushButton:focus { border-color: #172554; }");
        button->resize(130, 32);
        button->move(std::clamp(static_cast<int>(event->position().x()), 0, width() - button->width()),
                     std::clamp(static_cast<int>(event->position().y()), 0, height() - button->height()));
        // Состояние счётчика принадлежит этому подключению конкретной кнопки.
        connect(button, &QPushButton::clicked, this, [this, button, number, clicks = 0]() mutable {
            button->setText(tr("Кнопка %1: %2").arg(number).arg(++clicks));
            emit eventReported(tr("Динамическая кнопка %1: нажатие %2").arg(number).arg(clicks));
        });
        button->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(button, &QWidget::customContextMenuRequested, this, [this, button, number] {
            button->hide();
            button->deleteLater(); // Безопасное уничтожение после обработки текущего события.
            emit eventReported(tr("Динамическая кнопка %1 уничтожена").arg(number));
        });
        button->show();
        emit buttonCreated(number);
    }
    QFrame::mousePressEvent(event);
}

void EventArea::mouseReleaseEvent(QMouseEvent *event) {
    emit eventReported(tr("MouseRelease: кнопка %1").arg(static_cast<int>(event->button())));
    QFrame::mouseReleaseEvent(event);
}

void EventArea::mouseMoveEvent(QMouseEvent *event) {
    emit eventReported(tr("MouseMove: x=%1, y=%2")
        .arg(static_cast<int>(event->position().x())).arg(static_cast<int>(event->position().y())));
    QFrame::mouseMoveEvent(event);
}

void EventArea::keyPressEvent(QKeyEvent *event) {
    emit eventReported(tr("KeyPress: код %1, текст «%2»").arg(event->key()).arg(event->text()));
    QFrame::keyPressEvent(event);
}

void EventArea::keyReleaseEvent(QKeyEvent *event) {
    emit eventReported(tr("KeyRelease: код %1").arg(event->key()));
    QFrame::keyReleaseEvent(event);
}

void EventArea::resizeEvent(QResizeEvent *event) {
    QFrame::resizeEvent(event);
    reportNextPaint_ = true;
    // Уже созданные кнопки остаются внутри области после уменьшения окна.
    for (auto *button : findChildren<QPushButton *>(QString(), Qt::FindDirectChildrenOnly)) {
        button->move(std::clamp(button->x(), 0, std::max(0, width() - button->width())),
                     std::clamp(button->y(), 0, std::max(0, height() - button->height())));
    }
    emit eventReported(tr("Resize области: %1 × %2").arg(width()).arg(height()));
}


#pragma once

#include <QFrame>
#include <QColor>

// Область демонстрирует обычные события Qt и посылает собственные сигналы.
class EventArea : public QFrame {
    Q_OBJECT
public:
    explicit EventArea(QWidget *parent = nullptr);
    void setFigureColor(const QColor &color);
    void setFigureSize(int size);
    void setSquare(bool square);
    void requestPaint();

signals:
    void eventReported(const QString &message);
    void buttonCreated(int number);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    QColor color_{"#3484d2"};
    int size_ = 60;
    bool square_ = false;
    int nextButton_ = 0;
    int paintCount_ = 0;
    bool reportNextPaint_ = true;
};

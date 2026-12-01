#pragma once

#include <QMainWindow>
#include <QTimer>
#include <memory>

namespace Ui { class MainWindow; }

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    bool eventFilter(QObject *object, QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void onColorButtonClicked(); // Один слот для трёх разных кнопок.
    void onTimerTick();

private:
    void log(const QString &message);
    void applyColor(int index);
    std::unique_ptr<Ui::MainWindow> ui_;
    QTimer timer_;
    int ticks_ = 0;
    int sharedCalls_ = 0;
};

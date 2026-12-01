#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QDateTime>
#include <QEvent>
#include <QHeaderView>
#include <QMessageBox>
#include <QResizeEvent>
#include <QSignalBlocker>
#include <QTextDocument>

namespace {
const QStringList colors = {"#3484d2", "#279366", "#e18a27"};
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui_(std::make_unique<Ui::MainWindow>()) {
    ui_->setupUi(this); // Создаёт объекты и применяет design-time свойства из .ui.
    ui_->eventsLayout->setStretch(1, 1);
    ui_->eventLog->document()->setMaximumBlockCount(250);
    ui_->splitter->setSizes({350, 780});
    ui_->splitter->setStretchFactor(1, 1);
    ui_->dateEdit->setDate(QDate::currentDate());
    ui_->timeEdit->setTime(QTime::currentTime());
    timer_.setInterval(1000);


    // Сигнал одного объекта вызывает метод другого объекта.
    connect(ui_->textInput, &QLineEdit::textChanged, this, [this](const QString &text) {
        ui_->previewLabel->setText(text);
        ui_->colorButton1->setText(text.isEmpty() ? tr("Кнопка 1") : text);
        log(tr("textChanged: «%1»").arg(text));
    });
    connect(ui_->enabledCheck, &QCheckBox::toggled, this, [this](bool enabled) {
        ui_->textInput->setEnabled(enabled);
        for (auto *button : {ui_->colorButton1, ui_->colorButton2, ui_->colorButton3})
            button->setEnabled(enabled);
        log(tr("toggled: поле и три кнопки %1").arg(enabled ? tr("активны") : tr("неактивны")));
    });
    connect(ui_->squareRadio, &QRadioButton::toggled, this, [this](bool square) {
        ui_->eventArea->setSquare(square);
        log(square ? tr("Выбран квадрат") : tr("Выбран круг"));
    });
    connect(ui_->colorCombo, &QComboBox::currentIndexChanged, this, &MainWindow::applyColor);
    connect(ui_->colorList, &QListWidget::currentRowChanged, ui_->colorCombo, &QComboBox::setCurrentIndex);
    connect(ui_->sizeSlider, &QSlider::valueChanged, ui_->sizeSpin, &QSpinBox::setValue);
    connect(ui_->sizeSpin, &QSpinBox::valueChanged, this, [this](int size) {
        ui_->sizeSlider->setValue(size); // Сигнал не повторится, если значение не изменилось.
        ui_->sizeProgress->setValue(size);
        ui_->eventArea->setFigureSize(size);
        log(tr("valueChanged: размер %1 px").arg(size));
    });

    for (auto *button : {ui_->colorButton1, ui_->colorButton2, ui_->colorButton3}) {
        connect(button, &QPushButton::clicked, this, &MainWindow::onColorButtonClicked);
        button->installEventFilter(this); // Показываем Enter/Leave для обычной кнопки.
    }
    connect(ui_->callHandlerButton, &QPushButton::clicked, this, [this] {
        log(tr("Прямой вызов метода-обработчика; сигнал clicked трёх кнопок не испускается"));
        onColorButtonClicked();
    });
    connect(ui_->clickButton, &QPushButton::clicked, this, [this] {
        log(tr("Вызов colorButton1->click(): при активной кнопке будет сигнал clicked"));
        ui_->colorButton1->click();
    });

    connect(&timer_, &QTimer::timeout, this, &MainWindow::onTimerTick);
    connect(ui_->timerCheck, &QCheckBox::toggled, this, [this](bool running) {
        if (running) timer_.start();
        else timer_.stop();
        log(running ? tr("Таймер запущен") : tr("Таймер остановлен"));
    });
    connect(ui_->intervalDial, &QDial::valueChanged, this, [this](int value) {
        timer_.setInterval(value * 100);
        ui_->intervalLabel->setText(tr("Интервал: %1 мс").arg(timer_.interval()));
        log(tr("Интервал таймера изменён: %1 мс").arg(timer_.interval()));
    });
    connect(ui_->delayButton, &QPushButton::clicked, this, [this] {
        ui_->delayButton->setEnabled(false);
        log(tr("singleShot: ожидание 2 секунды; интерфейс продолжает работать"));
        QTimer::singleShot(2000, this, [this] {
            log(tr("singleShot: 2 секунды прошли"));
            ui_->previewLabel->setText(tr("Задержка завершена!"));
            ui_->delayButton->setEnabled(true);
        });
    });
    connect(ui_->eventArea, &EventArea::eventReported, this, &MainWindow::log);
    connect(ui_->eventArea, &EventArea::buttonCreated, this, [this](int number) {
        log(tr("Создана динамическая кнопка %1 со своим обработчиком").arg(number));
    });
    connect(ui_->tabs, &QTabWidget::currentChanged, this, [this](int index) {
        log(tr("currentChanged: вкладка %1 — %2").arg(index).arg(ui_->tabs->tabText(index)));
    });
    connect(ui_->splitter, &QSplitter::splitterMoved, this, [this](int position, int) {
        log(tr("splitterMoved: положение разделителя %1").arg(position));
    });
    connect(ui_->actionRepaint, &QAction::triggered, this, [this] {
        log(tr("Меню: update() запрашивает Paint"));
        ui_->tabs->setCurrentIndex(0);
        ui_->eventArea->requestPaint();
    });
    connect(ui_->actionNextTab, &QAction::triggered, this, [this] {
        ui_->tabs->setCurrentIndex((ui_->tabs->currentIndex() + 1) % ui_->tabs->count());
        log(tr("Меню: переключение вкладки"));
    });
    connect(ui_->actionOrientation, &QAction::triggered, this, [this] {
        ui_->splitter->setOrientation(ui_->splitter->orientation() == Qt::Horizontal
            ? Qt::Vertical : Qt::Horizontal);
        log(tr("Меню: изменена ориентация QSplitter"));
    });
    connect(ui_->actionAbout, &QAction::triggered, this, [this] {
        log(tr("Меню: открыта справка"));
        QMessageBox::information(this, tr("Лабораторная 1"),
            tr("C++ и Qt Widgets.\nСигналы/слоты: connect().\n"
               "События: paintEvent, mousePressEvent, keyPressEvent и другие.\n"
               "Форма до запуска редактируется в mainwindow.ui."));
    });

    // Дерево хранит группы компонентов, выбор узла изменяет надпись.
    auto *root = new QTreeWidgetItem(ui_->componentTree, {tr("Элементы интерфейса")});
    new QTreeWidgetItem(root, {tr("Кнопка — clicked, text, enabled")});
    new QTreeWidgetItem(root, {tr("Поле — textChanged, text")});
    new QTreeWidgetItem(root, {tr("Таймер — timeout, interval")});
    ui_->componentTree->expandAll();
    connect(ui_->componentTree, &QTreeWidget::currentItemChanged, this,
        [this](QTreeWidgetItem *item, QTreeWidgetItem *) {
            if (!item) return;
            ui_->previewLabel->setText(item->text(0));
            log(tr("Дерево: %1").arg(item->text(0)));
        });

    const QStringList names = {tr("Текст надписи"), tr("Заголовок группы"), tr("Заголовок окна")};
    const QStringList values = {ui_->previewLabel->text(), ui_->controlGroup->title(), windowTitle()};
    for (int row = 0; row < 3; ++row) {
        auto *name = new QTableWidgetItem(names[row]);
        name->setFlags(name->flags() & ~Qt::ItemIsEditable);
        ui_->propertyTable->setItem(row, 0, name);
        ui_->propertyTable->setItem(row, 1, new QTableWidgetItem(values[row]));
    }
    ui_->propertyTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    connect(ui_->propertyTable, &QTableWidget::cellChanged, this, [this](int row, int column) {
        if (column != 1) return;
        const QString text = ui_->propertyTable->item(row, column)->text();
        if (row == 0) ui_->previewLabel->setText(text);
        if (row == 1) ui_->controlGroup->setTitle(text);
        if (row == 2) setWindowTitle(text);
        log(tr("cellChanged: строка %1, «%2»").arg(row).arg(text));
    });
    connect(ui_->noteEdit, &QTextEdit::textChanged, this, [this] {
        ui_->previewLabel->setText(ui_->noteEdit->toPlainText().section('\n', 0, 0));
        log(tr("QTextEdit: текст изменён; первая строка передана в QLabel"));
    });
    connect(ui_->dateEdit, &QDateEdit::dateChanged, this, [this](const QDate &date) {
        ui_->previewLabel->setText(date.toString("dd.MM.yyyy"));
        log(tr("dateChanged: %1").arg(date.toString("dd.MM.yyyy")));
    });
    connect(ui_->timeEdit, &QTimeEdit::timeChanged, this, [this](const QTime &time) {
        ui_->previewLabel->setText(time.toString("HH:mm:ss"));
        log(tr("timeChanged: %1").arg(time.toString("HH:mm:ss")));
    });
    applyColor(0);
    log(tr("Приложение готово. Для клавиатурных событий щёлкните по области справа."));
}

MainWindow::~MainWindow() = default;

void MainWindow::applyColor(int index) {
    if (index < 0 || index >= colors.size()) return;
    ui_->eventArea->setFigureColor(QColor(colors[index]));
    // Блокировка сигнала исключает повторный обход связи список → combo → список.
    const QSignalBlocker blocker(ui_->colorList);
    ui_->colorList->setCurrentRow(index);
    log(tr("currentIndexChanged: цвет %1").arg(ui_->colorCombo->itemText(index)));
}

void MainWindow::onColorButtonClicked() {
    // sender() определяет объект, чей сигнал запустил слот. При прямом вызове
    // из другого обработчика sender() может указывать на служебную кнопку.
    auto *button = qobject_cast<QPushButton *>(sender());
    const bool isColorButton = button == ui_->colorButton1 || button == ui_->colorButton2
        || button == ui_->colorButton3;
    ++sharedCalls_;
    if (isColorButton) {
        button->setStyleSheet(QString("background-color: %1; color: white;")
            .arg(colors[(sharedCalls_ - 1) % colors.size()]));
        log(tr("Общий обработчик #%1: %2 меняет свой цвет").arg(sharedCalls_).arg(button->objectName()));
    } else {
        ui_->previewLabel->setText(tr("Прямой вызов обработчика #%1").arg(sharedCalls_));
        log(tr("Общий обработчик #%1 вызван напрямую").arg(sharedCalls_));
    }
}

void MainWindow::onTimerTick() {
    ui_->timerDisplay->display(++ticks_);
    log(tr("timeout: тик %1").arg(ticks_));
}

void MainWindow::log(const QString &message) {
    ui_->eventLabel->setText(message);
    ui_->eventLog->appendPlainText(QTime::currentTime().toString("HH:mm:ss.zzz") + "  " + message);
    ui_->statusbar->showMessage(message);
}

bool MainWindow::eventFilter(QObject *object, QEvent *event) {
    if (event->type() == QEvent::Enter) {
        ui_->previewLabel->setText(tr("Мышь над %1").arg(object->objectName()));
        log(tr("Enter: %1").arg(object->objectName()));
    } else if (event->type() == QEvent::Leave) {
        log(tr("Leave: %1").arg(object->objectName()));
    }
    return QMainWindow::eventFilter(object, event); // Не поглощаем событие.
}

void MainWindow::resizeEvent(QResizeEvent *event) {
    QMainWindow::resizeEvent(event);
    log(tr("Resize окна: %1 × %2").arg(event->size().width()).arg(event->size().height()));
}

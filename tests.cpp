#include "mainwindow.h"
#include "eventarea.h"

#include <QtTest>
#include <QtWidgets>

class LabTests : public QObject {
    Q_OBJECT
private:
    template<class T> T *get(MainWindow &window, const char *name) {
        auto *object = window.findChild<T *>(QString::fromLatin1(name));
        Q_ASSERT(object);
        return object;
    }

private slots:
    void textAndActivity() {
        MainWindow window;
        auto *input = get<QLineEdit>(window, "textInput");
        input->setText("Проверка текста");
        QCOMPARE(get<QLabel>(window, "previewLabel")->text(), QString("Проверка текста"));
        QCOMPARE(get<QPushButton>(window, "colorButton1")->text(), input->text());
        get<QCheckBox>(window, "enabledCheck")->setChecked(false);
        QVERIFY(!input->isEnabled());
        QVERIFY(!get<QPushButton>(window, "colorButton1")->isEnabled());
        get<QCheckBox>(window, "enabledCheck")->setChecked(true);
        QVERIFY(input->isEnabled());
    }

    void sharedHandlerAndProgrammaticClick() {
        MainWindow window;
        for (const char *name : {"colorButton1", "colorButton2", "colorButton3"}) {
            auto *button = get<QPushButton>(window, name);
            button->click();
            QVERIFY(!button->styleSheet().isEmpty());
        }
        auto *first = get<QPushButton>(window, "colorButton1");
        QSignalSpy spy(first, &QPushButton::clicked);
        get<QPushButton>(window, "callHandlerButton")->click();
        QCOMPARE(spy.count(), 0); // Прямой вызов метода не создаёт clicked.
        QVERIFY(get<QLabel>(window, "previewLabel")->text().contains("Прямой вызов"));
        get<QPushButton>(window, "clickButton")->click();
        QCOMPARE(spy.count(), 1);
        get<QCheckBox>(window, "enabledCheck")->setChecked(false);
        get<QPushButton>(window, "clickButton")->click();
        QCOMPARE(spy.count(), 1); // click() не действует на неактивную кнопку.
    }

    void linkedValuesAndLists() {
        MainWindow window;
        get<QSlider>(window, "sizeSlider")->setValue(85);
        QCOMPARE(get<QSpinBox>(window, "sizeSpin")->value(), 85);
        QCOMPARE(get<QProgressBar>(window, "sizeProgress")->value(), 85);
        get<QSpinBox>(window, "sizeSpin")->setValue(35);
        QCOMPARE(get<QSlider>(window, "sizeSlider")->value(), 35);
        get<QListWidget>(window, "colorList")->setCurrentRow(2);
        QCOMPARE(get<QComboBox>(window, "colorCombo")->currentIndex(), 2);
        get<QComboBox>(window, "colorCombo")->setCurrentIndex(1);
        QCOMPARE(get<QListWidget>(window, "colorList")->currentRow(), 1);
        get<QRadioButton>(window, "squareRadio")->setChecked(true);
        QVERIFY(!get<QRadioButton>(window, "circleRadio")->isChecked());
    }

    void galleryAndMenus() {
        MainWindow window;
        get<QAction>(window, "actionNextTab")->trigger();
        QCOMPARE(get<QTabWidget>(window, "tabs")->currentIndex(), 1);
        get<QAction>(window, "actionOrientation")->trigger();
        QCOMPARE(get<QSplitter>(window, "splitter")->orientation(), Qt::Vertical);
        auto *table = get<QTableWidget>(window, "propertyTable");
        table->item(1, 1)->setText("Новая группа");
        QCOMPARE(get<QGroupBox>(window, "controlGroup")->title(), QString("Новая группа"));
        table->item(2, 1)->setText("Новое окно");
        QCOMPARE(window.windowTitle(), QString("Новое окно"));
        auto *tree = get<QTreeWidget>(window, "componentTree");
        tree->setCurrentItem(tree->topLevelItem(0)->child(0));
        QVERIFY(get<QLabel>(window, "previewLabel")->text().contains("Кнопка"));
        get<QTextEdit>(window, "noteEdit")->setPlainText("Первая строка\nВторая");
        QCOMPARE(get<QLabel>(window, "previewLabel")->text(), QString("Первая строка"));
        get<QDateEdit>(window, "dateEdit")->setDate(QDate(2025, 1, 2));
        QCOMPARE(get<QLabel>(window, "previewLabel")->text(), QString("02.01.2025"));
        get<QTimeEdit>(window, "timeEdit")->setTime(QTime(12, 34, 56));
        QCOMPARE(get<QLabel>(window, "previewLabel")->text(), QString("12:34:56"));
    }

    void mouseKeyboardPaintAndLifetime() {
        MainWindow window;
        window.show();
        QTest::qWait(50);
        auto *area = get<EventArea>(window, "eventArea");
        QSignalSpy events(area, &EventArea::eventReported);
        QSignalSpy created(area, &EventArea::buttonCreated);
        QTest::mouseClick(area, Qt::LeftButton, Qt::NoModifier, QPoint(60, 120));
        QCOMPARE(created.count(), 1);
        QPointer<QPushButton> button = area->findChild<QPushButton *>("dynamicButton1");
        QVERIFY(button);
        button->click();
        QVERIFY(button->text().endsWith(": 1"));
        QTest::keyClick(area, Qt::Key_A);
        QTest::mouseMove(area, QPoint(220, 180));
        area->resize(area->width() - 10, area->height() - 10);
        get<QAction>(window, "actionRepaint")->trigger();
        QTest::qWait(80);
        QStringList messages;
        for (const auto &args : events) messages << args[0].toString();
        for (const QString &kind : {QString("MousePress"), QString("MouseRelease"),
                 QString("MouseMove"), QString("KeyPress"), QString("KeyRelease"),
                 QString("Resize"), QString("Paint")}) {
            QVERIFY2(messages.join('\n').contains(kind), qPrintable(kind));
        }
        // Эмулируем событие контекстного меню как при правом щелчке.
        QContextMenuEvent context(QContextMenuEvent::Mouse, QPoint(5, 5), button->mapToGlobal(QPoint(5, 5)));
        QApplication::sendEvent(button, &context);
        QTRY_VERIFY(button.isNull()); // deleteLater действительно уничтожил объект.
    }

    void timerAndDelay() {
        MainWindow window;
        get<QDial>(window, "intervalDial")->setValue(1);
        auto *check = get<QCheckBox>(window, "timerCheck");
        auto *display = get<QLCDNumber>(window, "timerDisplay");
        check->setChecked(true);
        QTRY_VERIFY(display->intValue() >= 1);
        check->setChecked(false);
        const int stoppedValue = display->intValue();
        QTest::qWait(200);
        QCOMPARE(display->intValue(), stoppedValue);
        auto *delay = get<QPushButton>(window, "delayButton");
        delay->click();
        QVERIFY(!delay->isEnabled());
        // Во время задержки поле продолжает принимать изменения.
        get<QLineEdit>(window, "textInput")->setText("Интерфейс работает");
        QCOMPARE(get<QLabel>(window, "previewLabel")->text(), QString("Интерфейс работает"));
        QTRY_VERIFY_WITH_TIMEOUT(delay->isEnabled(), 3000);
        QCOMPARE(get<QLabel>(window, "previewLabel")->text(), QString("Задержка завершена!"));
    }

    void screenshots() {
        const QString directory = qEnvironmentVariable("LAB_SCREENSHOT_DIR");
        if (directory.isEmpty()) QSKIP("Снимки не запрошены");
        MainWindow window;
        window.show();
        QTest::qWait(150);
        QVERIFY(window.grab().save(directory + "/events.png"));
        auto *area = get<EventArea>(window, "eventArea");
        QTest::mouseClick(area, Qt::LeftButton, Qt::NoModifier, QPoint(60, 120));
        QTest::mouseClick(area, Qt::LeftButton, Qt::NoModifier, QPoint(260, 220));
        QTest::qWait(50);
        QVERIFY(window.grab().save(directory + "/dynamic-buttons.png"));
        get<QTabWidget>(window, "tabs")->setCurrentIndex(1);
        QTest::qWait(100);
        QVERIFY(window.grab().save(directory + "/gallery.png"));
    }

    void paintDoesNotLoopThroughLog() {
        MainWindow window;
        window.show();
        QTest::qWait(100);
        auto *area = get<EventArea>(window, "eventArea");
        QSignalSpy events(area, &EventArea::eventReported);
        area->requestPaint();
        QTest::qWait(150);
        const int count = events.count();
        QVERIFY(count >= 1);
        QVERIFY(count < 10);
        QTest::qWait(150);
        QCOMPARE(events.count(), count);
    }
};

QTEST_MAIN(LabTests)
#include "tests.moc"

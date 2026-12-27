#ifdef __aarch64__
#include <arm_acle.h>
#endif
#include <QtWidgets>
#include <cstdio>
#include "Canvas.h"

static void expect(bool ok, const char *what) {
    if (!ok) qFatal("Failed: %s", what);
    printf("PASS  %s\n", what);
}
static void checkDesktop() {
    QWidget *desk = nullptr;
    for (auto *w : QApplication::topLevelWidgets())
        if (w->windowTitle() == "Pane") desk = w;
    expect(desk, "desktop launched");
    auto button = [=](QString text) -> QPushButton* {
        for (auto *b : desk->findChildren<QPushButton*>())
            if (b->text() == text) return b;
        qFatal("Missing button");
    };
    auto note = desk->findChild<QPlainTextEdit*>();
    auto pick = desk->findChild<QComboBox*>();
    auto win = note->parentWidget();
    auto label = QString::fromUtf8("Coffee at 10 — café");
    expect(!note->isVisible(), "clean launch");
    button("Notes")->click();
    expect(note->isVisible(), "taskbar launch");
    if (qEnvironmentVariable("PANE_STEP") == "write") {
        expect(pick->currentIndex() == 2, "fresh wallpaper");
        pick->setCurrentIndex(1);
        note->setPlainText(label);
        expect(win->windowTitle().contains("Saved"), "saved");
        win->close();
        expect(!note->isVisible(), "closed");
        button("Notes")->click();
        expect(note->isVisible() && note->toPlainText() == label, "reopened");
        win->showMinimized();
        button("Notes")->click();
        expect(note->isVisible() && !win->isMinimized(), "restored");
    } else {
        expect(note->toPlainText() == label, "UTF-8 note after restart");
        expect(pick->currentIndex() == 1, "theme after restart");
        button("Orbit")->click();
        expect(!button("Orbit")->icon().isNull(), "Orbit artwork");
    }
    Canvas *pad = nullptr;
    for (auto *w : desk->findChildren<QWidget*>())
        if (auto *view = dynamic_cast<Canvas*>(w)) pad = view;
    expect(pad && !pad->isVisible(), "Paint starts hidden");
    button("Paint")->click();
    expect(pad->isVisible(), "Paint launched");
    if (qEnvironmentVariable("PANE_STEP") == "write") {
        auto original = pad->page;
        pad->remember();
        pad->tool = "Box";
        pad->start = QPoint(50, 50);
        pad->ink = QColor("#172043");
        pad->stroke(QPoint(450, 450));
        pad->ink = QColor("#e16544");
        pad->fill(QPoint(100, 100));
        expect(pad->page.pixelColor(10, 10) == QColor(Qt::white), "bucket stops at border");
        expect(pad->page.pixelColor(100, 100) == pad->ink, "fill inside border");
        auto picture = pad->page;
        pad->step(true);
        expect(pad->page == original, "undo");
        pad->step(false);
        expect(pad->page == picture, "redo");
        pad->parentWidget()->resize(755, 430);
        QApplication::processEvents();
        QPoint pt = pad->paper().center();
        QMouseEvent pointer(QEvent::MouseMove, pt, pad->mapToGlobal(pt),
                            Qt::NoButton, Qt::NoButton, Qt::NoModifier);
        expect((pad->pixel(&pointer)-QPoint(600,375)).manhattanLength() < 8,
               "resized window maps to same sheet");
        auto path = pad->path;
        pad->path = path + "/invalid";
        pad->save();
        expect(pad->status->text()=="Save failed", "write failure reported");
        pad->path = path;
        pad->save();
        for (auto *a : pad->actions()) {
            if (a->text()!="Open" && a->text()!="Export PNG") continue;
            bool cancelled = false;
            QTimer::singleShot(100, [&cancelled] {
                for (auto *w : QApplication::topLevelWidgets())
                    if (auto *dlg = qobject_cast<QFileDialog*>(w)) {
                        cancelled = true;
                        dlg->reject();
                    }
            });
            a->trigger();
            expect(cancelled && pad->page == picture, "cancel leaves picture intact");
        }
        for (const auto &name : {"Brush","Line","Oval","Eraser"}) {
            pad->remember();
            pad->tool = name;
            pad->ink = QColor("#00b998");
            pad->start = pad->last = QPoint(71, 71);
            pad->stroke(QPoint(291, 230));
            expect(pad->page != picture, name);
            pad->step(true);
        }
        expect(pad->page == picture, "recovered original after tool trials");
    } else {
        expect(pad->page.pixelColor(100,100)==QColor("#e16544"), "PNG survives restart");
        auto *area = desk->findChild<QMdiArea*>();
        auto point = QPoint(16, 16);
        auto *view = area->viewport();
        QContextMenuEvent right(QContextMenuEvent::Mouse,point,view->mapToGlobal(point));
        QApplication::sendEvent(view, &right);
        auto menu = qobject_cast<QMenu*>(QApplication::activePopupWidget());
        expect(menu && menu->actions().first()->text()=="Paint","desktop right click");
        menu->close();
    }


    desk->close();
    qApp->quit();
}
static void setup() {
    auto name = qEnvironmentVariable("PANE_TEST_ID");
    if (!name.startsWith("PaneTest-")) qFatal("Use ./test");
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setApplicationName(name);
    QTimer::singleShot(350, checkDesktop);
}
Q_COREAPP_STARTUP_FUNCTION(setup)

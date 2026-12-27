#ifdef __aarch64__
#include <arm_acle.h>
#endif
#include <QtWidgets>
#include <cstdio>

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

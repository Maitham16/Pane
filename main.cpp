#ifdef __aarch64__
#include <arm_acle.h>
#endif
#include <QtWidgets>

#include "Canvas.h"

class Chrome : public QProxyStyle {
public:
    Chrome() : QProxyStyle("Fusion") {}
    void drawComplexControl(ComplexControl cc, const QStyleOptionComplex *o,
        QPainter *p, const QWidget *w) const override {
        auto t = qstyleoption_cast<const QStyleOptionTitleBar*>(o);
        if (!t || cc != CC_TitleBar)
            return QProxyStyle::drawComplexControl(cc, o, p, w);

        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        bool active = t->state & State_Active;
        p->fillRect(t->rect, QColor(active ? "#202e50" : "#43516e"));
        auto r = [&](SubControl sc) { return subControlRect(cc, o, sc, w); };
        t->icon.paint(p, r(SC_TitleBarSysMenu).adjusted(3,3,-3,-3));
        p->setPen(Qt::white);
        auto box = r(SC_TitleBarLabel).adjusted(8,0,-6,0);
        p->drawText(box, Qt::AlignVCenter,
            p->fontMetrics().elidedText(t->text, Qt::ElideRight, box.width()));

        for (auto sc : {SC_TitleBarMinButton, SC_TitleBarMaxButton,
                        SC_TitleBarNormalButton, SC_TitleBarCloseButton}) {
            if (!(t->subControls & sc) || r(sc).isEmpty()) continue;
            bool x = sc == SC_TitleBarCloseButton;
            if (t->activeSubControls & sc)
                p->fillRect(r(sc), QColor(x ? "#dc4760" : "#536d9f"));
            auto c = r(sc).center();
            p->save();
            p->translate(c);
            if (x) {
                p->drawLine(-5,-5,5,5);
                p->drawLine(-5,5,5,-5);
            } else if (sc == SC_TitleBarMinButton)
                p->drawLine(-5,4,5,4);
            else p->drawRect(-5,-5,10,10);
            p->restore();
        }
        p->restore();
    }
};

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    QWidget desk;
    desk.setWindowTitle("Pane");
    desk.resize(1280, 720);

    auto column = new QVBoxLayout(&desk);
    column->setContentsMargins(0, 0, 0, 0);
    auto area = new QMdiArea;
    area->setBackground(QColor("#234590"));
    column->addWidget(area);

    auto bar = new QHBoxLayout;
    column->addLayout(bar);
    auto start = new QPushButton("Start");
    bar->addWidget(start);
    bar->addStretch();
    bar->addWidget(new QLabel("Pane"));

    auto menu = new QMenu(&desk);
    QObject::connect(start, &QPushButton::clicked, [&] {
        auto p = start->mapToGlobal(QPoint(0, -10));
        menu->popup(p - QPoint(0, menu->sizeHint().height()));
    });

    auto pin = [&](QString name, QWidget *view, QPoint at) {
        auto win = area->addSubWindow(view);
        win->setAttribute(Qt::WA_DeleteOnClose, false);
        win->setWindowTitle(name);
        win->resize(520, 325);
        win->move(at);
        auto open = [=] {
            view->show();
            win->showNormal();
            area->setActiveSubWindow(win);
            win->raise();
            view->setFocus();
        };

        menu->addAction(name, open);
        auto key = new QPushButton(name);
        bar->insertWidget(bar->count() - 2, key);
        QObject::connect(key, &QPushButton::clicked, [=] {
            if (area->activeSubWindow() == win && win->isVisible()
                && !win->isMinimized())
                win->hide();
            else
                open();
        });
        auto side = new QMenu(key);
        side->addAction("Open " + name, open);
        side->addAction("Maximize", [=] { open(); win->showMaximized(); });
        side->addAction("Minimize", win, &QWidget::showMinimized);
        side->addAction("Close", win, &QWidget::close);
        key->setContextMenuPolicy(Qt::CustomContextMenu);
        QObject::connect(key, &QWidget::customContextMenuRequested,
            [=](QPoint) {
                int y = -side->sizeHint().height() - 8;
                side->popup(key->mapToGlobal(QPoint(0, y)));
            });

        return win;
    };

    auto note = new QPlainTextEdit;
    note->setPlaceholderText("Write something...");
    pin("Notes", note, {110, 82});

    using Paths = QStandardPaths;
    auto home = Paths::writableLocation(Paths::AppDataLocation);
    QDir().mkpath(home);
    auto path = home + "/Note.txt";
    auto title = [=](QString state) {
        note->parentWidget()->setWindowTitle("Notes  -  " + state);
    };

    QFile file(path);
    if (file.open(QFile::ReadOnly)) {
        note->setPlainText(QString::fromUtf8(file.readAll()));
        file.close();
        title("Note.txt");
    } else if (file.exists()) {
        note->setReadOnly(true);
        title("Cannot read Note.txt");
    }

    auto save = [=] {
        QSaveFile out(path);
        auto data = note->toPlainText().toUtf8();
        bool ok = out.open(QFile::WriteOnly)
            && out.write(data) == data.size() && out.commit();
        title(ok ? "Saved" : "Save failed");
        return ok;
    };
    QObject::connect(note, &QPlainTextEdit::textChanged, save);

    auto retry = new QShortcut(QKeySequence::Save, note);
    QObject::connect(retry, &QShortcut::activated, [=] {
        if (!note->isReadOnly()) save();
    });

    auto files = new QTreeView;
    auto model = new QFileSystemModel(files);
    files->setModel(model);
    files->setRootIndex(model->setRootPath(home));
    files->setColumnWidth(0, 213);
    files->hideColumn(2);
    files->setRootIsDecorated(false);
    files->setColumnWidth(1, 105);
    pin("Files", files, {555, 215});

    QObject::connect(files, &QTreeView::doubleClicked,
        [=](QModelIndex index) {
            if (model->filePath(index) == path)
                menu->actions().first()->trigger();
        });
    menu->addAction("Show folder in Finder", [=] {
        QDesktopServices::openUrl(QUrl::fromLocalFile(home));
    });

    auto panel = new QWidget;
    auto form = new QVBoxLayout(panel);
    form->addWidget(new QLabel("Wallpaper"));
    auto theme = new QComboBox;
    theme->addItems({"Afterglow", "Moonrise"});
    form->addWidget(theme);
    form->addStretch();
    pin("Settings", panel, {390, 204})->resize(365, 180);
    for (auto win : area->subWindowList()) win->hide();

    auto art = app.applicationDirPath() + "/art/";
    theme->addItem("Halo");
    auto fresh = !QFile::exists(home + "/.pane.ini");
    auto paint = [=](int night) {
        QPixmap sky(2560, 1440);
        QPainter p(&sky);
        p.scale(2, 2);
        p.setRenderHint(QPainter::Antialiasing);
        QLinearGradient light(0, 0, 0, 515);
        light.setColorAt(0, QColor(night ? "#08143f" : "#593e99"));
        light.setColorAt(.62, QColor(night ? "#2861ab" : "#fa7975"));
        light.setColorAt(1, QColor(night ? "#64cecc" : "#ffda88"));
        p.fillRect(0, 0, 1280, 720, light);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(night ? "#dfffff" : "#fff3c9"));
        p.drawEllipse(QPoint(924, 307), 84, 84);

        for (int i = 0; i < 6; ++i) {
            QPolygonF ridge;
            for (int x = 0; x <= 1280; ++x) {
                double y = 357 + i * 58 + 76 * sin(x*.005 + i*.8)
                    + 29 * cos(x*.016 + i*7) + 4 * sin(x*.14);
                ridge << QPointF(x, y);
            }
            ridge << QPointF(1280,720) << QPointF(0,720);
            p.setBrush(QColor(48-i*7, 37-i*3, 91-i*9, 94+i*30));
            p.drawPolygon(ridge);
        }
        p.end();
        if (night == 2 && QFile::exists(art + "Halo.jpg"))
            sky.load(art + "Halo.jpg");
        area->setProperty("sky", sky);
        area->setProperty("applied", QSize());
        QSettings(home + "/.pane.ini", QSettings::IniFormat).setValue("night", night);
    };

    theme->setCurrentIndex(QSettings(home + "/.pane.ini", QSettings::IniFormat)
        .value("night", 0).toInt());
    paint(theme->currentIndex());
    QObject::connect(theme, &QComboBox::currentIndexChanged, paint);
    if (fresh) theme->setCurrentIndex(2);
    auto clock = new QLabel;
    bar->addWidget(clock);
    auto update = [=] {
        clock->setText(QTime::currentTime().toString("hh:mm"));
        auto size = area->viewport()->size();
        if (area->property("applied").toSize() == size) return;
        auto sky = area->property("sky").value<QPixmap>();
        area->setBackground(sky.scaled(size,
            Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
        area->setProperty("applied", size);
    };
    QTimer timer;
    QObject::connect(&timer, &QTimer::timeout, update);
    timer.start(150);
    QTimer::singleShot(0, update);

    desk.setMinimumSize(820, 560);
    column->setSpacing(0);
    bar->setContentsMargins(14, 9, 18, 9);
    start->setObjectName("start");
    app.setFont(QFont("Helvetica Neue", 14));
    app.setStyleSheet(R"(
        QPushButton, QMenu, QLabel {
            background: #10172e; color: white; padding: 8px 18px;
        }
        QPushButton { border: none; border-radius: 7px; }
        QPushButton:hover, QMenu::item:selected { background: #385789; }
        QPushButton#start { background: #3764e8; font-weight: bold; }
        QMenu::item { padding: 10px 24px; }
        QPlainTextEdit { padding: 15px; font-size: 23px; }
        QTreeView::item { height: 36px; }
    )");
    desk.setAutoFillBackground(true);
    auto palette = desk.palette();
    palette.setColor(QPalette::Window, QColor("#10172e"));
    desk.setPalette(palette);
    menu->addAction("Tile windows", area, &QMdiArea::tileSubWindows);
    menu->addSeparator();
    menu->addAction("Quit Pane", &desk, &QWidget::close);

    auto orbit = new QLabel;
    orbit->setAlignment(Qt::AlignCenter);
    orbit->setMinimumSize(320, 205);
    auto globe = pin("Orbit", orbit, {120, 108});
    globe->hide();
    globe->resize(480, 405);
    globe->setWindowTitle("Orbit   /   Move the pointer to rotate");

    QTimer spin;
    QObject::connect(&spin, &QTimer::timeout, [=] {
        if (!orbit->isVisible()) return;
        auto pos = orbit->mapFromGlobal(QCursor::pos());
        QMatrix4x4 turn;
        turn.rotate(pos.y()*.9f, 1, 0, 0);
        turn.rotate(pos.x()*.8f, 0, 1, 0);
        QPixmap image(720, 720);
        image.fill(QColor("#10172e"));
        QPainter p(&image);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);

        QMultiMap<float, QVector3D> points;
        for (int i = 0; i < 780; i++) {
            double y = 1 - (i+.5)/390;
            double r = sqrt(1-y*y), a = i*2.39996;
            auto v = turn.map(QVector3D(r*cos(a), y, r*sin(a)));
            points.insert(v.z(), v);
        }

        for (auto v : points) {
            double scale = 275 / (1.12 - .31*v.z());
            double radius = 8 + 5*v.z();
            auto color = QColor::fromHsvF(.65+.13*v.y(),
                .67, .65+.35*v.z());
            p.setBrush(color);
            p.drawEllipse(QPointF(360+v.x()*scale, 360+v.y()*scale),
                radius, radius);
        }
        p.end();
        int side = qMax(100, qMin(orbit->width()-40, orbit->height()-16));
        orbit->setPixmap(image.scaled(side, side,
            Qt::KeepAspectRatio, Qt::SmoothTransformation));
    });
    spin.start(33);

    auto studio = new QWidget;
    auto layout = new QVBoxLayout(studio);
    auto strip = new QHBoxLayout;
    auto actions = new QToolBar;
    auto canvas = new Canvas;
    auto status = new QLabel("1200 × 750");
    canvas->status = status;
    canvas->path = home + "/Painting.png";
    canvas->setCursor(Qt::CrossCursor);
    canvas->setMinimumSize(360, 215);
    canvas->page.fill(Qt::white);
    layout->addWidget(actions);
    layout->addLayout(strip);
    layout->addWidget(canvas, 1);

    if (QFile::exists(canvas->path)) {
        QImage saved(canvas->path);
        if (saved.size() == canvas->page.size())
            canvas->page = saved.convertToFormat(QImage::Format_RGB32);
        else {
            canvas->setDisabled(true);
            status->setText("Unreadable");
        }
    }

    auto tools = new QComboBox;
    tools->addItems({"Brush", "Eraser", "Line", "Box", "Oval", "Fill"});
    auto size = new QSpinBox;
    size->setRange(1, 96);
    size->setValue(canvas->widthPx);
    size->setSuffix(" px");
    auto solid = new QCheckBox("Solid");
    strip->addWidget(tools);
    strip->addWidget(size);
    strip->addWidget(solid);
    QObject::connect(tools, &QComboBox::currentTextChanged,
        [=](QString t) { canvas->tool = t; });
    QObject::connect(size, &QSpinBox::valueChanged,
        [=](int n) { canvas->widthPx = n; });
    QObject::connect(solid, &QCheckBox::toggled,
        [=](bool on) { canvas->solid = on; });

    auto custom = new QToolButton;
    custom->setText("Color");
    auto use = [=](QColor c) {
        if (!c.isValid()) return;
        canvas->ink = c;
        custom->setStyleSheet("border-bottom: 5px solid " + c.name());
    };
    QObject::connect(custom, &QToolButton::clicked, [=] {
        use(QColorDialog::getColor(canvas->ink, studio));
    });
    use(canvas->ink);
    strip->addWidget(custom);

    for (QString color : {"#152340","#2954dc","#00a897","#ffcb47",
                          "#fe6953","#c944a4","#8852df","#ffffff"}) {
        auto chip = new QToolButton;
        chip->setFixedSize(24, 24);
        chip->setToolTip(color);
        chip->setStyleSheet("border-radius:12px; background:" + color);
        strip->addWidget(chip);
        QObject::connect(chip, &QToolButton::clicked,
            [=] { use(QColor(color)); });
    }
    strip->addStretch();
    strip->addWidget(status);

    auto command = [=](QString name, QKeySequence key, auto fn) {
        auto a = actions->addAction(name, fn);
        a->setShortcut(key);
        a->setShortcutContext(Qt::WidgetWithChildrenShortcut);
        studio->addAction(a);
        canvas->addAction(a);
    };
    command("Undo", QKeySequence::Undo, [=] { canvas->step(true); });
    command("Redo", QKeySequence::Redo, [=] { canvas->step(false); });
    command("Clear", QKeySequence(), [=] {
        canvas->remember();
        canvas->page.fill(Qt::white);
        canvas->save();
    });

    command("Open", QKeySequence::Open, [=] {
        auto f = QFileDialog::getOpenFileName(studio, "Open picture",
            home, "Images (*.jpg *.jpeg *.png)");
        if (f.isEmpty()) return;
        QImage img(f);
        if (img.isNull()) {
            status->setText("Open failed");
            return;
        }
        canvas->remember();
        auto &page = canvas->page;
        page.fill(Qt::white);
        img = img.scaled(page.size(), Qt::KeepAspectRatio,
                         Qt::SmoothTransformation);
        QPainter p(&page);
        p.drawImage(page.rect().center()-img.rect().center(), img);
        p.end();
        canvas->save();
    });
    command("Save", QKeySequence::Save, [=] { canvas->save(); });
    command("Export PNG", QKeySequence::SaveAs, [=] {
        auto f = QFileDialog::getSaveFileName(studio, "Export picture",
            "Sketch.png", "PNG image (*.png)");
        if (f.isEmpty()) return;
        QSaveFile out(f);
        bool ok = out.open(QIODevice::WriteOnly)
            && canvas->page.save(&out, "PNG") && out.commit();
        status->setText(ok ? "Exported" : "Export failed");
    });
    canvas->setContextMenuPolicy(Qt::ActionsContextMenu);
    auto paintWin = pin("Paint", studio, {155, 35});
    paintWin->resize(865, 565);
    paintWin->hide();
    studio->setMinimumWidth(720);
    studio->setFocusProxy(tools);
    actions->setEnabled(canvas->isEnabled());

    for (auto button : desk.findChildren<QPushButton*>()) {
        QIcon icon(art + button->text() + ".png");
        button->setIcon(icon);
        button->setIconSize({34, 34});
        for (auto a : menu->actions())
            if (a->text() == button->text()) a->setIcon(icon);
    }
    for (auto win : area->subWindowList()) {
        auto shadow = new QGraphicsDropShadowEffect;
        shadow->setBlurRadius(33);
        shadow->setOffset(0, 8);
        shadow->setColor(QColor(4, 6, 32, 132));
        win->setGraphicsEffect(shadow);
    }

    app.setStyleSheet(app.styleSheet() + R"(
        QPushButton {
            border: 1px solid #354060; border-radius: 12px;
            padding: 6px 15px; font-size: 16px;
            background: qlineargradient(x1:0,y1:0,x2:0,y2:1,
                stop:0 #293656, stop:1 #141e38);
        }
        QPushButton:hover { border-color: #93caff; background: #384b77; }
        QPushButton:pressed { background: #172044; }
        QMenu { border: 1px solid #58649c; }
        QComboBox { padding: 9px; font-size: 17px; }
        QTreeView, QHeaderView { font-size: 15px; }
    )");

    auto paintAction = menu->actions().last();
    auto orbitAction = menu->actions().at(7);
    auto settings = menu->actions().at(3);
    auto finder = menu->actions().at(2);
    menu->insertAction(finder, paintAction);
    menu->insertAction(finder, orbitAction);
    menu->insertAction(finder, settings);
    menu->insertSeparator(finder);
    for (auto action : menu->actions()) {
        if (action->text() == "Notes")
            action->setShortcut(QKeySequence("Ctrl+1"));
    }
    paintAction->setShortcut(QKeySequence("Ctrl+2"));
    desk.addAction(paintAction);
    desk.addAction(menu->actions().first());

    auto right = new QMenu(&desk);
    right->addAction(paintAction);
    right->addAction(menu->actions().first());
    right->addAction(orbitAction);
    right->addAction(settings);
    right->addSeparator();
    right->addAction("Tile windows", area, &QMdiArea::tileSubWindows);
    right->addAction("Cascade", area, &QMdiArea::cascadeSubWindows);
    right->addAction("Show desktop", [=] {
        for (auto w : area->subWindowList()) w->hide();
    });
    auto target = area->viewport();
    area->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(area, &QWidget::customContextMenuRequested,
        [=](QPoint p) { right->popup(target->mapToGlobal(p)); });

    auto fileMenu = new QMenu(files);
    fileMenu->addAction("Open painting", paintAction, &QAction::trigger);
    fileMenu->addAction("Open note", menu->actions().first(),
                        &QAction::trigger);
    fileMenu->addAction(finder);
    files->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(files, &QWidget::customContextMenuRequested,
        [=](QPoint p) {
            fileMenu->popup(files->viewport()->mapToGlobal(p));
        });
    QObject::connect(files, &QTreeView::doubleClicked,
        [=](QModelIndex i) {
            if (model->filePath(i) == canvas->path) paintAction->trigger();
        });

    bar->setSpacing(8);
    for (auto key : desk.findChildren<QPushButton*>()) {
        if (key->text() == "Orbit") bar->insertWidget(4, key);
        if (key->text() == "Paint") bar->insertWidget(2, key);
    }
    studio->setStyleSheet(R"(
        QWidget { color: #17213d; background: #f5f7fc; }
        QToolButton { font-size: 15px; padding: 6px; border-radius: 6px; }
        QToolButton:hover { background: #dce5ff; }
        QToolButton:pressed { background: #b6caff; }
        QComboBox, QSpinBox {
            background: white; border: 1px solid #cbd4eb;
            padding: 5px 10px; border-radius: 7px;
        }
        QLabel { color: #315886; padding: 4px; font-size: 13px; }
    )");

    for (auto w : area->subWindowList()) {
        auto key = w->windowTitle().section(' ', 0, 0);
        w->setWindowIcon(QIcon(art + key + ".png"));
    }
    app.setStyle(new Chrome);
    app.setStyleSheet(app.styleSheet() + R"(
        QMenu { padding: 6px; }
        QMenu::item { padding: 8px 26px; border-radius: 6px; }
        QMenu::separator { height: 1px; background: #394665; margin: 4px; }
        QPlainTextEdit, QTreeView {
            color: #17213d; background: #fbfcff; border: 0;
            selection-background-color: #305de8;
        }
    )");

    desk.show();
    return app.exec();
}

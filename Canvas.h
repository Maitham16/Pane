#pragma once
#include <QtWidgets>

class Canvas : public QWidget {
public:
    QImage page{1200, 750, QImage::Format_RGB32};
    QString tool = "Brush", path;
    QColor ink{"#2954dc"};
    int widthPx = 12;
    bool solid = false;
    QVector<QImage> past, future;
    QPoint start, last;
    bool drawing = false;
    QLabel *status;

    QRect paper() const {
        auto fit = page.size().scaled(this->size(), Qt::KeepAspectRatio);
        return QStyle::alignedRect(Qt::LeftToRight, Qt::AlignCenter,
                                   fit, rect());
    }

    QPoint pixel(QMouseEvent *e) {
        auto box = paper();
        auto p = e->pos() - box.topLeft();
        int x = p.x() * page.width() / qMax(1, box.width());
        int y = p.y() * page.height() / qMax(1, box.height());
        return {qBound(0, x, page.width()-1), qBound(0, y, page.height()-1)};
    }

    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.fillRect(rect(), QColor("#e0e5f1"));
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        p.drawImage(paper(), page);
    }

    void save() {
        QSaveFile file(path);
        bool ok = file.open(QIODevice::WriteOnly)
            && page.save(&file, "PNG") && file.commit();
        status->setText(ok ? "Saved" : "Save failed");
        update();
    }

    void remember() {
        if (past.size() == 24) past.removeFirst();
        past << page;
        future.clear();
    }
    void step(bool undo) {
        auto &from = undo ? past : future;
        auto &to = undo ? future : past;
        if (drawing || from.isEmpty()) return;
        to << page;
        page = from.takeLast();
        save();
    }

    void fill(QPoint at) {
        auto old = page.pixel(at);
        if (old == ink.rgb()) return;
        QVector<QPoint> todo{at};
        while (!todo.isEmpty()) {
            auto v = todo.takeLast();
            if (!page.rect().contains(v) || page.pixel(v) != old) continue;
            page.setPixel(v, ink.rgb());
            todo << v + QPoint(1,0) << v - QPoint(1,0)
                 << v + QPoint(0,1) << v - QPoint(0,1);
        }
    }

    void stroke(QPoint at) {
        bool erase = tool == "Eraser";
        bool free = erase || tool == "Brush";
        if (!free) page = past.last();
        QPainter p(&page);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(erase ? QColor(Qt::white) : ink, widthPx,
                      Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        if (solid && !free) p.setBrush(ink);
        QRect box = QRect(start, at).normalized();
        if (tool == "Oval") p.drawEllipse(box);
        else if (tool == "Box") p.drawRect(box);
        else if (free && last == at) p.drawPoint(at);
        else p.drawLine(free ? last : start, at);
        last = at;
        update();
    }

    void mousePressEvent(QMouseEvent *e) override {
        if (e->button() != Qt::LeftButton || !paper().contains(e->pos()))
            return;
        start = last = pixel(e);
        remember();
        if (tool == "Fill") {
            fill(start);
            save();
        } else {
            drawing = true;
            stroke(start);
        }
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        if (drawing) stroke(pixel(e));
    }
    void mouseReleaseEvent(QMouseEvent *e) override {
        if (!drawing || e->button() != Qt::LeftButton) return;
        stroke(pixel(e));
        drawing = false;
        save();
    }
};

#include "IconFactory.h"

#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

namespace IconFactory {

static QPixmap draw(Icon icon, const QColor& color, int size)
{
    const qreal dpr = 2.0;
    QPixmap pm(static_cast<int>(size * dpr), static_cast<int>(size * dpr));
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(size / 24.0, size / 24.0);
    p.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);

    switch (icon) {
    case Icon::Dashboard:
        p.drawRoundedRect(QRectF(3, 3, 8, 8), 2, 2);
        p.drawRoundedRect(QRectF(13, 3, 8, 5), 2, 2);
        p.drawRoundedRect(QRectF(13, 10, 8, 11), 2, 2);
        p.drawRoundedRect(QRectF(3, 13, 8, 8), 2, 2);
        break;
    case Icon::Database:
        p.drawEllipse(QRectF(4, 3, 16, 6));
        p.drawLine(QPointF(4, 6), QPointF(4, 18));
        p.drawLine(QPointF(20, 6), QPointF(20, 18));
        p.drawArc(QRectF(4, 9, 16, 6), 180 * 16, 180 * 16);
        p.drawArc(QRectF(4, 15, 16, 6), 180 * 16, 180 * 16);
        break;
    case Icon::Pulse: {
        QPolygonF pl;
        pl << QPointF(2, 12) << QPointF(7, 12) << QPointF(10, 5) << QPointF(14, 19) << QPointF(17, 12) << QPointF(22, 12);
        p.drawPolyline(pl);
        break;
    }
    case Icon::Table:
        p.drawRoundedRect(QRectF(3, 4, 18, 16), 2, 2);
        p.drawLine(QPointF(3, 10), QPointF(21, 10));
        p.drawLine(QPointF(3, 15), QPointF(21, 15));
        p.drawLine(QPointF(10, 4), QPointF(10, 20));
        break;
    case Icon::Alert: {
        QPolygonF tri;
        tri << QPointF(12, 3) << QPointF(22, 20) << QPointF(2, 20);
        p.drawPolygon(tri);
        p.drawLine(QPointF(12, 9), QPointF(12, 14));
        p.drawPoint(QPointF(12, 17));
        break;
    }
    case Icon::Chart:
        p.drawRoundedRect(QRectF(4, 12, 4, 8), 1, 1);
        p.drawRoundedRect(QRectF(10, 5, 4, 15), 1, 1);
        p.drawRoundedRect(QRectF(16, 9, 4, 11), 1, 1);
        break;
    case Icon::Gear:
        p.drawEllipse(QPointF(12, 12), 3, 3);
        p.drawEllipse(QPointF(12, 12), 7, 7);
        for (int k = 0; k < 8; ++k) {
            p.save();
            p.translate(12, 12);
            p.rotate(k * 45.0);
            p.drawLine(QPointF(0, -7.5), QPointF(0, -10));
            p.restore();
        }
        break;
    case Icon::Info:
        p.drawEllipse(QPointF(12, 12), 9, 9);
        p.drawLine(QPointF(12, 11), QPointF(12, 17));
        p.drawPoint(QPointF(12, 7.5));
        break;
    case Icon::Shield: {
        QPainterPath path;
        path.moveTo(12, 2);
        path.lineTo(20, 5);
        path.lineTo(20, 12);
        path.cubicTo(20, 17, 16, 20, 12, 22);
        path.cubicTo(8, 20, 4, 17, 4, 12);
        path.lineTo(4, 5);
        path.closeSubpath();
        p.drawPath(path);
        QPolygonF check;
        check << QPointF(8, 12) << QPointF(11, 15) << QPointF(16, 9);
        p.drawPolyline(check);
        break;
    }
    case Icon::Folder: {
        QPainterPath path;
        path.moveTo(3, 7);
        path.lineTo(3, 19);
        path.lineTo(21, 19);
        path.lineTo(21, 9);
        path.lineTo(11, 9);
        path.lineTo(9, 6);
        path.lineTo(4, 6);
        path.closeSubpath();
        p.drawPath(path);
        break;
    }
    case Icon::Play: {
        p.setBrush(color);
        QPolygonF tri;
        tri << QPointF(7, 4) << QPointF(19, 12) << QPointF(7, 20);
        p.drawPolygon(tri);
        break;
    }
    case Icon::Pause:
        p.setBrush(color);
        p.drawRoundedRect(QRectF(6, 4, 4, 16), 1, 1);
        p.drawRoundedRect(QRectF(14, 4, 4, 16), 1, 1);
        break;
    case Icon::Stop:
        p.setBrush(color);
        p.drawRoundedRect(QRectF(5, 5, 14, 14), 2, 2);
        break;
    case Icon::Refresh: {
        p.drawArc(QRectF(5, 5, 14, 14), 40 * 16, 280 * 16);
        QPolygonF head;
        head << QPointF(13.5, 7.5) << QPointF(17.4, 7.5) << QPointF(17.4, 3.5);
        p.drawPolyline(head);
        break;
    }
    case Icon::Download: {
        p.drawLine(QPointF(12, 4), QPointF(12, 15));
        QPolygonF head;
        head << QPointF(7, 11) << QPointF(12, 16) << QPointF(17, 11);
        p.drawPolyline(head);
        p.drawLine(QPointF(5, 20), QPointF(19, 20));
        break;
    }
    case Icon::Check: {
        QPolygonF check;
        check << QPointF(5, 12.5) << QPointF(10, 17.5) << QPointF(19, 7);
        p.drawPolyline(check);
        break;
    }
    case Icon::Flask: {
        QPainterPath path;
        path.moveTo(9, 3);
        path.lineTo(9, 10);
        path.lineTo(4, 19);
        path.lineTo(20, 19);
        path.lineTo(15, 10);
        path.lineTo(15, 3);
        p.drawPath(path);
        p.drawLine(QPointF(8, 3), QPointF(16, 3));
        break;
    }
    }
    return pm;
}

QIcon make(Icon icon, const QColor& color, int size)
{
    return QIcon(draw(icon, color, size));
}

QIcon makeToggle(Icon icon, const QColor& off, const QColor& on, int size)
{
    QIcon ic;
    ic.addPixmap(draw(icon, off, size), QIcon::Normal, QIcon::Off);
    ic.addPixmap(draw(icon, on, size), QIcon::Normal, QIcon::On);
    return ic;
}

} // namespace IconFactory

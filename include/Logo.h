// CYBERGUARD brand mark: a modern shield with a connected security core.
#pragma once

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

namespace Logo {
inline QPixmap pixmap(int size)
{
    QPixmap px(size, size);
    px.fill(Qt::transparent);

    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    p.scale(size / 128.0, size / 128.0);

    QPainterPath shield;
    shield.moveTo(64, 5);
    shield.cubicTo(83, 14, 101, 18, 116, 22);
    shield.lineTo(113, 69);
    shield.cubicTo(111, 91, 91, 109, 64, 122);
    shield.cubicTo(37, 109, 17, 91, 15, 69);
    shield.lineTo(12, 22);
    shield.cubicTo(27, 18, 45, 14, 64, 5);
    shield.closeSubpath();

    QLinearGradient body(18, 10, 110, 118);
    body.setColorAt(0.0, QColor("#163D68"));
    body.setColorAt(0.55, QColor("#102B4A"));
    body.setColorAt(1.0, QColor("#081A30"));
    p.fillPath(shield, body);
    p.setPen(QPen(QColor("#38D9F5"), 3.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(shield);

    QPainterPath inner;
    inner.moveTo(64, 27);
    inner.cubicTo(77, 33, 88, 36, 97, 39);
    inner.lineTo(95, 67);
    inner.cubicTo(93, 82, 80, 94, 64, 103);
    inner.cubicTo(48, 94, 35, 82, 33, 67);
    inner.lineTo(31, 39);
    inner.cubicTo(40, 36, 51, 33, 64, 27);
    inner.closeSubpath();
    p.setPen(QPen(QColor("#3A719B"), 1.4));
    p.drawPath(inner);

    // Connected nodes form a stylized C/G security network.
    p.setPen(QPen(QColor("#8BEAFF"), 4.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawLine(QPointF(64, 43), QPointF(43, 58));
    p.drawLine(QPointF(64, 43), QPointF(85, 58));
    p.drawLine(QPointF(43, 58), QPointF(48, 80));
    p.drawLine(QPointF(85, 58), QPointF(80, 80));
    p.drawLine(QPointF(48, 80), QPointF(80, 80));

    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#E7FBFF"));
    for (const QPointF& point : { QPointF(64, 43), QPointF(43, 58), QPointF(85, 58),
                                  QPointF(48, 80), QPointF(80, 80) })
        p.drawEllipse(point, 5.2, 5.2);

    p.setBrush(QColor("#22D3EE"));
    p.drawEllipse(QPointF(64, 43), 2.4, 2.4);
    return px;
}
}

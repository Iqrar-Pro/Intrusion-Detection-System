
#pragma once

#include <QPixmap>
#include <QPainter>
#include <QRect>

namespace Logo {

inline QPixmap pixmap(int size)
{
    QPixmap source(":/branding/cyberguard_splash.webp");

    if (source.isNull())
        return QPixmap();

    // Crop the central CyberGuard shield from the splash artwork.
    const QRect crop(610, 150, 450, 350);

    QPixmap shield = source.copy(crop);

    QPixmap result(size, size);
    result.fill(Qt::transparent);

    QPainter painter(&result);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);

    QPixmap scaled = shield.scaled(
        size,
        size,
        Qt::KeepAspectRatio,
        Qt::SmoothTransformation
    );

    const int x = (size - scaled.width()) / 2;
    const int y = (size - scaled.height()) / 2;

    painter.drawPixmap(x, y, scaled);

    return result;
}

}

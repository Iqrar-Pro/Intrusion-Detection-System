// IconFactory.h - draws all icons with QPainter (no image files needed).
#pragma once
#include <QColor>
#include <QIcon>

namespace IconFactory {

enum class Icon { Shield, Dashboard, Database, Pulse, Table, Alert, Chart, Gear, Info,
                  Folder, Play, Pause, Stop, Refresh, Download, Check, Flask };

QIcon make(Icon icon, const QColor& color, int size = 22);
// Icon that changes color when a checkable button is checked
QIcon makeToggle(Icon icon, const QColor& off, const QColor& on, int size = 22);

}

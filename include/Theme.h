// Theme.h - colors, global stylesheet (QSS) and small widget factory helpers.
#pragma once
#include "Alert.h"
#include <QColor>
#include <QIcon>
#include <QString>

class QFrame;
class QLabel;
class QPushButton;
class QWidget;

namespace Theme {

const QColor Background(11, 18, 32);      // #0B1220
const QColor SidebarBg(17, 28, 46);       // #111C2E
const QColor Card(23, 36, 56);            // #172438
const QColor Border(34, 52, 80);
inline QColor Accent(34, 211, 238);        // #22D3EE
const QColor Teal(20, 184, 166);          // #14B8A6
const QColor TextPrimary(229, 237, 247);
const QColor TextMuted(143, 163, 191);
const QColor Warning(245, 158, 11);
const QColor Danger(239, 68, 68);
const QColor Success(34, 197, 94);

QString styleSheet(bool compact = false);
QColor levelColor(AlertLevel level);
QPushButton* makeButton(const QString& text, const QIcon& icon, const QString& variant, QWidget* parent = nullptr);
QFrame* makeCard(QWidget* parent = nullptr);
QLabel* makeSectionTitle(const QString& text, QWidget* parent = nullptr);
QLabel* makeMutedLabel(const QString& text, QWidget* parent = nullptr);

} // namespace Theme

#include "Theme.h"

#include <QFrame>
#include <QLabel>
#include <QPushButton>

namespace Theme {

QColor levelColor(AlertLevel level)
{
    switch (level) {
    case AlertLevel::Critical: return Danger;
    case AlertLevel::High: return QColor(249, 115, 22);
    case AlertLevel::Medium: return Warning;
    default: return QColor(96, 165, 250);
    }
}

QPushButton* makeButton(const QString& text, const QIcon& icon, const QString& variant, QWidget* parent)
{
    auto* b = new QPushButton(text, parent);
    if (!icon.isNull()) { b->setIcon(icon); b->setIconSize(QSize(18, 18)); }
    b->setProperty("variant", variant);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

QFrame* makeCard(QWidget* parent)
{
    auto* f = new QFrame(parent);
    f->setObjectName("Card");
    return f;
}

QLabel* makeSectionTitle(const QString& text, QWidget* parent)
{
    auto* l = new QLabel(text, parent);
    l->setObjectName("SectionTitle");
    return l;
}

QLabel* makeMutedLabel(const QString& text, QWidget* parent)
{
    auto* l = new QLabel(text, parent);
    l->setObjectName("Muted");
    l->setWordWrap(true);
    return l;
}

QString styleSheet(bool compact)
{
    QString qss = QString::fromUtf8(R"QSS(
QWidget { color:#E5EDF7; font-family:"Segoe UI","Inter","Roboto","Helvetica Neue",sans-serif; font-size:10pt; }
QMainWindow, QStackedWidget, QScrollArea, QDialog { background:#0B1220; }
QScrollArea > QWidget > QWidget { background:transparent; }
QLabel { background:transparent; }
QLabel#Muted { color:#8FA3BF; }
QLabel#SectionTitle { font-size:12pt; font-weight:600; color:#FFFFFF; }
QLabel#PageTitle { font-size:17pt; font-weight:700; color:#FFFFFF; }
QLabel#BrandTitle { font-size:13pt; font-weight:700; color:#FFFFFF; }
QFrame#Sidebar { background:#111C2E; border-right:1px solid #1C2B44; }
QFrame#TopBar { background:#0F192B; border-bottom:1px solid #1C2B44; }
QFrame#Card { background:#172438; border:1px solid #223450; border-radius:12px; }
QFrame#Divider { background:#223450; max-height:1px; border:none; }

QPushButton { background:#1E3350; border:1px solid #2B4467; border-radius:8px; padding:8px 16px; color:#E5EDF7; font-weight:600; }
QPushButton:hover { background:#27456B; border-color:#22D3EE; }
QPushButton:pressed { background:#1A2F4B; }
QPushButton:disabled { background:#121C2D; color:#5B6C86; border-color:#1C2B44; }
QPushButton[variant="primary"] { background:#0EA5C6; border:1px solid #22D3EE; color:#041018; }
QPushButton[variant="primary"]:hover { background:#22D3EE; }
QPushButton[variant="primary"]:disabled { background:#124452; color:#5B7C86; border-color:#1C4A58; }
QPushButton[variant="success"] { background:#15803D; border:1px solid #22C55E; color:#FFFFFF; }
QPushButton[variant="success"]:hover { background:#16A34A; }
QPushButton[variant="danger"] { background:#7F1D1D; border:1px solid #EF4444; color:#FFFFFF; }
QPushButton[variant="danger"]:hover { background:#B91C1C; }
QPushButton[variant="warning"] { background:#92400E; border:1px solid #F59E0B; color:#FFFFFF; }
QPushButton[variant="warning"]:hover { background:#B45309; }
QPushButton[variant="success"]:disabled, QPushButton[variant="danger"]:disabled, QPushButton[variant="warning"]:disabled { background:#121C2D; color:#5B6C86; border-color:#1C2B44; }

QPushButton#NavButton { text-align:left; padding:11px 14px; margin:2px 12px; border:none; border-radius:10px; color:#A9BAD3; background:transparent; font-size:10.5pt; font-weight:500; }
QPushButton#NavButton:hover { background:#18283F; color:#FFFFFF; }
QPushButton#NavButton:checked { background:#12364A; color:#22D3EE; font-weight:700; }

QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox { background:#0F192B; border:1px solid #2B4467; border-radius:8px; padding:6px 10px; min-height:22px; selection-background-color:#0E7490; }
QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus { border-color:#22D3EE; }
QLineEdit:disabled, QComboBox:disabled { color:#5B6C86; }
QComboBox::drop-down { subcontrol-origin:padding; subcontrol-position:center right; width:26px; border:none; }
QSpinBox::up-button, QSpinBox::down-button, QDoubleSpinBox::up-button, QDoubleSpinBox::down-button { width:20px; border:none; background:transparent; }
QComboBox QAbstractItemView { background:#172438; border:1px solid #2B4467; selection-background-color:#0E4F63; outline:none; }

QCheckBox { spacing:8px; background:transparent; }
QCheckBox::indicator, QListView::indicator { width:16px; height:16px; border-radius:4px; border:1px solid #2B4467; background:#0F192B; }
QCheckBox::indicator:checked, QListView::indicator:checked { background:#22D3EE; border-color:#22D3EE; }

QTableView, QTableWidget { background:#172438; alternate-background-color:#1B2B43; border:1px solid #223450; border-radius:8px; gridline-color:transparent; selection-background-color:#0E4F63; selection-color:#FFFFFF; outline:none; }
QTableView::item, QTableWidget::item { padding:5px 8px; border:none; }
QHeaderView::section { background:#12203A; color:#9FB4D0; padding:8px 10px; border:none; border-bottom:1px solid #223450; font-weight:600; }
QTableCornerButton::section { background:#12203A; border:none; }

QListWidget { background:#0F192B; border:1px solid #223450; border-radius:8px; outline:none; }
QListWidget::item { padding:4px 6px; }
QListWidget::item:selected { background:#0E4F63; }
QPlainTextEdit { background:#0F192B; border:1px solid #223450; border-radius:8px; font-family:Consolas,"Courier New",monospace; font-size:9pt; padding:6px; }

QProgressBar { background:#0F192B; border:1px solid #223450; border-radius:8px; min-height:16px; max-height:16px; text-align:center; color:#FFFFFF; font-size:8.5pt; }
QProgressBar::chunk { background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #14B8A6,stop:1 #22D3EE); border-radius:7px; }

QTabWidget::pane { border:1px solid #223450; border-radius:8px; top:-1px; background:transparent; }
QTabBar::tab { padding:9px 20px; background:#111C2E; color:#8FA3BF; border-top-left-radius:8px; border-top-right-radius:8px; margin-right:3px; font-weight:600; }
QTabBar::tab:selected { background:#172438; color:#22D3EE; }
QTabBar::tab:hover { color:#FFFFFF; }

QGroupBox { border:1px solid #223450; border-radius:10px; margin-top:18px; padding:16px 12px 12px 12px; font-weight:600; background:#172438; }
QGroupBox::title { subcontrol-origin:margin; left:14px; padding:0 6px; color:#22D3EE; }

QScrollBar:vertical { background:transparent; width:10px; margin:2px; }
QScrollBar::handle:vertical { background:#2B4467; border-radius:4px; min-height:30px; }
QScrollBar::handle:vertical:hover { background:#22D3EE; }
QScrollBar:horizontal { background:transparent; height:10px; margin:2px; }
QScrollBar::handle:horizontal { background:#2B4467; border-radius:4px; min-width:30px; }
QScrollBar::handle:horizontal:hover { background:#22D3EE; }
QScrollBar::add-line, QScrollBar::sub-line { width:0; height:0; }
QScrollBar::add-page, QScrollBar::sub-page { background:transparent; }

QToolTip { background:#172438; color:#E5EDF7; border:1px solid #22D3EE; padding:4px 6px; }
QMessageBox { background:#0B1220; }
)QSS");
    qss.replace("#22D3EE", Accent.name(), Qt::CaseInsensitive);
    if (compact)
        qss += "QWidget{font-size:9pt;} QPushButton{padding:5px 10px;} QPushButton#NavButton{padding:7px 12px;margin:1px 10px;}";
    return qss;
}

} // namespace Theme

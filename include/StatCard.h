// StatCard.h - a small dashboard card: title, big value and a subtitle.
#pragma once
#include "Theme.h"
#include <QColor>
#include <QFrame>
#include <QLabel>
#include <QVBoxLayout>

class StatCard : public QFrame {
public:
    StatCard(const QString& title, const QColor& accent, QWidget* parent = nullptr)
        : QFrame(parent)
    {
        setObjectName("StatCard");
        setStyleSheet(QString("QFrame#StatCard{background:#172438;border:1px solid #223450;"
                              "border-left:4px solid %1;border-radius:12px;}").arg(accent.name()));
        auto* lay = new QVBoxLayout(this);
        lay->setContentsMargins(16, 12, 16, 12);
        lay->setSpacing(2);
        titleLabel_ = new QLabel(title.toUpper(), this);
        titleLabel_->setStyleSheet("color:#8FA3BF;font-size:8pt;font-weight:600;letter-spacing:1px;");
        valueLabel_ = new QLabel("0", this);
        valueLabel_->setStyleSheet(QString("color:%1;font-size:22pt;font-weight:700;").arg(accent.name()));
        subLabel_ = new QLabel(QString(), this);
        subLabel_->setStyleSheet("color:#8FA3BF;font-size:8.5pt;");
        lay->addWidget(titleLabel_);
        lay->addWidget(valueLabel_);
        lay->addWidget(subLabel_);
        setMinimumHeight(104);
    }
    void setValue(const QString& v) { valueLabel_->setText(v); }
    void setSubtitle(const QString& s) { subLabel_->setText(s); }

private:
    QLabel* titleLabel_;
    QLabel* valueLabel_;
    QLabel* subLabel_;
};

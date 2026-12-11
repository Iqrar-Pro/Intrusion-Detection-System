#include "SettingsPage.h"
#include "IconFactory.h"
#include "Theme.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <cmath>

SettingsPage::SettingsPage(DetectionEngine* engine, QWidget* parent) : QWidget(parent), engine_(engine)
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    auto* cols = new QHBoxLayout;
    cols->setSpacing(14);

    // ---- Hoeffding tree
    auto* treeBox = new QGroupBox("Hoeffding Tree parameters");
    auto* tf = new QFormLayout(treeBox);
    tf->setVerticalSpacing(12);
    deltaCombo_ = new QComboBox;
    for (double d : { 1e-3, 1e-5, 1e-7, 1e-9 }) deltaCombo_->addItem(QString::number(d, 'e', 0), d);
    tauSpin_ = new QDoubleSpinBox;
    tauSpin_->setRange(0.001, 0.5);
    tauSpin_->setDecimals(3);
    tauSpin_->setSingleStep(0.01);
    graceSpin_ = new QSpinBox;
    graceSpin_->setRange(20, 5000);
    graceSpin_->setSingleStep(20);
    depthSpin_ = new QSpinBox;
    depthSpin_->setRange(2, 40);
    tf->addRow("Confidence delta (smaller = safer splits):", deltaCombo_);
    tf->addRow("Tie threshold tau:", tauSpin_);
    tf->addRow("Grace period (records between split checks):", graceSpin_);
    tf->addRow("Maximum tree depth:", depthSpin_);
    tf->addRow(Theme::makeMutedLabel("Tree parameters take effect the next time you press Start."));
    cols->addWidget(treeBox, 1);

    // ---- detection
    auto* detBox = new QGroupBox("Detection and alerts");
    auto* df = new QFormLayout(detBox);
    df->setVerticalSpacing(12);
    thresholdSpin_ = new QDoubleSpinBox;
    thresholdSpin_->setRange(0.05, 0.99);
    thresholdSpin_->setDecimals(2);
    thresholdSpin_->setSingleStep(0.05);
    learnCheck_ = new QCheckBox("Learn online from labeled records");
    criticalSpin_ = new QDoubleSpinBox;
    highSpin_ = new QDoubleSpinBox;
    mediumSpin_ = new QDoubleSpinBox;
    for (auto* s : { criticalSpin_, highSpin_, mediumSpin_ }) { s->setRange(1, 100); s->setDecimals(0); }
    df->addRow("Suspicious if probability >=", thresholdSpin_);
    df->addRow(learnCheck_);
    df->addRow("Critical priority: risk score >=", criticalSpin_);
    df->addRow("High priority: risk score >=", highSpin_);
    df->addRow("Medium priority: risk score >=", mediumSpin_);
    df->addRow(Theme::makeMutedLabel("Risk score = estimated probability of 'suspicious' x 100, taken from the tree leaf. "
                                     "Alerts below the Medium level are 'Low'."));
    cols->addWidget(detBox, 1);
    root->addLayout(cols);

    auto* row = new QHBoxLayout;
    auto* applyBtn = Theme::makeButton("Apply settings", IconFactory::make(IconFactory::Icon::Check, QColor("#041018")), "primary");
    auto* defBtn = Theme::makeButton("Restore defaults", IconFactory::make(IconFactory::Icon::Refresh, Theme::TextPrimary), "");
    status_ = Theme::makeMutedLabel("");
    row->addWidget(applyBtn);
    row->addWidget(defBtn);
    row->addWidget(status_, 1);
    root->addLayout(row);
    root->addStretch();

    connect(applyBtn, &QPushButton::clicked, this, &SettingsPage::apply);
    connect(defBtn, &QPushButton::clicked, this, &SettingsPage::restoreDefaults);
    load(engine_->settings());
}

void SettingsPage::showEvent(QShowEvent*) { load(engine_->settings()); }

void SettingsPage::load(const EngineSettings& s)
{
    int best = 0;
    for (int i = 0; i < deltaCombo_->count(); ++i)
        if (std::abs(std::log10(deltaCombo_->itemData(i).toDouble()) - std::log10(s.tree.delta)) < 0.01) best = i;
    deltaCombo_->setCurrentIndex(best);
    tauSpin_->setValue(s.tree.tau);
    graceSpin_->setValue(s.tree.gracePeriod);
    depthSpin_->setValue(s.tree.maxDepth);
    thresholdSpin_->setValue(s.threshold);
    learnCheck_->setChecked(s.onlineLearning);
    criticalSpin_->setValue(s.criticalScore);
    highSpin_->setValue(s.highScore);
    mediumSpin_->setValue(s.mediumScore);
}

void SettingsPage::apply()
{
    if (!(criticalSpin_->value() > highSpin_->value() && highSpin_->value() > mediumSpin_->value())) {
        status_->setText("<span style='color:#EF4444'>Priority levels must satisfy Critical > High > Medium.</span>");
        status_->setTextFormat(Qt::RichText);
        return;
    }
    EngineSettings s = engine_->settings();
    s.tree.delta = deltaCombo_->currentData().toDouble();
    s.tree.tau = tauSpin_->value();
    s.tree.gracePeriod = graceSpin_->value();
    s.tree.maxDepth = depthSpin_->value();
    s.threshold = thresholdSpin_->value();
    s.onlineLearning = learnCheck_->isChecked();
    s.criticalScore = criticalSpin_->value();
    s.highScore = highSpin_->value();
    s.mediumScore = mediumSpin_->value();
    engine_->setSettings(s);
    status_->setTextFormat(Qt::RichText);
    status_->setText("<span style='color:#22C55E'>Settings applied.</span>");
}

void SettingsPage::restoreDefaults()
{
    EngineSettings d;
    d.ratePerSecond = engine_->settings().ratePerSecond;
    load(d);
    apply();
}

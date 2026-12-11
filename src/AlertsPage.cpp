#include "AlertsPage.h"
#include "AlertTableHelper.h"
#include "IconFactory.h"
#include "RecordDetailDialog.h"
#include "ResultsModel.h"
#include "StatCard.h"
#include "Theme.h"

#include <QComboBox>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QTableView>
#include <QTableWidget>
#include <QTabWidget>
#include <QTextStream>
#include <QTimer>
#include <QVBoxLayout>

AlertsPage::AlertsPage(DetectionEngine* engine, QWidget* parent) : QWidget(parent), engine_(engine)
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    auto* cards = new QHBoxLayout;
    cards->setSpacing(14);
    cardPending_ = new StatCard("Pending in Heap", Theme::Warning);
    cardReviewed_ = new StatCard("Reviewed", Theme::Success);
    cardCritical_ = new StatCard("Critical", Theme::Danger);
    cardHigh_ = new StatCard("High", QColor(249, 115, 22));
    for (StatCard* c : { cardPending_, cardReviewed_, cardCritical_, cardHigh_ }) cards->addWidget(c);
    root->addLayout(cards);

    auto* tabs = new QTabWidget;

    // ---------------- Tab 1: priority queue ----------------
    auto* queuePage = new QWidget;
    auto* ql = new QVBoxLayout(queuePage);
    ql->setContentsMargins(14, 14, 14, 14);
    ql->setSpacing(10);
    auto* top = new QHBoxLayout;
    top->addWidget(Theme::makeSectionTitle("Priority Queue - highest risk first"));
    top->addStretch();
    auto* reviewBtn = Theme::makeButton("Review highest-priority alert", IconFactory::make(IconFactory::Icon::Check, QColor("#041018")), "primary");
    top->addWidget(reviewBtn);
    ql->addLayout(top);
    ql->addWidget(Theme::makeMutedLabel("Implemented with std::priority_queue (a binary max-heap): inserting an alert costs O(log n), "
                                        "reading the top costs O(1) and removing it costs O(log n). 'Review' pops the root of the heap. "
                                        "The table shows the 200 alerts with the highest risk."));
    queueTable_ = new QTableWidget;
    AlertTableHelper::setupAlertTable(queueTable_);
    ql->addWidget(queueTable_, 1);
    tabs->addTab(queuePage, "Priority Queue");

    // ---------------- Tab 2: history ----------------
    auto* histPage = new QWidget;
    auto* hl = new QVBoxLayout(histPage);
    hl->setContentsMargins(14, 14, 14, 14);
    hl->setSpacing(10);
    auto* bar = new QHBoxLayout;
    bar->setSpacing(10);
    bar->addWidget(Theme::makeSectionTitle("Alert History"));
    bar->addStretch();
    search_ = new QLineEdit;
    search_->setPlaceholderText("Search alerts...");
    search_->setClearButtonEnabled(true);
    search_->setMinimumWidth(220);
    levelFilter_ = new QComboBox;
    levelFilter_->addItems({ "All priorities", "Critical", "High", "Medium", "Low" });
    auto* exportBtn = Theme::makeButton("Export CSV", IconFactory::make(IconFactory::Icon::Download, Theme::TextPrimary), "");
    bar->addWidget(search_);
    bar->addWidget(levelFilter_);
    bar->addWidget(exportBtn);
    hl->addLayout(bar);

    model_ = new AlertTableModel(engine_, this);
    proxy_ = new AlertFilterProxy(this);
    proxy_->setSourceModel(model_);
    historyView_ = new QTableView;
    historyView_->setModel(proxy_);
    historyView_->setAlternatingRowColors(true);
    historyView_->setSortingEnabled(true);
    historyView_->setSelectionBehavior(QAbstractItemView::SelectRows);
    historyView_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    historyView_->setShowGrid(false);
    historyView_->verticalHeader()->setVisible(false);
    historyView_->verticalHeader()->setDefaultSectionSize(32);
    historyView_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    hl->addWidget(historyView_, 1);
    historyCount_ = Theme::makeMutedLabel("");
    hl->addWidget(historyCount_);
    tabs->addTab(histPage, "Alert History");

    auto* wrap = Theme::makeCard();
    auto* wl = new QVBoxLayout(wrap);
    wl->setContentsMargins(8, 8, 8, 8);
    wl->addWidget(tabs);
    root->addWidget(wrap, 1);

    connect(reviewBtn, &QPushButton::clicked, this, &AlertsPage::reviewHighest);
    connect(exportBtn, &QPushButton::clicked, this, &AlertsPage::exportCsv);
    connect(search_, &QLineEdit::textChanged, this, &AlertsPage::onFilterChanged);
    connect(levelFilter_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &AlertsPage::onFilterChanged);
    connect(queueTable_, &QTableWidget::cellDoubleClicked, this, [this](int row, int) {
        if (auto* it = queueTable_->item(row, 0)) RecordDetail::show(this, *engine_, it->data(Qt::UserRole).toLongLong());
    });
    connect(historyView_, &QTableView::doubleClicked, this, [this](const QModelIndex& idx) {
        RecordDetail::show(this, *engine_, model_->alertAt(proxy_->mapToSource(idx).row()).recordIndex);
    });
    connect(engine_, &DetectionEngine::resultsReset, model_, &AlertTableModel::reset);

    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, &AlertsPage::refresh);
    timer_->start(900);
}

void AlertsPage::showEvent(QShowEvent*) { refresh(); }

void AlertsPage::onFilterChanged()
{
    proxy_->setLevel(levelFilter_->currentIndex() == 0 ? -1 : 4 - levelFilter_->currentIndex());
    proxy_->setSearchText(search_->text());
    refresh();
}

void AlertsPage::refresh()
{
    if (!isVisible()) return;
    const QLocale loc;
    const AlertManager& am = engine_->alerts();
    cardPending_->setValue(loc.toString(static_cast<qint64>(am.pendingCount())));
    cardPending_->setSubtitle("waiting for review");
    cardReviewed_->setValue(loc.toString(static_cast<qint64>(am.reviewedCount())));
    cardReviewed_->setSubtitle("removed from the heap");
    cardCritical_->setValue(loc.toString(static_cast<qint64>(am.countAtLevel(AlertLevel::Critical))));
    cardCritical_->setSubtitle(QString("risk >= %1").arg(engine_->settings().criticalScore, 0, 'f', 0));
    cardHigh_->setValue(loc.toString(static_cast<qint64>(am.countAtLevel(AlertLevel::High))));
    cardHigh_->setSubtitle(QString("risk >= %1").arg(engine_->settings().highScore, 0, 'f', 0));

    AlertTableHelper::fillAlerts(queueTable_, am.peekTop(200));
    model_->refresh();
    historyCount_->setText(QString("Showing %1 of %2 alerts").arg(loc.toString(proxy_->rowCount()), loc.toString(model_->rowCount())));
}

void AlertsPage::reviewHighest()
{
    Alert a;
    if (!engine_->alerts().reviewHighest(a)) {
        QMessageBox::information(this, "Priority queue", "The priority queue is empty. Run the detection first.");
        return;
    }
    refresh();
    RecordDetail::show(this, *engine_, a.recordIndex);
}

void AlertsPage::exportCsv()
{
    if (engine_->alerts().totalCount() == 0) {
        QMessageBox::information(this, "Export", "There are no alerts to export yet.");
        return;
    }
    const QString file = QFileDialog::getSaveFileName(this, "Export alert history", "alert_history.csv", "CSV files (*.csv)");
    if (file.isEmpty()) return;
    QFile f(file);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Export", "Cannot write the file: " + f.errorString());
        return;
    }
    QTextStream out(&f);
    out << "alert_id,record_number,risk_score,priority,ground_truth,status,raised_at\n";
    for (const Alert& a : engine_->alerts().history())
        out << a.id << ',' << (a.recordIndex + 1) << ',' << QString::number(a.riskScore, 'f', 2) << ','
            << AlertManager::levelName(a.level) << ",\"" << a.groundTruth << "\","
            << (a.reviewed ? "Reviewed" : "Pending") << ',' << a.raisedAt.toString(Qt::ISODate) << '\n';
    QMessageBox::information(this, "Export", "Alert history exported successfully.");
}


#include "AlertsPage.h"
#include "AlertTableHelper.h"
#include "IconFactory.h"
#include "RecordDetailDialog.h"
#include "Report.h"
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
#include <QShowEvent>
#include <QTableView>
#include <QTableWidget>
#include <QTabWidget>
#include <QTextStream>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>

AlertsPage::AlertsPage(DetectionEngine* engine, QWidget* parent)
    : QWidget(parent), engine_(engine)
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    // ---------------- STATISTICS CARDS ----------------

    auto* cards = new QHBoxLayout;
    cards->setSpacing(14);

    cardPending_ = new StatCard("Pending Records", Theme::Warning);
    cardAwaiting_ = new StatCard("Alerts Awaiting Review", Theme::Warning);
    cardReviewed_ = new StatCard("Reviewed Alerts", Theme::Success);
    cardCritical_ = new StatCard("Critical Alerts", Theme::Danger);
    cardHigh_ = new StatCard("High Alerts", QColor(249, 115, 22));

    for (StatCard* card : {
             cardPending_,
             cardAwaiting_,
             cardReviewed_,
             cardCritical_,
             cardHigh_
         }) {
        cards->addWidget(card);
    }

    root->addLayout(cards);

    auto* tabs = new QTabWidget;

    // ---------------- PRIORITY QUEUE TAB ----------------

    auto* queuePage = new QWidget;
    auto* ql = new QVBoxLayout(queuePage);

    ql->setContentsMargins(14, 14, 14, 14);
    ql->setSpacing(10);

    auto* top = new QHBoxLayout;

    top->addWidget(
        Theme::makeSectionTitle("Priority Queue - Highest Risk First")
    );

    top->addStretch();

    auto* reviewBtn = Theme::makeButton(
        "Review Highest-Priority Alert",
        IconFactory::make(
            IconFactory::Icon::Check,
            QColor("#041018")
        ),
        "primary"
    );

    top->addWidget(reviewBtn);
    ql->addLayout(top);

    ql->addWidget(
        Theme::makeMutedLabel(
            "Alerts are arranged using std::priority_queue (binary max-heap). "
            "Higher-risk alerts appear first. Review removes the highest-priority "
            "alert from the heap and marks it as reviewed."
        )
    );

    queueTable_ = new QTableWidget;
    AlertTableHelper::setupAlertTable(queueTable_);

    ql->addWidget(queueTable_, 1);

    tabs->addTab(queuePage, "Priority Queue");

    // ---------------- ALERT HISTORY TAB ----------------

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
    levelFilter_->addItems({
        "All priorities",
        "Critical",
        "High",
        "Medium",
        "Low"
    });

    auto* exportBtn = Theme::makeButton(
        "Export CSV",
        IconFactory::make(
            IconFactory::Icon::Download,
            Theme::TextPrimary
        ),
        ""
    );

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

    historyView_->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch
    );

    hl->addWidget(historyView_, 1);

    historyCount_ = Theme::makeMutedLabel("");
    hl->addWidget(historyCount_);

    tabs->addTab(histPage, "Alert History");

    // ---------------- MAIN CARD ----------------

    auto* card = Theme::makeCard();
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(8, 8, 8, 8);
    cardLayout->addWidget(tabs);

    root->addWidget(card, 1);

    // ---------------- CONNECTIONS ----------------

    connect(
        reviewBtn,
        &QPushButton::clicked,
        this,
        &AlertsPage::reviewHighest
    );

    connect(
        exportBtn,
        &QPushButton::clicked,
        this,
        &AlertsPage::exportCsv
    );

    connect(
        search_,
        &QLineEdit::textChanged,
        this,
        &AlertsPage::onFilterChanged
    );

    connect(
        levelFilter_,
        QOverload<int>::of(&QComboBox::currentIndexChanged),
        this,
        &AlertsPage::onFilterChanged
    );

    connect(
        queueTable_,
        &QTableWidget::cellDoubleClicked,
        this,
        [this](int row, int) {
            if (auto* item = queueTable_->item(row, 0)) {
                RecordDetail::show(
                    this,
                    *engine_,
                    item->data(Qt::UserRole).toLongLong()
                );
            }
        }
    );

    connect(
        historyView_,
        &QTableView::doubleClicked,
        this,
        [this](const QModelIndex& idx) {
            const QModelIndex sourceIndex =
                proxy_->mapToSource(idx);

            if (sourceIndex.isValid()) {
                RecordDetail::show(
                    this,
                    *engine_,
                    model_->alertAt(sourceIndex.row()).recordIndex
                );
            }
        }
    );

    connect(
        engine_,
        &DetectionEngine::resultsReset,
        model_,
        &AlertTableModel::reset
    );

    connect(
        engine_,
        &DetectionEngine::stateChanged,
        this,
        &AlertsPage::refresh
    );

    timer_ = new QTimer(this);

    connect(
        timer_,
        &QTimer::timeout,
        this,
        &AlertsPage::refresh
    );

    timer_->start(900);

    refresh();
}

void AlertsPage::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    refresh();
}

// ---------------- FILTER ----------------

void AlertsPage::onFilterChanged()
{
    proxy_->setLevel(
        levelFilter_->currentIndex() == 0
            ? -1
            : 4 - levelFilter_->currentIndex()
    );

    proxy_->setSearchText(search_->text());

    refresh();
}

// ---------------- REFRESH ----------------

void AlertsPage::refresh()
{
    if (!engine_ || !isVisible())
        return;

    const QLocale loc;
    const AlertManager& am = engine_->alerts();

    // Remaining dataset records, not alerts waiting for review.
    qint64 remainingRecords = 0;

    if (engine_->hasDataset()) {
        remainingRecords = std::max<qint64>(
            0,
            engine_->dataset()->size() - engine_->processed()
        );
    }

    cardPending_->setValue(
        loc.toString(remainingRecords)
    );

    cardPending_->setSubtitle(
        remainingRecords == 0
            ? "All records processed"
            : "Records waiting for processing"
    );

    cardAwaiting_->setValue(loc.toString(static_cast<qint64>(am.pendingCount())));
    cardAwaiting_->setSubtitle("Stay here until you review them");

    cardReviewed_->setValue(
        loc.toString(static_cast<qint64>(am.reviewedCount()))
    );

    cardReviewed_->setSubtitle("Alerts reviewed by user");

    cardCritical_->setValue(
        loc.toString(
            static_cast<qint64>(
                am.countAtLevel(AlertLevel::Critical)
            )
        )
    );

    cardCritical_->setSubtitle(
        QString("Risk >= %1").arg(
            engine_->settings().criticalScore,
            0,
            'f',
            0
        )
    );

    cardHigh_->setValue(
        loc.toString(
            static_cast<qint64>(
                am.countAtLevel(AlertLevel::High)
            )
        )
    );

    cardHigh_->setSubtitle(
        QString("Risk >= %1").arg(
            engine_->settings().highScore,
            0,
            'f',
            0
        )
    );

    // Keep unreviewed alerts in the real priority queue.
    AlertTableHelper::fillAlerts(
        queueTable_,
        am.peekTop(200)
    );

    model_->refresh();

    historyCount_->setText(
        QString("Showing %1 of %2 alerts")
            .arg(
                loc.toString(proxy_->rowCount()),
                loc.toString(model_->rowCount())
            )
    );
}

// ---------------- REVIEW ALERT ----------------

void AlertsPage::reviewHighest()
{
    Alert alert;

    if (!engine_->alerts().reviewHighest(alert)) {
        QMessageBox::information(
            this,
            "Priority Queue",
            "The priority queue is empty. No alerts are waiting for review."
        );

        return;
    }

    refresh();
    // Persist immediately when this scan has already been saved. Reviews made
    // during processing are included automatically when the scan is saved.
    if ((engine_->state() == EngineState::Finished || engine_->state() == EngineState::Stopped)
        && !Report::updateLatestAlerts(*engine_)) {
        QMessageBox::warning(this, "Alert History",
                             "The alert was reviewed, but its saved history could not be updated.");
    }

    RecordDetail::show(
        this,
        *engine_,
        alert.recordIndex
    );
}

// ---------------- EXPORT CSV ----------------

void AlertsPage::exportCsv()
{
    if (engine_->alerts().totalCount() == 0) {
        QMessageBox::information(
            this,
            "Export",
            "There are no alerts to export yet."
        );

        return;
    }

    const QString file = QFileDialog::getSaveFileName(
        this,
        "Export Alert History",
        "alert_history.csv",
        "CSV files (*.csv)"
    );

    if (file.isEmpty())
        return;

    QFile f(file);

    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(
            this,
            "Export",
            "Cannot write the file: " + f.errorString()
        );

        return;
    }

    QTextStream out(&f);

    out << "alert_id,record_number,risk_score,priority,"
           "ground_truth,status,raised_at\n";

    for (const Alert& alert : engine_->alerts().history()) {

        QString groundTruth = alert.groundTruth;
        groundTruth.replace("\"", "\"\"");

        out << alert.id << ','
            << (alert.recordIndex + 1) << ','
            << QString::number(alert.riskScore, 'f', 2) << ','
            << AlertManager::levelName(alert.level) << ','
            << '"' << groundTruth << '"' << ','
            << (alert.reviewed ? "Reviewed" : "Pending") << ','
            << alert.raisedAt.toString(Qt::ISODate)
            << '\n';
    }

    f.close();

    QMessageBox::information(
        this,
        "Export",
        "Alert history exported successfully."
    );
}

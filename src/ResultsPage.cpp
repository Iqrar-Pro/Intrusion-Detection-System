#include "ResultsPage.h"
#include "RecordDetailDialog.h"
#include "ResultsModel.h"
#include "Theme.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QTableView>
#include <QTimer>
#include <QVBoxLayout>

ResultsPage::ResultsPage(DetectionEngine* engine, QWidget* parent) : QWidget(parent), engine_(engine)
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    auto* card = Theme::makeCard();
    auto* cl = new QVBoxLayout(card);
    cl->setContentsMargins(16, 14, 16, 14);
    cl->setSpacing(10);

    auto* bar = new QHBoxLayout;
    bar->setSpacing(10);
    bar->addWidget(Theme::makeSectionTitle("Detection Results"));
    bar->addStretch();
    search_ = new QLineEdit;
    search_->setPlaceholderText("Search record, label, priority...");
    search_->setClearButtonEnabled(true);
    search_->setMinimumWidth(260);
    filter_ = new QComboBox;
    filter_->addItems({ "All records", "Suspicious only", "Normal only", "Critical alerts", "High alerts",
                        "Medium alerts", "Low alerts", "Misclassified (needs labels)" });
    bar->addWidget(search_);
    bar->addWidget(filter_);
    cl->addLayout(bar);

    model_ = new DetectionTableModel(engine_, this);
    proxy_ = new DetectionFilterProxy(this);
    proxy_->setSourceModel(model_);
    view_ = new QTableView;
    view_->setModel(proxy_);
    view_->setAlternatingRowColors(true);
    view_->setSortingEnabled(true);
    view_->setSelectionBehavior(QAbstractItemView::SelectRows);
    view_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    view_->setShowGrid(false);
    view_->verticalHeader()->setVisible(false);
    view_->verticalHeader()->setDefaultSectionSize(32);
    view_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    view_->horizontalHeader()->setHighlightSections(false);
    cl->addWidget(view_, 1);

    countLabel_ = Theme::makeMutedLabel("");
    cl->addWidget(countLabel_);
    cl->addWidget(Theme::makeMutedLabel("Double-click a row to see every feature of that record. Click a column header to sort."));
    root->addWidget(card, 1);

    connect(search_, &QLineEdit::textChanged, this, &ResultsPage::onFilterChanged);
    connect(filter_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ResultsPage::onFilterChanged);
    connect(view_, &QTableView::doubleClicked, this, [this](const QModelIndex& idx) {
        const QModelIndex src = proxy_->mapToSource(idx);
        RecordDetail::show(this, *engine_, model_->detectionAt(src.row()).recordIndex);
    });
    connect(engine_, &DetectionEngine::resultsReset, model_, &DetectionTableModel::reset);

    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, &ResultsPage::refresh);
    timer_->start(700);
}

void ResultsPage::showEvent(QShowEvent*) { refresh(); }

void ResultsPage::setSearchText(const QString& text) { search_->setText(text); }

void ResultsPage::onFilterChanged()
{
    proxy_->setMode(static_cast<DetectionFilterProxy::Mode>(filter_->currentIndex()));
    proxy_->setSearchText(search_->text());
    refresh();
}

void ResultsPage::refresh()
{
    if (!isVisible()) return;
    model_->refresh();                      // only done while this page is visible (saves CPU)
    const QLocale loc;
    countLabel_->setText(QString("Showing %1 of %2 processed records")
                             .arg(loc.toString(proxy_->rowCount()), loc.toString(model_->rowCount())));
}

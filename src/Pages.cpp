#include "Pages.h"
#include "AppSettings.h"
#include "Logo.h"
#include "Report.h"
#include "Theme.h"
#include <QFileDialog>
#include <QHeaderView>
#include <QLabel>
#include <QJsonObject>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTextBrowser>
#include <QTextDocument>
#include <QVBoxLayout>

void downloadPdf(QWidget* parent, const QJsonObject& scan)
{
    if (scan.isEmpty()) { QMessageBox::information(parent, "Report", "There are no scan results to export yet."); return; }
    QString path = QFileDialog::getSaveFileName(parent, "Save Report PDF", "CyberGuard_Report.pdf", "PDF Files (*.pdf)");
    if (path.isEmpty()) return;
    if (!path.endsWith(".pdf", Qt::CaseInsensitive)) path += ".pdf";
    if (Report::exportPdf(scan, path)) QMessageBox::information(parent, "Report", "Report saved to:\n" + path);
    else QMessageBox::warning(parent, "Report", "The PDF could not be written. Choose another folder or close the file.");
}

static QTextBrowser* makePaper()
{
    auto* v = new QTextBrowser;
    v->setStyleSheet("QTextBrowser{background:#FFFFFF;color:#111827;border-radius:8px;padding:14px;}");
    v->document()->addResource(QTextDocument::ImageResource, QUrl("logo"), Logo::pixmap(128).toImage());
    v->setMinimumHeight(360);
    return v;
}

static void showScan(QTextBrowser* v, const QJsonObject& scan)
{
    v->setHtml("<div style='color:#111827'>" + Report::html(scan) + "</div>");
}

ReportsPage::ReportsPage(DetectionEngine* engine) : engine_(engine)
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    auto* row = new QHBoxLayout;
    row->addWidget(Theme::makeSectionTitle("Dataset Report"));
    row->addStretch();
    auto* refreshBtn = Theme::makeButton("Refresh", QIcon(), "");
    auto* pdfBtn = Theme::makeButton("Download Report PDF", QIcon(), "primary");
    row->addWidget(refreshBtn);
    row->addWidget(pdfBtn);
    root->addLayout(row);
    view_ = makePaper();
    root->addWidget(view_, 1);
    connect(refreshBtn, &QPushButton::clicked, this, [this] { refresh(); });
    connect(pdfBtn, &QPushButton::clicked, this, [this] { downloadPdf(this, Report::snapshot(*engine_)); });
    connect(engine_, &DetectionEngine::stateChanged, this, [this] { if (isVisible()) refresh(); });
}
void ReportsPage::refresh() { showScan(view_, engine_->processed() ? Report::snapshot(*engine_) : QJsonObject()); }
void ReportsPage::showEvent(QShowEvent*) { refresh(); }

RecordsPage::RecordsPage()
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    auto* row = new QHBoxLayout;
    row->addWidget(Theme::makeSectionTitle("Scan History"));
    row->addStretch();
    auto* pdfBtn = Theme::makeButton("Download Selected PDF", QIcon(), "primary");
    auto* delBtn = Theme::makeButton("Delete Selected Record", QIcon(), "danger");
    row->addWidget(pdfBtn);
    row->addWidget(delBtn);
    root->addLayout(row);
    table_ = new QTableWidget(0, 9);
    table_->setHorizontalHeaderLabels({ "Scan ID", "Dataset", "Date", "Time", "Total", "Normal", "Suspicious", "Accuracy", "Status" });
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table_->verticalHeader()->setVisible(false);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setMinimumHeight(220);
    root->addWidget(table_, 1);
    view_ = makePaper();
    root->addWidget(view_, 2);
    connect(table_, &QTableWidget::itemSelectionChanged, this, [this] {
        const QJsonObject o = selected();
        if (!o.isEmpty()) showScan(view_, o); else view_->setPlainText("Select a scan to see its details.");
    });
    connect(pdfBtn, &QPushButton::clicked, this, [this] { downloadPdf(this, selected()); });
    connect(delBtn, &QPushButton::clicked, this, [this] {
        const QJsonObject o = selected();
        if (o.isEmpty()) return;
        if (AppSettings::prefs().confirmClear && QMessageBox::question(this, "Delete history record",
                "Permanently delete this saved scan? The active model is not affected.") != QMessageBox::Yes) return;
        QJsonArray left;
        for (const QJsonValue& v : all_) if (v.toObject()["id"] != o["id"]) left.append(v);
        if (!Report::saveHistory(left)) QMessageBox::warning(this, "History", "The history file could not be saved.");
        refresh();
    });
    refresh();
}
QJsonObject RecordsPage::selected() const
{
    const auto items = table_->selectedItems();
    if (items.isEmpty()) return {};
    return all_.at(all_.size() - 1 - items.first()->row()).toObject();
}
void RecordsPage::refresh()
{
    all_ = Report::history();
    table_->clearSelection();
    table_->setRowCount(static_cast<int>(all_.size()));
    const QLocale loc;
    for (int r = 0; r < all_.size(); ++r) {
        const QJsonObject o = all_.at(all_.size() - 1 - r).toObject();   // newest first
        const qint64 good = o["tp"].toInteger() + o["tn"].toInteger();
        const qint64 n = good + o["fp"].toInteger() + o["fn"].toInteger();
        const QStringList cells = { QString::number(o["id"].toInteger()), o["name"].toString(),
            o["date"].toString().section(' ', 0, 0), o["date"].toString().section(' ', 1),
            loc.toString(o["total"].toInteger()), loc.toString(o["normal"].toInteger()), loc.toString(o["suspicious"].toInteger()),
            n ? QString::number(100.0 * good / n, 'f', 2) + "%" : QString("N/A"), o["status"].toString() };
        for (int c = 0; c < cells.size(); ++c) table_->setItem(r, c, new QTableWidgetItem(cells[c]));
    }
    view_->setPlainText(all_.isEmpty() ? "No scans have been saved yet." : "Select a scan to see its details.");
}
void RecordsPage::showEvent(QShowEvent*) { refresh(); }

#include "RecordDetailDialog.h"
#include "Theme.h"

#include <QDialog>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

namespace RecordDetail {

void show(QWidget* parent, const DetectionEngine& engine, qint64 recordIndex)
{
    const auto& ds = engine.dataset();
    if (!ds || recordIndex < 0 || recordIndex >= ds->size()) return;

    QDialog dlg(parent);
    dlg.setWindowTitle(QString("Record #%1 - Details").arg(recordIndex + 1));
    dlg.resize(560, 600);
    auto* lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(20, 18, 20, 18);
    lay->setSpacing(10);

    auto* title = Theme::makeSectionTitle(QString("Record #%1").arg(recordIndex + 1));
    lay->addWidget(title);

    if (static_cast<size_t>(recordIndex) < engine.detections().size()) {
        const Detection& d = engine.detections()[static_cast<size_t>(recordIndex)];
        const QString level = d.level >= 0 ? AlertManager::levelName(static_cast<AlertLevel>(d.level)) : "none";
        auto* summary = new QLabel(QString("Prediction: <b style='color:%1'>%2</b> &nbsp;|&nbsp; Risk score: <b>%3</b> &nbsp;|&nbsp; Priority: <b>%4</b><br>"
                                           "Ground-truth label in dataset: <b>%5</b>")
                                       .arg(d.predicted ? "#EF4444" : "#22C55E", d.predicted ? "Suspicious" : "Normal")
                                       .arg(static_cast<double>(d.risk), 0, 'f', 1).arg(level, ds->labelName(recordIndex)));
        summary->setTextFormat(Qt::RichText);
        summary->setWordWrap(true);
        lay->addWidget(summary);
    } else {
        lay->addWidget(Theme::makeMutedLabel("This record has not been processed yet."));
    }

    auto* table = new QTableWidget(ds->featureCount(), 2);
    table->setHorizontalHeaderLabels({ "Feature", "Value" });
    table->verticalHeader()->setVisible(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setStretchLastSection(true);
    for (int f = 0; f < ds->featureCount(); ++f) {
        table->setItem(f, 0, new QTableWidgetItem(ds->features()[static_cast<size_t>(f)].name));
        table->setItem(f, 1, new QTableWidgetItem(ds->featureText(recordIndex, f)));
    }
    lay->addWidget(table, 1);

    auto* close = Theme::makeButton("Close", QIcon(), "primary");
    QObject::connect(close, &QPushButton::clicked, &dlg, &QDialog::accept);
    lay->addWidget(close, 0, Qt::AlignRight);
    dlg.exec();
}

} // namespace RecordDetail

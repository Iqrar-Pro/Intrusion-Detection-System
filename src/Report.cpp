#include "Report.h"
#include "Logo.h"
#include <QAbstractTextDocumentLayout>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QLocale>
#include <QPainter>
#include <QPdfWriter>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTextDocument>
#include <algorithm>

namespace Report {

static QString historyPath()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + "/scan_history.json";
}

QJsonObject snapshot(const DetectionEngine& e)
{
    QJsonObject o;
    if (!e.hasDataset()) return o;
    const Dataset& d = *e.dataset();
    const ValidationReport& v = d.report();
    const ConfusionMatrix& m = e.metrics();
    const AlertManager& a = e.alerts();
    o["name"] = d.fileName(); o["path"] = d.filePath();
    o["date"] = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    o["status"] = e.state() == EngineState::Finished ? "Completed" : e.stateText();
    o["label"] = d.hasLabels() ? d.labelColumnName() : QString();
    o["features"] = d.featureCount();
    o["total"] = d.size(); o["processed"] = e.processed();
    o["trainingRows"] = e.trainingRows(); o["testingRows"] = e.testingRows();
    o["trainingProcessed"] = e.trainingProcessed(); o["testingProcessed"] = e.testingProcessed();
    o["calibrationSamples"] = e.calibratedObservations();
    o["evaluation"] = "Stratified 70/30 holdout";
    o["normal"] = e.normalCount(); o["suspicious"] = e.suspiciousCount();
    o["unlabeled"] = v.unlabeledRows + (d.hasLabels() ? 0 : d.size());
    o["malformed"] = v.malformedRows; o["invalid"] = v.invalidValues; o["missing"] = v.missingValues;
    o["tp"] = m.tp; o["tn"] = m.tn; o["fp"] = m.fp; o["fn"] = m.fn;
    const char* levels[4] = { "Low", "Medium", "High", "Critical" };
    for (int i = 0; i < 4; ++i) o[levels[i]] = qint64(a.countAtLevel(AlertLevel(i)));
    o["awaiting"] = qint64(a.pendingCount()); o["reviewed"] = qint64(a.reviewedCount());

    // Keep alert review state inside the saved scan so it survives application restarts.
    QJsonArray savedAlerts;
    for (const Alert& alert : a.history()) {
        savedAlerts.append(QJsonObject{
            {"id", qint64(alert.id)},
            {"record", qint64(alert.recordIndex) + 1},
            {"risk", alert.riskScore},
            {"level", AlertManager::levelName(alert.level)},
            {"groundTruth", alert.groundTruth},
            {"reviewed", alert.reviewed},
            {"raisedAt", alert.raisedAt.toString(Qt::ISODate)}
        });
    }
    o["alerts"] = savedAlerts;

    // Show the features the tree actually split on first, then the others.
    std::vector<int> order(static_cast<size_t>(d.featureCount()));
    for (size_t i = 0; i < order.size(); ++i) order[i] = int(i);
    const auto& splits = e.tree().splitsPerFeature();
    std::stable_sort(order.begin(), order.end(), [&](int x, int y) {
        return size_t(x) < splits.size() && size_t(y) < splits.size() && splits[size_t(x)] > splits[size_t(y)]; });

    std::vector<const Detection*> bad;
    for (const Detection& det : e.detections()) if (det.predicted == 1) bad.push_back(&det);
    const size_t keep = std::min<size_t>(200, bad.size());
    std::partial_sort(bad.begin(), bad.begin() + keep, bad.end(),
                      [](const Detection* x, const Detection* y) { return x->risk > y->risk; });
    QJsonArray rows;
    for (size_t i = 0; i < keep; ++i) {
        const Detection& det = *bad[i];
        QStringList info;
        for (size_t k = 0; k < std::min<size_t>(4, order.size()); ++k)
            info << d.features()[size_t(order[k])].name + "=" + d.featureText(det.recordIndex, order[k]);
        rows.append(QJsonObject{ {"record", qint64(det.recordIndex) + 1}, {"risk", double(det.risk)},
            {"level", AlertManager::levelName(AlertLevel(det.level))},
            {"actual", d.labelName(det.recordIndex)}, {"info", info.join(", ")} });
    }
    o["records"] = rows;
    return o;
}

QString html(const QJsonObject& o)
{
    if (o.isEmpty()) return "<h2>No scan results yet</h2><p>Load a dataset and run processing first.</p>";
    const QLocale loc;
    auto n = [&](const char* k) { return o[k].toInteger(); };
    auto num = [&](const char* k) { return loc.toString(n(k)); };
    auto pct = [](double a, double b) { return b > 0 ? QString::number(a * 100.0 / b, 'f', 2) + "%" : QString("not available"); };
    auto esc = [&](const char* k) { return o[k].toString().toHtmlEscaped(); };
    auto table = [](const QList<QPair<QString, QString>>& rows) {
        QString s = "<table width='100%' border='1' cellspacing='0' cellpadding='4'>";
        for (const auto& r : rows) s += "<tr><td width='45%'>" + r.first + "</td><td><b>" + r.second + "</b></td></tr>";
        return s + "</table>";
    };
    const double p = double(o.contains("testingProcessed") ? n("testingProcessed") : n("processed"));
    QString s = "<table><tr><td><img src='logo' width='52' height='52'></td><td>&nbsp;&nbsp;</td><td>"
                "<h1>CYBERGUARD</h1>Intrusion Detection System &mdash; Dataset Report</td></tr></table>";
    s += "<p>Scan date: " + esc("date") + "</p><h2>Dataset Information</h2>";
    s += table({ {"Dataset name", esc("name")}, {"Original file", esc("path")}, {"Features used", num("features")},
                 {"Label column", o["label"].toString().isEmpty() ? "None" : esc("label")}, {"Processing status", esc("status")} });
    s += "<h2>Overall Summary</h2>";
    s += table({ {"Total records", num("total")}, {"Processed records", num("processed")},
        {"Pending records", loc.toString(n("total") - n("processed"))},
        {"Classified normal", num("normal") + " (" + pct(double(n("normal")), p) + ")"},
        {"Classified suspicious", num("suspicious") + " (" + pct(double(n("suspicious")), p) + ")"},
        {"Unlabeled records", num("unlabeled")}, {"Malformed rows", num("malformed")},
        {"Invalid values", num("invalid")}, {"Missing values", num("missing")},
        {"Alerts: critical / high / medium / low", num("Critical") + " / " + num("High") + " / " + num("Medium") + " / " + num("Low")},
        {"Alerts awaiting review / reviewed", num("awaiting") + " / " + num("reviewed")} });

    const double tp = double(n("tp")), tn = double(n("tn")), fp = double(n("fp")), fn = double(n("fn"));
    s += "<h2>Model Evaluation</h2>";
    s += table({ {"Evaluation method", esc("evaluation")}, {"Training records", num("trainingProcessed")},
                 {"Held-out test records", num("testingProcessed")}, {"Calibration training observations", num("calibrationSamples")} });
    s += "<h2>Held-out Test Performance</h2>";
    if (tp + tn + fp + fn == 0) {
        s += "<p>Metrics cannot be calculated because no processed record had a true label. "
             "The results are detections only, not measured accuracy.</p>";
    } else {
        s += table({ {"Accuracy", pct(tp + tn, tp + tn + fp + fn)}, {"Precision", pct(tp, tp + fp)},
                     {"Recall", pct(tp, tp + fn)}, {"F1-score", pct(2 * tp, 2 * tp + fp + fn)} });
        s += "<p>Confusion matrix</p><table width='100%' border='1' cellspacing='0' cellpadding='4'>"
             "<tr><th></th><th>Predicted suspicious</th><th>Predicted normal</th></tr>"
             + QString("<tr><th>Actually suspicious</th><td>%1</td><td>%2</td></tr>").arg(n("tp")).arg(n("fn"))
             + QString("<tr><th>Actually normal</th><td>%1</td><td>%2</td></tr></table>").arg(n("fp")).arg(n("tn"));
        s += "<p>The model was trained on the training partition and evaluated on a separate held-out test partition. No test record was used to update the model or calibrator.</p>";
        if (tp + fn == 0 || tn + fp == 0)
            s += "<p><b>Only one class appears in the labels, so accuracy is not a meaningful measure here.</b></p>";
    }

    const QJsonArray rows = o["records"].toArray();
    s += "<h2>Suspicious Records Analysis</h2><p>A record is classified as suspicious when its estimated probability "
         "reaches the detection threshold, based on patterns learned from earlier labeled records. "
         "This does not prove an attack or identify its type.</p>";
    if (rows.isEmpty()) s += "<p>No record was classified as suspicious.</p>";
    else {
        if (n("suspicious") > rows.size())
            s += QString("<p>The %1 highest-risk of %2 suspicious records are listed.</p>").arg(rows.size()).arg(n("suspicious"));
        s += "<table width='100%' border='1' cellspacing='0' cellpadding='3'><thead><tr><th>Record</th><th>Risk</th>"
             "<th>Severity</th><th>Actual label</th><th>Predicted</th><th>Feature values</th></tr></thead>";
        for (const QJsonValue& v : rows) {
            const QJsonObject r = v.toObject();
            s += QString("<tr><td>%1</td><td>%2</td><td>%3</td><td>%4</td><td>Suspicious</td><td>%5</td></tr>")
                     .arg(r["record"].toInteger()).arg(r["risk"].toDouble(), 0, 'f', 1)
                     .arg(r["level"].toString(), r["actual"].toString().toHtmlEscaped(), r["info"].toString().toHtmlEscaped());
        }
        s += "</table>";
    }
    s += "<h2>Normal Records Analysis</h2><p>" + num("normal") + " records (" + pct(double(n("normal")), p)
       + ") were classified as normal because their estimated probability of being suspicious stayed below the "
         "detection threshold. A normal classification does not guarantee security.</p>";
    const QJsonArray savedAlerts = o["alerts"].toArray();
    s += "<h2>Alert Review History</h2>";
    if (savedAlerts.isEmpty()) {
        s += "<p>No suspicious alerts were recorded in this scan.</p>";
    } else {
        s += "<table width='100%' border='1' cellspacing='0' cellpadding='3'><tr><th>Alert</th><th>Record</th><th>Risk</th><th>Priority</th><th>Status</th><th>Raised at</th></tr>";
        for (const QJsonValue& value : savedAlerts) {
            const QJsonObject alert = value.toObject();
            s += QString("<tr><td>%1</td><td>%2</td><td>%3</td><td>%4</td><td>%5</td><td>%6</td></tr>")
                .arg(alert["id"].toInteger())
                .arg(alert["record"].toInteger())
                .arg(alert["risk"].toDouble(), 0, 'f', 1)
                .arg(alert["level"].toString().toHtmlEscaped())
                .arg(alert["reviewed"].toBool() ? "Reviewed" : "Pending")
                .arg(alert["raisedAt"].toString().toHtmlEscaped());
        }
        s += "</table>";
    }

    s += "<h2>Recommendations</h2><ul>";
    if (n("Critical") + n("High") > 0) s += "<li>Review the critical and high-risk alerts first.</li>";
    if (fp + fn > 0) s += "<li>Check the misclassified records (false alarms and missed attacks).</li>";
    if (tp + tn + fp + fn == 0) s += "<li>Use a representative labeled dataset so that accuracy can be measured.</li>";
    if (n("malformed") + n("invalid") > 0) s += "<li>Repair the malformed rows and invalid values in the source file.</li>";
    s += "<li>Treat these results as decision support, not a guarantee of safety.</li></ul>";
    return s + "<p align='center'>Developed by Iqrar Ilyas Khan</p>";
}

bool exportPdf(const QJsonObject& scan, const QString& path)
{
    QPdfWriter pdf(path);
    pdf.setPageSize(QPageSize(QPageSize::A4));
    pdf.setPageMargins(QMarginsF(14, 14, 14, 14), QPageLayout::Millimeter);
    pdf.setResolution(96);
    pdf.setTitle("CYBERGUARD Dataset Report");
    QPainter painter;
    if (!painter.begin(&pdf)) return false;
    const QSizeF page(pdf.width(), pdf.height() - 30);
    QTextDocument doc;
    doc.documentLayout()->setPaintDevice(&pdf);
    doc.setDefaultFont(QFont("Segoe UI", 9));
    doc.addResource(QTextDocument::ImageResource, QUrl("logo"), Logo::pixmap(128).toImage());
    doc.setHtml(html(scan));
    doc.setPageSize(page);
    for (int i = 0; i < doc.pageCount(); ++i) {
        if (i) pdf.newPage();
        painter.save();
        painter.translate(0, -i * page.height());
        QAbstractTextDocumentLayout::PaintContext ctx;
        ctx.palette.setColor(QPalette::Text, Qt::black);
        ctx.clip = QRectF(0, i * page.height(), page.width(), page.height());
        painter.setClipRect(ctx.clip);
        doc.documentLayout()->draw(&painter, ctx);
        painter.restore();
        painter.setPen(Qt::darkGray);
        painter.drawText(QRectF(0, page.height() + 8, page.width(), 20), Qt::AlignCenter,
                         QString("Page %1 of %2").arg(i + 1).arg(doc.pageCount()));
    }
    return painter.end();
}

QJsonArray history()
{
    QFile f(historyPath());
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QJsonDocument::fromJson(f.readAll()).array();
}

bool saveHistory(const QJsonArray& all)
{
    QSaveFile f(historyPath());
    if (!f.open(QIODevice::WriteOnly)) return false;
    f.write(QJsonDocument(all).toJson(QJsonDocument::Compact));
    return f.commit();
}

bool addToHistory(QJsonObject scan)
{
    if (scan.isEmpty()) return false;
    // Never overwrite a history file that exists but cannot be read.
    QFile f(historyPath());
    if (f.exists() && f.size() > 0) {
        if (!f.open(QIODevice::ReadOnly) || !QJsonDocument::fromJson(f.readAll()).isArray()) return false;
    }
    QJsonArray all = history();
    qint64 id = 0;
    for (const QJsonValue& v : all) id = std::max(id, v.toObject()["id"].toInteger());
    scan["id"] = id + 1;
    all.append(scan);
    return saveHistory(all);
}

bool updateLatestAlerts(const DetectionEngine& engine)
{
    if (!engine.hasDataset() ||
        (engine.state() != EngineState::Finished && engine.state() != EngineState::Stopped))
        return false;
    QJsonArray all = history();
    const QString path = engine.dataset()->filePath();
    for (qsizetype i = all.size(); i > 0; --i) {
        QJsonObject scan = all.at(i - 1).toObject();
        if (scan["path"].toString() != path) continue;
        const AlertManager& manager = engine.alerts();
        QJsonArray savedAlerts;
        for (const Alert& alert : manager.history()) {
            savedAlerts.append(QJsonObject{
                {"id", qint64(alert.id)},
                {"record", qint64(alert.recordIndex) + 1},
                {"risk", alert.riskScore},
                {"level", AlertManager::levelName(alert.level)},
                {"groundTruth", alert.groundTruth},
                {"reviewed", alert.reviewed},
                {"raisedAt", alert.raisedAt.toString(Qt::ISODate)}
            });
        }
        scan["alerts"] = savedAlerts;
        scan["awaiting"] = qint64(manager.pendingCount());
        scan["reviewed"] = qint64(manager.reviewedCount());
        all.replace(i - 1, scan);
        return saveHistory(all);
    }
    return false;
}

} // namespace Report

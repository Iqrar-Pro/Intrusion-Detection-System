#include "DatasetLoader.h"
#include "MainWindow.h"
#include "Report.h"
#include <QApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <cmath>
#include <cstdio>
#include <random>

static int failures = 0;
#define CHECK(c) do { if (!(c)) { ++failures; std::printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static std::shared_ptr<Dataset> load(const QString& path, QString* error = nullptr)
{
    const FileAnalysis a = Dataset::analyzeFile(path);
    if (!a.ok()) { if (error) *error = a.error; return nullptr; }
    LoadOptions o;
    o.path = path; o.delimiter = a.delimiter; o.hasHeader = a.hasHeader; o.columnNames = a.columnNames;
    o.numericColumn = a.numericColumn; o.useAsFeature = a.defaultUseAsFeature;
    o.labelColumn = a.suggestedLabelColumn; o.normalLabels = { "normal", "benign", "0" };
    DatasetLoader l(o);
    l.run();
    return l.result();
}
static QString write(const QTemporaryDir& d, const char* name, const QByteArray& text)
{
    QFile f(d.filePath(name)); f.open(QIODevice::WriteOnly); f.write(text); return f.fileName();
}
static void wait(int ms) { QElapsedTimer t; t.start(); while (t.elapsed() < ms) QCoreApplication::processEvents(); }
static void runToEnd(DetectionEngine& e)
{
    QElapsedTimer t; t.start();
    while (e.state() == EngineState::Running && t.elapsed() < 120000) QCoreApplication::processEvents();
}

int main(int argc, char** argv)
{
    QStandardPaths::setTestModeEnabled(true);
    QApplication app(argc, argv);
    app.setOrganizationName("CyberGuardTest"); app.setApplicationName("CyberGuardTest");
    Report::saveHistory({});
    QTemporaryDir dir;

    // CSV edge cases
    CHECK(!load(write(dir, "empty.csv", "")));
    auto none = load(write(dir, "nolabel.csv", "a,b\n1,2\n3,4\n5,6\n"));
    CHECK(none && !none->hasLabels() && none->featureCount() == 2);
    auto messy = load(write(dir, "messy.csv", "a,label\n1,normal\n2,\n3,attack\nbad\n4,BENIGN\n"));
    CHECK(messy && messy->report().malformedRows == 1 && messy->report().unlabeledRows == 1);
    CHECK(messy && messy->report().normalRows == 2 && messy->report().suspiciousRows == 1);
    auto one = load(write(dir, "one.csv", "a,label\n1,normal\n2,normal\n"));
    CHECK(one && one->report().suspiciousRows == 0);

    // Metrics
    ConfusionMatrix m;
    CHECK(m.accuracy() == 0 && m.precision() == 0 && m.f1() == 0);
    m.add(1, 1); m.add(1, 0); m.add(0, 0); m.add(0, 1); m.add(0, 0);
    CHECK(std::abs(m.accuracy() - 0.6) < 1e-9 && std::abs(m.precision() - 0.5) < 1e-9 && std::abs(m.recall() - 0.5) < 1e-9);
    ProbabilityCalibrator calibrator;
    for (int i = 0; i < 20; ++i) calibrator.update(0.8, 0);
    CHECK(calibrator.observations() == 20 && calibrator.calibrate(0.8) < 0.1);

    // Heap order and review
    AlertManager h;
    h.addAlert(1, 55, "x"); h.addAlert(2, 99, "x"); h.addAlert(3, 80, "x");
    CHECK(h.highestPendingLevel() == 3 && h.pendingCount() == 3);
    Alert top;
    CHECK(h.reviewHighest(top) && top.recordIndex == 2 && h.pendingCount() == 2 && h.reviewedCount() == 1);

    // Engine: pause, resume, completion, pending counters, stop, reset, history
    std::mt19937 g(7); std::normal_distribution<float> n(0, 1);
    QByteArray csv = "a,b,label\n";
    for (int i = 0; i < 20000; ++i) { const int y = i % 3 == 0;
        csv += QByteArray::number(n(g) + 2 * y) + "," + QByteArray::number(n(g) - y) + (y ? ",attack\n" : ",normal\n"); }
    auto big = load(write(dir, "big.csv", csv));
    CHECK(big && big->size() == 20000);

    MainWindow w;
    w.show();
    DetectionEngine& e = w.engine();
    CHECK(w.pageCount() == 9);
    EngineSettings s; s.ratePerSecond = 5000; e.setSettings(s);
    e.setDataset(big); e.start(); wait(200); e.pause();
    const qint64 at = e.processed();
    wait(150);
    CHECK(at > 0 && at < 20000 && e.processed() == at);
    s.ratePerSecond = 0; e.setSettings(s); e.resume(); runToEnd(e);
    CHECK(e.state() == EngineState::Finished && big->size() - e.processed() == 0);
    CHECK(e.alerts().pendingCount() == e.alerts().totalCount() && e.alerts().pendingCount() > 0);
    CHECK(e.trainingRows() + e.testingRows() == 20000);
    CHECK(e.trainingRows() >= 13998 && e.trainingRows() <= 14000);
    CHECK(e.trainingProcessed() == e.trainingRows() && e.testingProcessed() == e.testingRows());
    CHECK(e.metrics().total() == e.testingRows() && e.metrics().accuracy() > 0.65);
    CHECK(Report::history().size() == 1);
    Alert reviewedAlert;
    CHECK(e.alerts().reviewHighest(reviewedAlert));
    CHECK(Report::updateLatestAlerts(e));
    const QJsonArray savedHistory = Report::history();
    CHECK(!savedHistory.isEmpty());
    const QJsonArray savedAlerts = savedHistory.last().toObject()["alerts"].toArray();
    bool reviewPersisted = false;
    for (const QJsonValue& value : savedAlerts) {
        const QJsonObject saved = value.toObject();
        if (saved["id"].toInteger() == static_cast<qint64>(reviewedAlert.id))
            reviewPersisted = saved["reviewed"].toBool();
    }
    CHECK(reviewPersisted);
    const QJsonObject scan = Report::snapshot(e);
    CHECK(scan["processed"].toInteger() == 20000 && scan["testingProcessed"].toInteger() == e.testingRows() && scan["tp"].toInteger() == e.metrics().tp);
    const QString pdf = dir.filePath("r.pdf");
    CHECK(Report::exportPdf(scan, pdf) && QFile(pdf).size() > 2000);
    if (argc > 1) QFile::copy(pdf, QString(argv[1]) + "/report.pdf");

    // Screenshots of every page (optional)
    for (int i = 0; argc > 1 && i < w.pageCount(); ++i) {
        w.navigate(i); wait(350); w.grab().save(QString("%1/p%2.png").arg(argv[1]).arg(i));
    }

    s.ratePerSecond = 1000; e.setSettings(s); e.start(); wait(200); e.stop();
    CHECK(e.state() == EngineState::Stopped && e.processed() < 20000 && Report::history().size() == 2);
    e.setDataset(nullptr);
    for (int i = 0; i < w.pageCount(); ++i) { w.navigate(i); wait(60); }
    CHECK(e.processed() == 0 && e.alerts().totalCount() == 0 && e.tree().instancesSeen() == 0);
    CHECK(Report::history().size() == 2);

    std::printf("%s (%d failures)\n", failures ? "TESTS FAILED" : "ALL TESTS PASSED", failures);
    return failures ? 1 : 0;
}

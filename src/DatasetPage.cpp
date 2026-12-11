#include "DatasetPage.h"
#include "DatasetLoader.h"
#include "DemoData.h"
#include "IconFactory.h"
#include "Theme.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QLocale>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTableWidget>
#include <QThread>
#include <QVBoxLayout>

DatasetPage::DatasetPage(DetectionEngine* engine, QWidget* parent) : QWidget(parent), engine_(engine)
{
    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(16);

    // =================== left column: selection + import options ===================
    auto* left = new QVBoxLayout;
    left->setSpacing(14);

    auto* selCard = Theme::makeCard();
    auto* sl = new QVBoxLayout(selCard);
    sl->setContentsMargins(16, 14, 16, 14);
    sl->setSpacing(10);
    sl->addWidget(Theme::makeSectionTitle("1. Select a CSV dataset"));
    pathEdit_ = new QLineEdit;
    pathEdit_->setReadOnly(true);
    pathEdit_->setPlaceholderText("No file selected");
    sl->addWidget(pathEdit_);
    auto* btnRow = new QHBoxLayout;
    browseBtn_ = Theme::makeButton("Browse CSV...", IconFactory::make(IconFactory::Icon::Folder, Theme::TextPrimary), "primary");
    demoBtn_ = Theme::makeButton("Create demo data", IconFactory::make(IconFactory::Icon::Flask, Theme::TextPrimary), "");
    demoBtn_->setToolTip("Creates a SYNTHETIC demonstration CSV (not real network traffic) so you can test the program.");
    btnRow->addWidget(browseBtn_);
    btnRow->addWidget(demoBtn_);
    sl->addLayout(btnRow);
    sl->addWidget(Theme::makeMutedLabel("Real datasets: NSL-KDD, UNSW-NB15, CIC-IDS2017. The demo file is synthetic."));
    left->addWidget(selCard);

    auto* optCard = Theme::makeCard();
    auto* ol = new QVBoxLayout(optCard);
    ol->setContentsMargins(16, 14, 16, 14);
    ol->setSpacing(5);
    ol->addWidget(Theme::makeSectionTitle("2. Import options"));
    headerCheck_ = new QCheckBox("First row contains column names");
    delimiterLabel_ = Theme::makeMutedLabel("Delimiter: -");
    labelCombo_ = new QComboBox;
    normalEdit_ = new QLineEdit("normal, benign, 0");
    normalEdit_->setToolTip("Label values (comma separated, not case sensitive) that mean NORMAL traffic.\n"
                            "Every other label value is treated as suspicious.");
    maxRowsSpin_ = new QSpinBox;
    maxRowsSpin_->setRange(1000, 5000000);
    maxRowsSpin_->setSingleStep(10000);
    maxRowsSpin_->setValue(500000);
    maxRowsSpin_->setGroupSeparatorShown(true);
    ol->addWidget(headerCheck_);
    ol->addWidget(delimiterLabel_);
    ol->addWidget(new QLabel("Label (class) column:"));
    ol->addWidget(labelCombo_);
    ol->addWidget(new QLabel("Label values meaning NORMAL:"));
    ol->addWidget(normalEdit_);
    ol->addWidget(new QLabel("Maximum records to load:"));
    ol->addWidget(maxRowsSpin_);
    ol->addWidget(new QLabel("Feature columns used by the model (untick to exclude):"));
    featureList_ = new QListWidget;
    featureList_->setMinimumHeight(90);
    ol->addWidget(featureList_, 1);
    left->addWidget(optCard, 1);

    auto* loadCard = Theme::makeCard();
    auto* ll = new QVBoxLayout(loadCard);
    ll->setContentsMargins(16, 14, 16, 14);
    ll->setSpacing(8);
    ll->addWidget(Theme::makeSectionTitle("3. Load and validate"));
    loadBtn_ = Theme::makeButton("Load Dataset", IconFactory::make(IconFactory::Icon::Download, QColor("#041018")), "primary");
    loadBtn_->setEnabled(false);
    progress_ = new QProgressBar;
    statusLabel_ = Theme::makeMutedLabel("Select a file to begin.");
    ll->addWidget(loadBtn_);
    ll->addWidget(progress_);
    ll->addWidget(statusLabel_);
    left->addWidget(loadCard);

    auto* leftWrap = new QWidget;
    leftWrap->setLayout(left);
    leftWrap->setFixedWidth(400);
    root->addWidget(leftWrap);

    // =================== right column: info + preview ===================
    auto* right = new QVBoxLayout;
    right->setSpacing(14);

    auto* infoCard = Theme::makeCard();
    auto* il = new QVBoxLayout(infoCard);
    il->setContentsMargins(16, 14, 16, 14);
    il->setSpacing(6);
    il->addWidget(Theme::makeSectionTitle("Dataset information"));
    infoLabel_ = new QLabel;
    infoLabel_->setTextFormat(Qt::RichText);
    infoLabel_->setWordWrap(true);
    warningLabel_ = new QLabel;
    warningLabel_->setTextFormat(Qt::RichText);
    warningLabel_->setWordWrap(true);
    il->addWidget(infoLabel_);
    il->addWidget(warningLabel_);
    right->addWidget(infoCard);

    auto* prevCard = Theme::makeCard();
    auto* pl = new QVBoxLayout(prevCard);
    pl->setContentsMargins(16, 14, 16, 14);
    pl->addWidget(Theme::makeSectionTitle("Preview (first 200 rows of the file, raw values)"));
    previewTable_ = new QTableWidget;
    previewTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    previewTable_->setAlternatingRowColors(true);
    previewTable_->setShowGrid(false);
    previewTable_->verticalHeader()->setDefaultSectionSize(30);
    pl->addWidget(previewTable_);
    right->addWidget(prevCard, 1);
    root->addLayout(right, 1);

    connect(browseBtn_, &QPushButton::clicked, this, &DatasetPage::browse);
    connect(demoBtn_, &QPushButton::clicked, this, &DatasetPage::createDemo);
    connect(loadBtn_, &QPushButton::clicked, this, &DatasetPage::loadDataset);
    connect(labelCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &DatasetPage::onLabelColumnChanged);
    connect(headerCheck_, &QCheckBox::clicked, this, &DatasetPage::onHeaderToggled);
    connect(engine_, &DetectionEngine::datasetChanged, this, &DatasetPage::showInfo);
    showInfo();
}

DatasetPage::~DatasetPage()
{
    if (loader_) loader_->cancel();
    if (thread_) { thread_->quit(); thread_->wait(); }
}

void DatasetPage::setBusy(bool busy)
{
    browseBtn_->setEnabled(!busy);
    demoBtn_->setEnabled(!busy);
    loadBtn_->setEnabled(!busy && analysis_.ok() && !path_.isEmpty());
    if (!busy) progress_->setValue(0);
}

void DatasetPage::browse()
{
    const QString start = path_.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) : path_;
    const QString file = QFileDialog::getOpenFileName(this, "Select network traffic dataset", start,
                                                      "CSV / text files (*.csv *.txt *.tsv);;All files (*)");
    if (!file.isEmpty()) openFile(file);
}

void DatasetPage::createDemo()
{
    const QString def = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/DEMO_synthetic_traffic.csv";
    const QString file = QFileDialog::getSaveFileName(this, "Save synthetic demonstration dataset", def, "CSV files (*.csv)");
    if (file.isEmpty()) return;
    QString err;
    if (!DemoData::generate(file, 20000, &err)) {
        QMessageBox::warning(this, "Demo data", "Could not create the file:\n" + err);
        return;
    }
    openFile(file);
    statusLabel_->setText("Demo file created (20,000 SYNTHETIC records - not real network traffic). Click 'Load Dataset'.");
}

void DatasetPage::openFile(const QString& path)
{
    path_ = path;
    pathEdit_->setText(path);
    analysis_ = Dataset::analyzeFile(path, -1);
    if (!analysis_.ok()) {
        QMessageBox::warning(this, "Dataset", analysis_.error);
        statusLabel_->setText(analysis_.error);
        loadBtn_->setEnabled(false);
        return;
    }
    applyAnalysis();
}

void DatasetPage::onHeaderToggled()
{
    if (path_.isEmpty()) return;
    analysis_ = Dataset::analyzeFile(path_, headerCheck_->isChecked() ? 1 : 0);
    if (analysis_.ok()) applyAnalysis();
}

void DatasetPage::applyAnalysis()
{
    headerCheck_->blockSignals(true);
    headerCheck_->setChecked(analysis_.hasHeader);
    headerCheck_->blockSignals(false);
    delimiterLabel_->setText(QString("Delimiter detected: <b>%1</b> &nbsp; Columns: <b>%2</b>")
                                 .arg(analysis_.delimiter == QChar('\t') ? QString("TAB") : QString(analysis_.delimiter))
                                 .arg(analysis_.columnNames.size()));
    delimiterLabel_->setTextFormat(Qt::RichText);

    labelCombo_->blockSignals(true);
    labelCombo_->clear();
    labelCombo_->addItem("(None - dataset has no labels)", -1);
    for (int c = 0; c < analysis_.columnNames.size(); ++c) labelCombo_->addItem(analysis_.columnNames[c], c);
    labelCombo_->setCurrentIndex(analysis_.suggestedLabelColumn + 1);
    labelCombo_->blockSignals(false);
    previousLabelColumn_ = -1;

    featureList_->clear();
    for (int c = 0; c < analysis_.columnNames.size(); ++c) {
        auto* item = new QListWidgetItem(QString("%1   [%2]").arg(analysis_.columnNames[c],
                                         analysis_.numericColumn[c] ? "numeric" : "text"));
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(analysis_.defaultUseAsFeature[c] ? Qt::Checked : Qt::Unchecked);
        item->setData(Qt::UserRole, c);
        featureList_->addItem(item);
    }
    onLabelColumnChanged();
    fillPreview();
    loadBtn_->setEnabled(true);
    statusLabel_->setText(QString("File analysed (%1 KB). Check the options, then click 'Load Dataset'.")
                              .arg(analysis_.fileSize / 1024));
}

void DatasetPage::onLabelColumnChanged()
{
    const int label = labelCombo_->currentData().toInt();
    // the label column can never be a feature
    if (previousLabelColumn_ >= 0 && previousLabelColumn_ < featureList_->count()) {
        QListWidgetItem* prev = featureList_->item(previousLabelColumn_);
        prev->setFlags(prev->flags() | Qt::ItemIsEnabled);
        prev->setCheckState(analysis_.defaultUseAsFeature.value(previousLabelColumn_) ? Qt::Checked : Qt::Unchecked);
    }
    if (label >= 0 && label < featureList_->count()) {
        QListWidgetItem* it = featureList_->item(label);
        it->setCheckState(Qt::Unchecked);
        it->setFlags(it->flags() & ~Qt::ItemIsEnabled);
    }
    previousLabelColumn_ = label;
}

void DatasetPage::fillPreview()
{
    const int cols = analysis_.columnNames.size();
    previewTable_->clear();
    previewTable_->setColumnCount(cols);
    previewTable_->setRowCount(analysis_.previewRows.size());
    previewTable_->setHorizontalHeaderLabels(analysis_.columnNames);
    for (int r = 0; r < analysis_.previewRows.size(); ++r)
        for (int c = 0; c < cols; ++c)
            previewTable_->setItem(r, c, new QTableWidgetItem(analysis_.previewRows[r].value(c)));
    previewTable_->resizeColumnsToContents();
}

void DatasetPage::loadDataset()
{
    if (!analysis_.ok() || thread_) return;

    LoadOptions opt;
    opt.path = path_;
    opt.delimiter = analysis_.delimiter;
    opt.hasHeader = headerCheck_->isChecked();
    opt.columnNames = analysis_.columnNames;
    opt.numericColumn = analysis_.numericColumn;
    opt.labelColumn = labelCombo_->currentData().toInt();
    opt.maxRows = maxRowsSpin_->value();
    opt.useAsFeature = QVector<bool>(analysis_.columnNames.size(), false);
    for (int i = 0; i < featureList_->count(); ++i) {
        const QListWidgetItem* it = featureList_->item(i);
        opt.useAsFeature[it->data(Qt::UserRole).toInt()] = (it->checkState() == Qt::Checked);
    }
    for (const QString& s : normalEdit_->text().split(',', Qt::SkipEmptyParts)) opt.normalLabels.insert(s.trimmed().toLower());
    if (opt.labelColumn >= 0 && opt.normalLabels.isEmpty()) {
        QMessageBox::information(this, "Dataset", "Please enter at least one label value that means NORMAL.");
        return;
    }
    if (engine_->state() == EngineState::Running || engine_->state() == EngineState::Paused) engine_->stop();

    setBusy(true);
    progress_->setValue(0);
    statusLabel_->setText("Loading in the background...");

    thread_ = new QThread;
    loader_ = new DatasetLoader(opt);
    loader_->moveToThread(thread_);
    DatasetLoader* loader = loader_;
    QThread* thread = thread_;
    connect(thread, &QThread::started, loader, &DatasetLoader::run);
    connect(loader, &DatasetLoader::progress, this, [this](int percent, qint64 rows) {
        progress_->setValue(percent);
        statusLabel_->setText(QString("Loading... %1 records read").arg(QLocale().toString(rows)));
    });
    connect(loader, &DatasetLoader::finished, this, [this, loader, thread](bool ok, const QString& error) {
        std::shared_ptr<Dataset> ds = ok ? loader->result() : nullptr;
        thread->quit();
        setBusy(false);
        if (!ok) {
            statusLabel_->setText("Loading failed: " + error);
            QMessageBox::warning(this, "Dataset", error);
            return;
        }
        progress_->setValue(100);
        engine_->setDataset(ds);
        showInfo();
        statusLabel_->setText("Dataset loaded successfully. Go to 'Live Processing' to start detection.");
    });
    connect(thread, &QThread::finished, loader, &QObject::deleteLater);
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
}

void DatasetPage::showInfo()
{
    const auto& ds = engine_->dataset();
    if (!ds) {
        infoLabel_->setText("<span style='color:#8FA3BF'>No dataset loaded yet.</span>");
        warningLabel_->clear();
        return;
    }
    const QLocale loc;
    const ValidationReport& r = ds->report();
    QString classes;
    for (auto it = r.labelCounts.constBegin(); it != r.labelCounts.constEnd(); ++it)
        classes += QString("%1: %2 &nbsp; ").arg(it.key().toHtmlEscaped(), loc.toString(it.value()));
    QStringList names;
    for (const FeatureInfo& f : ds->features()) names << f.name;

    QString html = QString(
        "<table cellspacing='4'>"
        "<tr><td style='color:#8FA3BF'>File</td><td><b>%1</b></td></tr>"
        "<tr><td style='color:#8FA3BF'>Total records</td><td><b>%2</b></td></tr>"
        "<tr><td style='color:#8FA3BF'>Columns / features used</td><td><b>%3</b> / <b>%4</b></td></tr>"
        "<tr><td style='color:#8FA3BF'>Label column</td><td><b>%5</b></td></tr>"
        "<tr><td style='color:#8FA3BF'>Normal / suspicious (ground truth)</td><td><b>%6</b> / <b>%7</b></td></tr>"
        "<tr><td style='color:#8FA3BF'>Missing / invalid values</td><td><b>%8</b> / <b>%9</b></td></tr>"
        "<tr><td style='color:#8FA3BF'>Skipped (malformed) rows</td><td><b>%10</b></td></tr>"
        "<tr><td style='color:#8FA3BF' valign='top'>Label values</td><td>%11</td></tr>"
        "<tr><td style='color:#8FA3BF' valign='top'>Feature columns</td><td>%12</td></tr></table>")
        .arg(ds->fileName().toHtmlEscaped(), loc.toString(ds->size()))
        .arg(ds->totalColumns()).arg(ds->featureCount())
        .arg(ds->labelColumnName().isEmpty() ? QString("none") : ds->labelColumnName().toHtmlEscaped())
        .arg(loc.toString(r.normalRows), loc.toString(r.suspiciousRows))
        .arg(loc.toString(r.missingValues), loc.toString(r.invalidValues))
        .arg(loc.toString(r.malformedRows))
        .arg(classes.isEmpty() ? QString("-") : classes, names.join(", ").toHtmlEscaped());
    infoLabel_->setText(html);

    QString warn;
    for (const QString& w : r.warnings) warn += QString("<span style='color:#F59E0B'>&#9888; %1</span><br>").arg(w.toHtmlEscaped());
    if (warn.isEmpty()) warn = "<span style='color:#22C55E'>&#10003; Validation passed: no problems found.</span>";
    warningLabel_->setText(warn);
}

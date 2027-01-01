
#include "DatasetPage.h"

#include "DatasetLoader.h"
#include "DemoData.h"
#include "IconFactory.h"
#include "Theme.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QComboBox>
#include <QPushButton>
#include "AppSettings.h"
#include <QProgressBar>
#include <QPushButton>
#include <QStandardPaths>
#include <QTableWidget>
#include <QThread>
#include <QVBoxLayout>
#include <QAbstractItemView>
#include <QColor>
#include <QDir>
#include <QListWidgetItem>
#include <QSet>
#include <QVector>
#include <memory>

namespace {

QString formattedFileSize(qint64 bytes)
{
    if (bytes < 1024)
        return QString("%1 Bytes").arg(bytes);

    if (bytes < 1024 * 1024)
        return QString("%1 KB").arg(bytes / 1024.0, 0, 'f', 2);

    if (bytes < 1024LL * 1024 * 1024)
        return QString("%1 MB").arg(
            bytes / (1024.0 * 1024.0), 0, 'f', 2);

    return QString("%1 GB").arg(
        bytes / (1024.0 * 1024.0 * 1024.0), 0, 'f', 2);
}

} // namespace


DatasetPage::DatasetPage(DetectionEngine* engine, QWidget* parent)
    : QWidget(parent),
      engine_(engine)
{
    // Main layout
    auto* root = new QHBoxLayout(this);

    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(16);


    // =====================================================
    // LEFT SIDE
    // =====================================================

    auto* left = new QVBoxLayout;

    left->setSpacing(14);


    // ---------------- Select Dataset Card ----------------

    auto* selectCard = Theme::makeCard();

    auto* selectLayout = new QVBoxLayout(selectCard);

    selectLayout->setContentsMargins(16, 14, 16, 14);
    selectLayout->setSpacing(12);

    selectLayout->addWidget(
        Theme::makeSectionTitle("1. Select Dataset")
    );

    pathEdit_ = new QLineEdit;

    pathEdit_->setReadOnly(true);
    pathEdit_->setPlaceholderText("No dataset selected");

    selectLayout->addWidget(pathEdit_);


    auto* buttonRow = new QHBoxLayout;

    buttonRow->setSpacing(8);

    browseBtn_ = Theme::makeButton(
        "Browse CSV",
        IconFactory::make(
            IconFactory::Icon::Folder,
            Theme::TextPrimary
        ),
        "primary"
    );

    demoBtn_ = Theme::makeButton(
        "Demo Data",
        IconFactory::make(
            IconFactory::Icon::Flask,
            Theme::TextPrimary
        ),
        ""
    );

    demoBtn_->setToolTip(
        "Creates a synthetic demonstration CSV dataset."
    );

    buttonRow->addWidget(browseBtn_);
    buttonRow->addWidget(demoBtn_);

    selectLayout->addLayout(buttonRow);

    selectLayout->addWidget(
        Theme::makeMutedLabel(
            "Select an existing CSV file or create synthetic demo data."
        )
    );

    left->addWidget(selectCard);


    // ---------------- Load Dataset Card ----------------

    auto* loadCard = Theme::makeCard();

    auto* loadLayout = new QVBoxLayout(loadCard);

    loadLayout->setContentsMargins(16, 14, 16, 14);
    loadLayout->setSpacing(10);

    loadLayout->addWidget(
        Theme::makeSectionTitle("2. Load Dataset")
    );

    loadBtn_ = Theme::makeButton(
        "Load Dataset",
        IconFactory::make(
            IconFactory::Icon::Download,
            QColor("#041018")
        ),
        "primary"
    );

    loadBtn_->setEnabled(false);

    progress_ = new QProgressBar;

    progress_->setRange(0, 100);
    progress_->setValue(0);

    statusLabel_ = Theme::makeMutedLabel(
        "Select a CSV file to begin."
    );

    statusLabel_->setWordWrap(true);

    loadLayout->addWidget(loadBtn_);
    loadLayout->addWidget(progress_);
    loadLayout->addWidget(statusLabel_);

    left->addWidget(loadCard);

    left->addStretch();


    auto* leftWrap = new QWidget;

    leftWrap->setLayout(left);
    leftWrap->setFixedWidth(330);

    root->addWidget(leftWrap);


    // =====================================================
    // RIGHT SIDE
    // =====================================================

    auto* right = new QVBoxLayout;

    right->setSpacing(14);


    // ---------------- Dataset Information Card ----------------

    auto* infoCard = Theme::makeCard();

    auto* infoLayout = new QVBoxLayout(infoCard);

    infoLayout->setContentsMargins(16, 14, 16, 14);
    infoLayout->setSpacing(8);

    infoLayout->addWidget(
        Theme::makeSectionTitle("Dataset Information")
    );

    infoLabel_ = new QLabel;

    infoLabel_->setTextFormat(Qt::RichText);
    infoLabel_->setWordWrap(true);

    infoLabel_->setMinimumHeight(90);

    infoLayout->addWidget(infoLabel_);

    right->addWidget(infoCard);


    // ---------------- Preview Card ----------------

    auto* previewCard = Theme::makeCard();

    auto* previewLayout = new QVBoxLayout(previewCard);

    previewLayout->setContentsMargins(16, 14, 16, 14);
    previewLayout->setSpacing(10);

    previewLayout->addWidget(
        Theme::makeSectionTitle("Preview")
    );

    previewTable_ = new QTableWidget;

    previewTable_->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );

    previewTable_->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );

    previewTable_->setSelectionMode(
        QAbstractItemView::SingleSelection
    );

    previewTable_->setAlternatingRowColors(true);
    previewTable_->setShowGrid(false);

    previewTable_->verticalHeader()->setDefaultSectionSize(30);
    previewTable_->verticalHeader()->setVisible(false);

    previewTable_->horizontalHeader()->setStretchLastSection(true);
    previewTable_->horizontalHeader()->setSectionResizeMode(
        QHeaderView::ResizeToContents
    );

    previewLayout->addWidget(previewTable_);

    right->addWidget(previewCard, 1);

    root->addLayout(right, 1);


    // =====================================================
    // CONNECTIONS
    // =====================================================

    auto* extra = new QHBoxLayout;
    extra->addWidget(new QLabel("Label column:"));
    labelCombo_ = new QComboBox;
    labelCombo_->setMinimumWidth(180);
    extra->addWidget(labelCombo_);
    auto* newBtn = Theme::makeButton("Prepare for New Scan", QIcon(), "warning");
    loadLayout->insertLayout(1, extra);
    left->addWidget(newBtn);
    left->addStretch();
    connect(newBtn, &QPushButton::clicked, this, &DatasetPage::newScan);

    connect(
        browseBtn_,
        &QPushButton::clicked,
        this,
        &DatasetPage::browse
    );

    connect(
        demoBtn_,
        &QPushButton::clicked,
        this,
        &DatasetPage::createDemo
    );

    connect(
        loadBtn_,
        &QPushButton::clicked,
        this,
        &DatasetPage::loadDataset
    );

    connect(
        engine_,
        &DetectionEngine::datasetChanged,
        this,
        &DatasetPage::showInfo
    );

    showInfo();
}


DatasetPage::~DatasetPage()
{
    if (loader_)
        loader_->cancel();

    if (thread_) {
        thread_->quit();
        thread_->wait();
    }
}


// =========================================================
// BUSY STATE
// =========================================================

void DatasetPage::setBusy(bool busy)
{
    browseBtn_->setEnabled(!busy);
    demoBtn_->setEnabled(!busy);

    loadBtn_->setEnabled(
        !busy && analysis_.ok() && !path_.isEmpty()
    );

    if (!busy)
        progress_->setValue(0);
}


// =========================================================
// BROWSE CSV
// =========================================================

void DatasetPage::browse()
{
    QString start;

    if (path_.isEmpty()) {
        start = QStandardPaths::writableLocation(
            QStandardPaths::DocumentsLocation
        );
    }
    else {
        start = QFileInfo(path_).absolutePath();
    }

    const QString file = QFileDialog::getOpenFileName(
        this,
        "Select Network Traffic Dataset",
        start,
        "CSV / Text Files (*.csv *.txt *.tsv);;All Files (*)"
    );

    if (!file.isEmpty())
        openFile(file);
}


// =========================================================
// CREATE DEMO DATA
// =========================================================

void DatasetPage::createDemo()
{
    const QString def =
        QStandardPaths::writableLocation(
            QStandardPaths::DocumentsLocation
        ) + "/DEMO_synthetic_traffic.csv";

    const QString file = QFileDialog::getSaveFileName(
        this,
        "Save Synthetic Demonstration Dataset",
        def,
        "CSV Files (*.csv)"
    );

    if (file.isEmpty())
        return;

    QString error;

    if (!DemoData::generate(file, 20000, &error)) {

        QMessageBox::warning(
            this,
            "Demo Data",
            "Could not create the file:\n" + error
        );

        return;
    }

    openFile(file);

    statusLabel_->setText(
        "Demo dataset created successfully. "
        "20,000 synthetic records are ready to load."
    );
}


// =========================================================
// OPEN AND ANALYZE FILE
// =========================================================

void DatasetPage::openFile(const QString& path)
{
    path_ = path;

    pathEdit_->setText(path);

    analysis_ = Dataset::analyzeFile(path_, AppSettings::prefs().headerMode);

    if (!analysis_.ok()) {

        QMessageBox::warning(
            this,
            "Dataset Error",
            analysis_.error
        );

        statusLabel_->setText(analysis_.error);

        loadBtn_->setEnabled(false);

        previewTable_->clear();
        previewTable_->setRowCount(0);
        previewTable_->setColumnCount(0);

        return;
    }

    applyAnalysis();
}


// =========================================================
// APPLY FILE ANALYSIS
// =========================================================

void DatasetPage::applyAnalysis()
{
    fillPreview();
    labelCombo_->clear();
    labelCombo_->addItem("No label column", -1);
    for (int c = 0; c < analysis_.columnNames.size(); ++c) labelCombo_->addItem(analysis_.columnNames[c], c);
    labelCombo_->setCurrentIndex(analysis_.suggestedLabelColumn + 1);

    loadBtn_->setEnabled(true);

    statusLabel_->setText(
        QString(
            "Dataset analyzed successfully. "
            "%1 columns detected. Ready to load."
        ).arg(analysis_.columnNames.size())
    );
}


// =========================================================
// FILL PREVIEW TABLE
// =========================================================

void DatasetPage::fillPreview()
{
    const int columns = analysis_.columnNames.size();

    previewTable_->clear();

    previewTable_->setColumnCount(columns);

    previewTable_->setRowCount(
        analysis_.previewRows.size()
    );

    previewTable_->setHorizontalHeaderLabels(
        analysis_.columnNames
    );

    for (int row = 0;
         row < analysis_.previewRows.size();
         ++row) {

        for (int col = 0; col < columns; ++col) {

            auto* item = new QTableWidgetItem(
                analysis_.previewRows[row].value(col)
            );

            previewTable_->setItem(row, col, item);
        }
    }

    previewTable_->resizeColumnsToContents();
}


// =========================================================
// LOAD DATASET
// =========================================================

void DatasetPage::loadDataset()
{
    if (!analysis_.ok() || path_.isEmpty() || thread_)
        return;


    // Use automatic analysis settings.
    LoadOptions options;

    options.path = path_;

    options.delimiter = analysis_.delimiter;

    options.hasHeader = analysis_.hasHeader;

    options.columnNames = analysis_.columnNames;

    options.numericColumn = analysis_.numericColumn;


    // Use the suggested label column.
    options.labelColumn = labelCombo_->currentData().toInt();


    // Default maximum records.
    options.maxRows = AppSettings::prefs().maxRows;


    // Use automatically selected feature columns.
    options.useAsFeature = analysis_.defaultUseAsFeature;
    for (int c = 0; c < options.useAsFeature.size(); ++c)
        if (c != analysis_.suggestedLabelColumn && c == options.labelColumn) options.useAsFeature[c] = false;


    // Default normal traffic labels.
    options.normalLabels.insert("normal");
    options.normalLabels.insert("benign");
    options.normalLabels.insert("0");


    // Stop previous detection if running.
    if (
        engine_->state() == EngineState::Running ||
        engine_->state() == EngineState::Paused
    ) {
        engine_->stop();
    }


    setBusy(true);

    progress_->setValue(0);

    statusLabel_->setText(
        "Loading dataset in the background..."
    );


    // Create worker thread.
    thread_ = new QThread;

    loader_ = new DatasetLoader(options);

    loader_->moveToThread(thread_);

    DatasetLoader* loader = loader_;
    QThread* thread = thread_;


    connect(
        thread,
        &QThread::started,
        loader,
        &DatasetLoader::run
    );


    // Loading progress.
    connect(
        loader,
        &DatasetLoader::progress,
        this,
        [this](int percent, qint64 rows) {

            progress_->setValue(percent);

            statusLabel_->setText(
                QString("Loading... %1 records read")
                    .arg(QLocale().toString(rows))
            );
        }
    );


    // Loading completed.
    connect(
        loader,
        &DatasetLoader::finished,
        this,
        [this, loader, thread](
            bool success,
            const QString& error
        ) {

            std::shared_ptr<Dataset> dataset =
                success ? loader->result() : nullptr;

            thread->quit();

            setBusy(false);


            if (!success) {

                statusLabel_->setText(
                    "Loading failed: " + error
                );

                QMessageBox::warning(
                    this,
                    "Dataset Loading Error",
                    error
                );

                return;
            }


            progress_->setValue(100);

            engine_->setDataset(dataset);

            showInfo();

            statusLabel_->setText(
                "Dataset loaded successfully. "
                "Go to CSV Processing to start dataset analysis."
            );
        }
    );


    connect(
        thread,
        &QThread::finished,
        loader,
        &QObject::deleteLater
    );

    connect(
        thread,
        &QThread::finished,
        thread,
        &QObject::deleteLater
    );


    thread->start();
}


void DatasetPage::newScan()
{
    if (thread_) return;
    if (AppSettings::prefs().confirmReset && QMessageBox::question(this, "Prepare for New Scan",
            "This saves the current results to Records, then clears the active model, statistics, alert queue "
            "and loaded dataset. Export a PDF from Reports first if you need one. Saved history is not deleted.\n\nContinue?")
            != QMessageBox::Yes)
        return;
    engine_->stop();               // a running or paused scan is saved to history
    engine_->setDataset(nullptr);
    analysis_ = FileAnalysis();
    path_.clear();
    pathEdit_->clear();
    labelCombo_->clear();
    previewTable_->clear();
    previewTable_->setRowCount(0);
    previewTable_->setColumnCount(0);
    progress_->setValue(0);
    loadBtn_->setEnabled(false);
    statusLabel_->setText("Ready for a new dataset.");
    showInfo();
}

// =========================================================
// DATASET INFORMATION
// =========================================================

void DatasetPage::showInfo()
{
    const auto& dataset = engine_->dataset();

    if (!dataset) {

        infoLabel_->setText(
            "<span style='color:#8FA3BF;'>"
            "No dataset loaded yet."
            "</span>"
        );

        return;
    }


    const QLocale locale;

    const QFileInfo fileInfo(dataset->filePath());

    const QString name =
        dataset->fileName().toHtmlEscaped();

    const QString size =
        formattedFileSize(fileInfo.size());

    const QString rows =
        locale.toString(dataset->size());

    const QString columns =
        locale.toString(dataset->totalColumns());


    const QString html = QString(

        "<table cellspacing='8'>"

        "<tr>"
        "<td style='color:#8FA3BF;'>Name</td>"
        "<td><b>%1</b></td>"
        "</tr>"

        "<tr>"
        "<td style='color:#8FA3BF;'>Size</td>"
        "<td><b>%2</b></td>"
        "</tr>"

        "<tr>"
        "<td style='color:#8FA3BF;'>Rows</td>"
        "<td><b>%3</b></td>"
        "</tr>"

        "<tr>"
        "<td style='color:#8FA3BF;'>Columns</td>"
        "<td><b>%4</b></td>"
        "</tr>"

        "</table>"

    ).arg(name, size, rows, columns);


    infoLabel_->setText(html);
}

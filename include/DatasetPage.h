// DatasetPage.h - Module B: choose, inspect, validate and load a CSV dataset.
#pragma once
#include "Dataset.h"
#include "DetectionEngine.h"
#include <QPointer>
#include <QWidget>

class DatasetLoader;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QProgressBar;
class QPushButton;
class QSpinBox;
class QTableWidget;
class QThread;

class DatasetPage : public QWidget {
    Q_OBJECT
public:
    explicit DatasetPage(DetectionEngine* engine, QWidget* parent = nullptr);
    ~DatasetPage() override;
    void showInfo(); // refresh info panel from the engine's dataset

private slots:
    void browse();
    void createDemo();
    void loadDataset();
    void onLabelColumnChanged();
    void onHeaderToggled();

private:
    void openFile(const QString& path);
    void applyAnalysis();
    void fillPreview();
    void setBusy(bool busy);

    DetectionEngine* engine_;
    FileAnalysis analysis_;
    QString path_;
    int previousLabelColumn_ = -1;

    QLineEdit* pathEdit_;
    QCheckBox* headerCheck_;
    QLabel* delimiterLabel_;
    QComboBox* labelCombo_;
    QLineEdit* normalEdit_;
    QSpinBox* maxRowsSpin_;
    QListWidget* featureList_;
    QPushButton *browseBtn_, *demoBtn_, *loadBtn_;
    QProgressBar* progress_;
    QLabel* statusLabel_;
    QLabel* infoLabel_;
    QLabel* warningLabel_;
    QTableWidget* previewTable_;

    QPointer<QThread> thread_;
    QPointer<DatasetLoader> loader_;
};

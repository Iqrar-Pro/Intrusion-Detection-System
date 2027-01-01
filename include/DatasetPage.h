
// DatasetPage.h - Simplified Dataset Manager
#pragma once

#include "Dataset.h"
#include "DetectionEngine.h"

#include <QPointer>
#include <QWidget>

class DatasetLoader;
class QComboBox;
class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;
class QTableWidget;
class QThread;

class DatasetPage : public QWidget {
    Q_OBJECT

public:
    explicit DatasetPage(DetectionEngine* engine, QWidget* parent = nullptr);
    ~DatasetPage() override;

    void showInfo();

private slots:
    void browse();
    void createDemo();
    void loadDataset();
    void newScan();

private:
    void openFile(const QString& path);
    void applyAnalysis();
    void fillPreview();
    void setBusy(bool busy);

    DetectionEngine* engine_;

    FileAnalysis analysis_;
    QString path_;

    QLineEdit* pathEdit_;
    QComboBox* labelCombo_;

    QPushButton* browseBtn_;
    QPushButton* demoBtn_;
    QPushButton* loadBtn_;

    QProgressBar* progress_;
    QLabel* statusLabel_;
    QLabel* infoLabel_;

    QTableWidget* previewTable_;

    QPointer<QThread> thread_;
    QPointer<DatasetLoader> loader_;
};

// ResultsPage.h - Module F: detection results with search, filter and sort.
#pragma once
#include "DetectionEngine.h"
#include <QWidget>

class DetectionFilterProxy;
class DetectionTableModel;
class QComboBox;
class QLabel;
class QLineEdit;
class QTableView;
class QTimer;

class ResultsPage : public QWidget {
    Q_OBJECT
public:
    explicit ResultsPage(DetectionEngine* engine, QWidget* parent = nullptr);
    void setSearchText(const QString& text);
protected:
    void showEvent(QShowEvent*) override;
private slots:
    void refresh();
    void onFilterChanged();
private:
    DetectionEngine* engine_;
    DetectionTableModel* model_;
    DetectionFilterProxy* proxy_;
    QTableView* view_;
    QLineEdit* search_;
    QComboBox* filter_;
    QLabel* countLabel_;
    QTimer* timer_;
};

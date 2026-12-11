// AlertsPage.h - Module E GUI: heap-based priority queue + alert history.
#pragma once
#include "DetectionEngine.h"
#include <QWidget>

class AlertFilterProxy;
class AlertTableModel;
class QComboBox;
class QLabel;
class QLineEdit;
class QTableView;
class QTableWidget;
class QTimer;
class StatCard;

class AlertsPage : public QWidget {
    Q_OBJECT
public:
    explicit AlertsPage(DetectionEngine* engine, QWidget* parent = nullptr);
protected:
    void showEvent(QShowEvent*) override;
private slots:
    void refresh();
    void reviewHighest();
    void exportCsv();
    void onFilterChanged();
private:
    DetectionEngine* engine_;
    StatCard *cardPending_, *cardReviewed_, *cardCritical_, *cardHigh_;
    QTableWidget* queueTable_;
    QTableView* historyView_;
    AlertTableModel* model_;
    AlertFilterProxy* proxy_;
    QLineEdit* search_;
    QComboBox* levelFilter_;
    QLabel* historyCount_;
    QTimer* timer_;
};

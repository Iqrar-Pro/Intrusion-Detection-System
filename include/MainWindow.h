// MainWindow.h - sidebar navigation, top bar and the stacked pages.
#pragma once
#include "DetectionEngine.h"
#include <QMainWindow>

class QButtonGroup;
class QLabel;
class QLineEdit;
class QStackedWidget;
class QTimer;
class ResultsPage;
class DatasetPage;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
private slots:
    void navigate(int index);
    void updateStatus();
    void onGlobalSearch();
private:
    QWidget* wrapInScroll(QWidget* page);
    void setPill(QLabel* label, const QString& text, const QColor& color);

    DetectionEngine engine_;
    QStackedWidget* stack_;
    QButtonGroup* navGroup_;
    QLabel* pageTitle_;
    QLabel *systemPill_, *modelPill_, *datasetPill_;
    QLineEdit* globalSearch_;
    ResultsPage* resultsPage_;
    QStringList titles_;
    QTimer* statusTimer_;
};

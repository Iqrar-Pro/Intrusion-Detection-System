
#pragma once

#include "DetectionEngine.h"
#include <QMainWindow>

class QButtonGroup;
class QLabel;
class QStackedWidget;
class QTimer;
class ResultsPage;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void navigate(int index);
    void updateStatus();

private:
    QWidget* wrapInScroll(QWidget* page);

    void setPill(
        QLabel* label,
        const QString& text,
        const QColor& color
    );

    DetectionEngine engine_;

    QStackedWidget* stack_;
    QButtonGroup* navGroup_;

    QLabel* pageTitle_;

    QLabel* systemPill_;
    QLabel* modelPill_;
    QLabel* datasetPill_;

    ResultsPage* resultsPage_;

    QStringList titles_;

    QTimer* statusTimer_;
};

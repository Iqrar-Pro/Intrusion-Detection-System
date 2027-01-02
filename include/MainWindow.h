
#pragma once

#include "DetectionEngine.h"

#include <QMainWindow>
#include <QObject>
#include <QStringList>

class QButtonGroup;
class QLabel;
class QStackedWidget;
class QCloseEvent;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

    void navigate(int index);
    int pageCount() const;

    DetectionEngine& engine()
    {
        return engine_;
    }

protected:
    void closeEvent(QCloseEvent* e) override;

private:
    void updateStatus();
    void applyAppearance();
    void saveScan();

    DetectionEngine engine_;

    QStackedWidget* stack_;
    QButtonGroup* navGroup_;
    QWidget* top_;

    QLabel *pageTitle_,
           *systemPill_,
           *modelPill_,
           *datasetPill_,
           *riskPill_;

    QStringList titles_;
};

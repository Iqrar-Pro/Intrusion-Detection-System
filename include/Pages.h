// Reports and Records (scan history) pages.
#pragma once
#include "DetectionEngine.h"
#include <QJsonArray>
#include <QWidget>
class QTableWidget;
class QTextBrowser;

class ReportsPage : public QWidget {
public:
    explicit ReportsPage(DetectionEngine* engine);
protected:
    void showEvent(QShowEvent*) override;
private:
    void refresh();
    DetectionEngine* engine_;
    QTextBrowser* view_;
};

class RecordsPage : public QWidget {
public:
    RecordsPage();
    void refresh();
protected:
    void showEvent(QShowEvent*) override;
private:
    QJsonObject selected() const;
    QTableWidget* table_;
    QTextBrowser* view_;
    QJsonArray all_;
};

void downloadPdf(QWidget* parent, const QJsonObject& scan);

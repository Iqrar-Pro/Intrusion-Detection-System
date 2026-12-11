// ResultsModel.h - table models (virtual, fast for 100k+ rows) and filter proxies.
#pragma once
#include "DetectionEngine.h"
#include <QAbstractTableModel>
#include <QSortFilterProxyModel>

// ---- Detection results (one row per processed record) -------------------------
class DetectionTableModel : public QAbstractTableModel {
    Q_OBJECT
public:
    explicit DetectionTableModel(const DetectionEngine* engine, QObject* parent = nullptr);
    int rowCount(const QModelIndex& parent = QModelIndex()) const override { return parent.isValid() ? 0 : shown_; }
    int columnCount(const QModelIndex& parent = QModelIndex()) const override { return parent.isValid() ? 0 : 6; }
    QVariant data(const QModelIndex& index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;
    void refresh();      // pick up newly processed records
    void reset();        // engine was reset
    const Detection& detectionAt(int row) const { return engine_->detections()[static_cast<size_t>(row)]; }
private:
    const DetectionEngine* engine_;
    int shown_ = 0;
};

class DetectionFilterProxy : public QSortFilterProxyModel {
    Q_OBJECT
public:
    enum Mode { All, Suspicious, Normal, Critical, High, Medium, Low, Misclassified };
    explicit DetectionFilterProxy(QObject* parent = nullptr);
    void setMode(Mode m) { mode_ = m; invalidateFilter(); }
    void setSearchText(const QString& t) { text_ = t.trimmed(); invalidateFilter(); }
protected:
    bool filterAcceptsRow(int row, const QModelIndex& parent) const override;
private:
    Mode mode_ = All;
    QString text_;
};

// ---- Alert history ---------------------------------------------------------------
class AlertTableModel : public QAbstractTableModel {
    Q_OBJECT
public:
    explicit AlertTableModel(const DetectionEngine* engine, QObject* parent = nullptr);
    int rowCount(const QModelIndex& parent = QModelIndex()) const override { return parent.isValid() ? 0 : shown_; }
    int columnCount(const QModelIndex& parent = QModelIndex()) const override { return parent.isValid() ? 0 : 7; }
    QVariant data(const QModelIndex& index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;
    void refresh();
    void reset();
    const Alert& alertAt(int row) const { return engine_->alerts().history()[static_cast<size_t>(row)]; }
private:
    const DetectionEngine* engine_;
    int shown_ = 0;
};

class AlertFilterProxy : public QSortFilterProxyModel {
    Q_OBJECT
public:
    explicit AlertFilterProxy(QObject* parent = nullptr);
    void setLevel(int level) { level_ = level; invalidateFilter(); }      // -1 = all
    void setSearchText(const QString& t) { text_ = t.trimmed(); invalidateFilter(); }
protected:
    bool filterAcceptsRow(int row, const QModelIndex& parent) const override;
private:
    int level_ = -1;
    QString text_;
};

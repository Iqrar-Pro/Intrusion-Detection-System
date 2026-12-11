// DatasetLoader.h - loads a CSV file on a background thread so the GUI never freezes.
#pragma once
#include "Dataset.h"
#include <QObject>
#include <atomic>
#include <memory>

class DatasetLoader : public QObject {
    Q_OBJECT
public:
    explicit DatasetLoader(const LoadOptions& options, QObject* parent = nullptr);
    std::shared_ptr<Dataset> result() const { return result_; }
    void cancel() { cancelled_ = true; }

public slots:
    void run();

signals:
    void progress(int percent, qint64 rows);
    void finished(bool ok, const QString& error);

private:
    LoadOptions options_;
    std::shared_ptr<Dataset> result_;
    std::atomic<bool> cancelled_{false};
};

// Dataset.h - Module B: dataset storage, CSV analysis and validation report.
#pragma once
#include <QChar>
#include <QList>
#include <QMap>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>
#include <cstdint>
#include <memory>
#include <vector>

// Describes one feature (column) that the model uses.
struct FeatureInfo {
    QString name;
    int sourceColumn = 0;
    bool nominal = false;        // true = text column converted to category numbers
    QStringList categories;      // category names (only for nominal features)
};

// Result of quickly scanning the first rows of a CSV file.
struct FileAnalysis {
    QString path;
    QString error;
    QChar delimiter = QChar(u',');
    bool hasHeader = true;
    qint64 fileSize = 0;
    QStringList columnNames;
    QVector<bool> numericColumn;
    QVector<bool> defaultUseAsFeature;
    int suggestedLabelColumn = -1;
    QList<QStringList> previewRows;
    bool ok() const { return error.isEmpty(); }
};

// Everything the loader needs to know (chosen by the user in the GUI).
struct LoadOptions {
    QString path;
    QChar delimiter = QChar(u',');
    bool hasHeader = true;
    QStringList columnNames;
    QVector<bool> numericColumn;
    QVector<bool> useAsFeature;
    int labelColumn = -1;                 // -1 = dataset has no labels
    QSet<QString> normalLabels;           // lower-case label values meaning "normal"
    qint64 maxRows = 500000;
};

// Data-quality information collected while loading.
struct ValidationReport {
    qint64 totalRows = 0;
    qint64 loadedRows = 0;
    qint64 malformedRows = 0;     // wrong number of columns
    qint64 missingValues = 0;     // empty / NA cells
    qint64 invalidValues = 0;     // text inside a numeric column, NaN, Infinity
    qint64 normalRows = 0;
    qint64 suspiciousRows = 0;
    qint64 unlabeledRows = 0;
    bool truncated = false;       // stopped at "max records"
    QMap<QString, qint64> labelCounts;
    QVector<qint64> missingPerFeature;
    QStringList warnings;
};

class Dataset {
public:
    // Reads the first rows of a CSV file to detect delimiter, header and column types.
    // headerMode: -1 = auto detect, 0 = no header, 1 = has header.
    static FileAnalysis analyzeFile(const QString& path, int headerMode = -1, int sampleRows = 2000);

    qint64 size() const { return rowCount_; }
    int featureCount() const { return static_cast<int>(features_.size()); }
    const std::vector<FeatureInfo>& features() const { return features_; }
    bool hasLabels() const { return hasLabels_; }

    // Pointer to the feature values of record i (featureCount() floats).
    const float* row(qint64 i) const { return data_.data() + static_cast<size_t>(i) * features_.size(); }
    // 0 = normal, 1 = suspicious, -1 = unknown (no label)
    int label(qint64 i) const { return labels_[static_cast<size_t>(i)]; }
    QString labelName(qint64 i) const;
    QString featureText(qint64 i, int featureIndex) const;

    const ValidationReport& report() const { return report_; }
    const QString& filePath() const { return filePath_; }
    QString fileName() const;
    const QString& labelColumnName() const { return labelColumnName_; }
    int totalColumns() const { return totalColumns_; }

private:
    friend class DatasetLoader;
    std::vector<FeatureInfo> features_;
    std::vector<float> data_;
    std::vector<int8_t> labels_;
    std::vector<uint16_t> labelNameIndex_;
    QStringList labelNames_;
    ValidationReport report_;
    QString filePath_;
    QString labelColumnName_;
    qint64 rowCount_ = 0;
    int totalColumns_ = 0;
    bool hasLabels_ = false;
};

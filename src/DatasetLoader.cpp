#include "DatasetLoader.h"
#include "CsvUtils.h"

#include <QFile>
#include <QHash>
#include <algorithm>
#include <limits>

DatasetLoader::DatasetLoader(const LoadOptions& options, QObject* parent)
    : QObject(parent), options_(options) {}

void DatasetLoader::run()
{
    QFile file(options_.path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        emit finished(false, "Cannot open the file: " + file.errorString());
        return;
    }

    auto ds = std::make_shared<Dataset>();
    ValidationReport& rep = ds->report_;
    const int ncols = static_cast<int>(options_.columnNames.size());

    // ---- decide which columns become model features
    std::vector<int> featureCols;
    for (int c = 0; c < ncols; ++c)
        if (c != options_.labelColumn && c < options_.useAsFeature.size() && options_.useAsFeature[c])
            featureCols.push_back(c);
    if (featureCols.empty()) {
        emit finished(false, "No feature columns are selected.");
        return;
    }
    const size_t F = featureCols.size();

    ds->filePath_ = options_.path;
    ds->totalColumns_ = ncols;
    ds->labelColumnName_ = options_.labelColumn >= 0 ? options_.columnNames[options_.labelColumn] : QString();
    ds->features_.resize(F);
    QVector<QHash<QString, int>> categoryIndex(static_cast<int>(F));
    for (size_t k = 0; k < F; ++k) {
        const int c = featureCols[k];
        ds->features_[k].name = options_.columnNames[c];
        ds->features_[k].sourceColumn = c;
        ds->features_[k].nominal = !options_.numericColumn[c];
    }
    rep.missingPerFeature = QVector<qint64>(static_cast<int>(F), 0);
    ds->data_.reserve(static_cast<size_t>(std::min<qint64>(options_.maxRows, 200000)) * F);

    QHash<QString, int> labelIndex;
    const bool useLabels = options_.labelColumn >= 0;
    const qint64 fileSize = std::max<qint64>(1, file.size());
    bool headerSkipped = !options_.hasHeader;
    const float maxFloat = 3.0e38f;

    while (!file.atEnd()) {
        if (cancelled_) { emit finished(false, "Loading was cancelled."); return; }

        QString line = QString::fromUtf8(file.readLine());
        while (line.endsWith(u'\n') || line.endsWith(u'\r')) line.chop(1);
        if (line.trimmed().isEmpty()) continue;
        if (!headerSkipped) { headerSkipped = true; continue; }

        if (rep.loadedRows >= options_.maxRows) { rep.truncated = true; break; }
        ++rep.totalRows;

        const QStringList cells = CsvUtils::splitLine(line, options_.delimiter);
        if (cells.size() != ncols) { ++rep.malformedRows; continue; }

        // ---- label
        int label = -1;
        QString labelText = QStringLiteral("(unlabeled)");
        if (useLabels) {
            labelText = cells[options_.labelColumn];
            if (labelText.isEmpty()) { labelText = QStringLiteral("(missing)"); ++rep.unlabeledRows; }
            else {
                label = options_.normalLabels.contains(labelText.toLower()) ? 0 : 1;
                if (label == 0) ++rep.normalRows; else ++rep.suspiciousRows;
            }
            if (!labelIndex.contains(labelText)) {
                if (labelIndex.size() >= 500) labelText = QStringLiteral("(other)");
                if (!labelIndex.contains(labelText)) {
                    labelIndex.insert(labelText, ds->labelNames_.size());
                    ds->labelNames_ << labelText;
                }
            }
            rep.labelCounts[labelText] += 1;
        }
        ds->labels_.push_back(static_cast<int8_t>(label));
        ds->labelNameIndex_.push_back(useLabels ? static_cast<uint16_t>(labelIndex.value(labelText)) : 0);

        // ---- features
        for (size_t k = 0; k < F; ++k) {
            const QString& cell = cells[featureCols[k]];
            float value = std::numeric_limits<float>::quiet_NaN();
            FeatureInfo& info = ds->features_[k];
            if (info.nominal) {
                QString name = cell.isEmpty() ? QStringLiteral("(missing)") : cell;
                if (cell.isEmpty()) { ++rep.missingValues; ++rep.missingPerFeature[static_cast<int>(k)]; }
                QHash<QString, int>& idx = categoryIndex[static_cast<int>(k)];
                auto it = idx.find(name);
                if (it == idx.end()) {
                    if (info.categories.size() >= 63) name = QStringLiteral("(other)");
                    it = idx.find(name);
                    if (it == idx.end()) {
                        it = idx.insert(name, info.categories.size());
                        info.categories << name;
                    }
                }
                value = static_cast<float>(it.value());
            } else {
                double d = 0;
                if (CsvUtils::isMissingToken(cell)) {
                    ++rep.missingValues; ++rep.missingPerFeature[static_cast<int>(k)];
                } else if (CsvUtils::parseNumber(cell, d)) {
                    value = static_cast<float>(std::max(-static_cast<double>(maxFloat),
                                                        std::min(static_cast<double>(maxFloat), d)));
                } else {
                    ++rep.invalidValues; ++rep.missingPerFeature[static_cast<int>(k)];
                }
            }
            ds->data_.push_back(value);
        }

        ++rep.loadedRows;
        if (rep.loadedRows % 5000 == 0)
            emit progress(static_cast<int>(std::min<qint64>(99, file.pos() * 100 / fileSize)), rep.loadedRows);
    }

    if (rep.loadedRows == 0) {
        emit finished(false, "No valid records could be read. Check the delimiter, header and column selection.");
        return;
    }

    ds->rowCount_ = rep.loadedRows;
    ds->hasLabels_ = useLabels && (rep.normalRows + rep.suspiciousRows) > 0;

    // ---- friendly warnings
    if (rep.malformedRows > 0)
        rep.warnings << QString("%1 row(s) skipped because the number of columns was wrong.").arg(rep.malformedRows);
    if (rep.missingValues > 0)
        rep.warnings << QString("%1 missing value(s) found (kept as 'missing' and ignored by the tree).").arg(rep.missingValues);
    if (rep.invalidValues > 0)
        rep.warnings << QString("%1 invalid numeric value(s) (text, NaN or Infinity) treated as missing.").arg(rep.invalidValues);
    if (rep.truncated)
        rep.warnings << "Loading stopped at the 'maximum records' limit.";
    if (!ds->hasLabels_)
        rep.warnings << "No usable labels: the model cannot learn and performance metrics are unavailable.";
    else if (rep.normalRows == 0 || rep.suspiciousRows == 0)
        rep.warnings << "Only one class exists in the labels. Check the 'normal label values' field.";

    result_ = ds;
    emit progress(100, rep.loadedRows);
    emit finished(true, QString());
}

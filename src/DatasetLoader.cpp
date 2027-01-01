
// DatasetLoader.cpp - Safe CSV loading and dataset validation.

#include "DatasetLoader.h"
#include "CsvUtils.h"

#include <QFile>
#include <QHash>
#include <algorithm>
#include <cmath>
#include <limits>

DatasetLoader::DatasetLoader(const LoadOptions& options, QObject* parent)
    : QObject(parent), options_(options)
{
}

void DatasetLoader::run()
{
    result_.reset();

    QFile file(options_.path);

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        emit finished(false, "Cannot open the file: " + file.errorString());
        return;
    }

    const int ncols = options_.columnNames.size();

    if (ncols <= 0) {
        emit finished(false, "No columns were detected in the dataset.");
        return;
    }

    if (options_.labelColumn < -1 || options_.labelColumn >= ncols) {
        emit finished(false, "Invalid label column selection.");
        return;
    }

    if (options_.maxRows <= 0) {
        emit finished(false, "Maximum records must be greater than zero.");
        return;
    }

    const qint64 fileSize = std::max<qint64>(1, file.size());

    auto ds = std::make_shared<Dataset>();
    ValidationReport& rep = ds->report_;

    // Normalize normal label values.
    QSet<QString> normalLabels;

    for (const QString& label : options_.normalLabels) {
        normalLabels.insert(label.trimmed().toLower());
    }

    // Select feature columns.
    std::vector<int> featureCols;

    for (int c = 0; c < ncols; ++c) {
        if (c == options_.labelColumn)
            continue;

        if (c < options_.useAsFeature.size() &&
            options_.useAsFeature[c]) {
            featureCols.push_back(c);
        }
    }

    if (featureCols.empty()) {
        emit finished(false, "No feature columns are selected.");
        return;
    }

    const size_t F = featureCols.size();

    ds->filePath_ = options_.path;
    ds->totalColumns_ = ncols;

    if (options_.labelColumn >= 0) {
        ds->labelColumnName_ =
            options_.columnNames.at(options_.labelColumn);
    }

    ds->features_.resize(F);

    QVector<QHash<QString, int>> categoryIndex(
        static_cast<int>(F));

    for (size_t k = 0; k < F; ++k) {
        const int c = featureCols[k];

        FeatureInfo& info = ds->features_[k];

        info.name = options_.columnNames.at(c);
        info.sourceColumn = c;

        info.nominal =
            c >= options_.numericColumn.size() ||
            !options_.numericColumn[c];
    }

    rep.missingPerFeature =
        QVector<qint64>(static_cast<int>(F), 0);

    // Estimate capacity from the actual file size. Reserve enough for a useful
    // first block, but cap the upfront allocation so very large CSV files do
    // not cause a sudden multi-gigabyte allocation. Vectors grow as needed.
    const qint64 estimatedRows = std::max<qint64>(4096, fileSize / 128);
    const qint64 reserveRows = std::min<qint64>(
        options_.maxRows, std::min<qint64>(estimatedRows, 250000));
    constexpr size_t MAX_INITIAL_FEATURE_VALUES = 8u * 1024u * 1024u;
    const size_t safeReserveRows = std::min<size_t>(
        static_cast<size_t>(reserveRows),
        std::max<size_t>(1, MAX_INITIAL_FEATURE_VALUES / std::max<size_t>(1, F)));

    ds->data_.reserve(safeReserveRows * F);

    ds->labels_.reserve(safeReserveRows);
    ds->labelNameIndex_.reserve(safeReserveRows);

    QHash<QString, int> labelIndex;

    const bool useLabels = options_.labelColumn >= 0;

    bool headerSkipped = !options_.hasHeader;

    const float maxFloat = 3.0e38f;

    // Read CSV records.
    while (!file.atEnd()) {

        if (cancelled_) {
            emit finished(false, "Loading was cancelled.");
            return;
        }

        QString line = QString::fromUtf8(file.readLine());

        while (line.endsWith(u'\n') || line.endsWith(u'\r'))
            line.chop(1);

        if (line.trimmed().isEmpty())
            continue;

        if (!headerSkipped) {
            headerSkipped = true;
            continue;
        }

        if (rep.loadedRows >= options_.maxRows) {
            rep.truncated = true;
            break;
        }

        ++rep.totalRows;

        const QStringList cells =
            CsvUtils::splitLine(line, options_.delimiter);

        if (cells.size() != ncols) {
            ++rep.malformedRows;
            continue;
        }

        // ---------------- LABEL PROCESSING ----------------

        int label = -1;

        QString labelText =
            QStringLiteral("(unlabeled)");

        if (useLabels) {

            labelText =
                cells.at(options_.labelColumn).trimmed();

            if (labelText.isEmpty() ||
                CsvUtils::isMissingToken(labelText)) {

                labelText = QStringLiteral("(missing)");
                ++rep.unlabeledRows;

            } else {

                const QString normalized =
                    labelText.toLower();

                label = normalLabels.contains(normalized)
                    ? 0
                    : 1;

                if (label == 0)
                    ++rep.normalRows;
                else
                    ++rep.suspiciousRows;
            }

            // Store label names safely.
            if (!labelIndex.contains(labelText)) {

                if (labelIndex.size() >= 500) {
                    labelText = QStringLiteral("(other)");
                }

                if (!labelIndex.contains(labelText)) {
                    const int newIndex =
                        ds->labelNames_.size();

                    labelIndex.insert(labelText, newIndex);
                    ds->labelNames_.append(labelText);
                }
            }

            rep.labelCounts[labelText] += 1;
        }

        ds->labels_.push_back(
            static_cast<int8_t>(label));

        ds->labelNameIndex_.push_back(
            useLabels
                ? static_cast<uint16_t>(labelIndex.value(labelText, 0))
                : 0
        );

        // ---------------- FEATURE PROCESSING ----------------

        for (size_t k = 0; k < F; ++k) {

            const int featureIndex = static_cast<int>(k);

            const QString cell =
                cells.at(featureCols[k]).trimmed();

            float value =
                std::numeric_limits<float>::quiet_NaN();

            FeatureInfo& info = ds->features_[k];

            // Nominal feature.
            if (info.nominal) {

                QString name = cell;

                if (CsvUtils::isMissingToken(cell)) {
                    name = QStringLiteral("(missing)");

                    ++rep.missingValues;
                    ++rep.missingPerFeature[featureIndex];
                }

                QHash<QString, int>& index =
                    categoryIndex[featureIndex];

                auto it = index.find(name);

                if (it == index.end()) {

                    if (info.categories.size() >= 63) {
                        name = QStringLiteral("(other)");
                    }

                    it = index.find(name);

                    if (it == index.end()) {
                        const int newIndex =
                            info.categories.size();

                        it = index.insert(name, newIndex);
                        info.categories.append(name);
                    }
                }

                value = static_cast<float>(it.value());
            }

            // Numeric feature.
            else {

                double number = 0.0;

                if (CsvUtils::isMissingToken(cell)) {

                    ++rep.missingValues;
                    ++rep.missingPerFeature[featureIndex];

                } else if (CsvUtils::parseNumber(cell, number)) {

                    if (std::isfinite(number)) {

                        number = std::max(
                            -static_cast<double>(maxFloat),
                            std::min(
                                static_cast<double>(maxFloat),
                                number
                            )
                        );

                        value = static_cast<float>(number);

                    } else {

                        ++rep.invalidValues;
                        ++rep.missingPerFeature[featureIndex];
                    }

                } else {

                    ++rep.invalidValues;
                    ++rep.missingPerFeature[featureIndex];
                }
            }

            ds->data_.push_back(value);
        }

        ++rep.loadedRows;

        if (rep.loadedRows % 5000 == 0) {

            const int percent = static_cast<int>(
                std::min<qint64>(
                    99,
                    file.pos() * 100 / fileSize
                )
            );

            emit progress(percent, rep.loadedRows);
        }
    }

    // ---------------- FINAL VALIDATION ----------------

    if (cancelled_) {
        emit finished(false, "Loading was cancelled.");
        return;
    }

    if (rep.loadedRows == 0) {
        emit finished(
            false,
            "No valid records could be read. Check the delimiter, header and column selection."
        );
        return;
    }

    ds->rowCount_ = rep.loadedRows;

    ds->hasLabels_ =
        useLabels &&
        (rep.normalRows + rep.suspiciousRows) > 0;

    // ---------------- WARNINGS ----------------

    if (rep.malformedRows > 0) {
        rep.warnings <<
            QString("%1 row(s) skipped because the number of columns was wrong.")
                .arg(rep.malformedRows);
    }

    if (rep.missingValues > 0) {
        rep.warnings <<
            QString("%1 missing feature value(s) found.")
                .arg(rep.missingValues);
    }

    if (rep.invalidValues > 0) {
        rep.warnings <<
            QString("%1 invalid numeric value(s) treated as missing.")
                .arg(rep.invalidValues);
    }

    if (rep.truncated) {
        rep.warnings <<
            "Loading stopped at the maximum records limit.";
    }

    if (!ds->hasLabels_) {

        rep.warnings <<
            "No usable labels: model learning and performance metrics are unavailable.";

    } else if (rep.normalRows == 0 || rep.suspiciousRows == 0) {

        rep.warnings <<
            "Only one labeled class exists. Check the normal label values.";
    }

    // Save completed dataset.
    result_ = ds;

    emit progress(100, rep.loadedRows);
    emit finished(true, QString());
}

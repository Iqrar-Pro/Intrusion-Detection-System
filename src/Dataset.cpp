#include "Dataset.h"
#include "CsvUtils.h"

#include <QFile>
#include <QFileInfo>
#include <cmath>

namespace {

QString norm(const QString& s) { return s.trimmed().toLower(); }

// The classic NSL-KDD / KDD99 files have no header row, so we know their column names.
QStringList kddNames(int columns)
{
    QStringList n = {
        "duration", "protocol_type", "service", "flag", "src_bytes", "dst_bytes", "land",
        "wrong_fragment", "urgent", "hot", "num_failed_logins", "logged_in", "num_compromised",
        "root_shell", "su_attempted", "num_root", "num_file_creations", "num_shells",
        "num_access_files", "num_outbound_cmds", "is_host_login", "is_guest_login", "count",
        "srv_count", "serror_rate", "srv_serror_rate", "rerror_rate", "srv_rerror_rate",
        "same_srv_rate", "diff_srv_rate", "srv_diff_host_rate", "dst_host_count",
        "dst_host_srv_count", "dst_host_same_srv_rate", "dst_host_diff_srv_rate",
        "dst_host_same_src_port_rate", "dst_host_srv_diff_host_rate", "dst_host_serror_rate",
        "dst_host_srv_serror_rate", "dst_host_rerror_rate", "dst_host_srv_rerror_rate", "label"
    };
    if (columns == 43) n << "difficulty_level";
    return n;
}

} // namespace

FileAnalysis Dataset::analyzeFile(const QString& path, int headerMode, int sampleRows)
{
    FileAnalysis a;
    a.path = path;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        a.error = "Cannot open the file: " + file.errorString();
        return a;
    }
    a.fileSize = file.size();

    QList<QStringList> rows;
    bool first = true;
    while (!file.atEnd() && rows.size() < sampleRows) {
        QString line = QString::fromUtf8(file.readLine());
        while (line.endsWith(u'\n') || line.endsWith(u'\r')) line.chop(1);
        if (line.trimmed().isEmpty()) continue;
        if (first) { a.delimiter = CsvUtils::detectDelimiter(line); first = false; }
        rows.append(CsvUtils::splitLine(line, a.delimiter));
    }
    if (rows.isEmpty()) { a.error = "The file is empty."; return a; }

    const int ncols = static_cast<int>(rows.first().size());
    if (ncols < 2) { a.error = "Only one column was found. Check that this is a CSV file."; return a; }

    // ---- Header detection: a header row has text where the next row has numbers.
    bool header = true;
    if (headerMode == 0) header = false;
    else if (headerMode == 1) header = true;
    else if (rows.size() >= 2 && rows[1].size() == ncols) {
        int textOverNumber = 0;
        double tmp = 0;
        for (int c = 0; c < ncols; ++c) {
            const bool firstIsNumber = CsvUtils::parseNumber(rows[0][c], tmp);
            const bool secondIsNumber = CsvUtils::parseNumber(rows[1][c], tmp);
            if (!firstIsNumber && secondIsNumber) ++textOverNumber;
        }
        header = textOverNumber > 0;
        if (!header) {   // all-text first row that is not repeated below is still a header
            int numbers = 0;
            for (int c = 0; c < ncols; ++c) if (CsvUtils::parseNumber(rows[0][c], tmp)) ++numbers;
            header = (numbers == 0 && rows[0] != rows[1] && QSet<QString>(rows[0].begin(), rows[0].end()).size() == ncols);
        }
    }
    a.hasHeader = header;

    // ---- Column names
    if (header) {
        for (int c = 0; c < ncols; ++c) {
            QString n = rows[0][c];
            a.columnNames << (n.isEmpty() ? QString("column_%1").arg(c + 1) : n);
        }
    } else if (ncols == 42 || ncols == 43) {
        a.columnNames = kddNames(ncols);
    } else {
        for (int c = 0; c < ncols; ++c) a.columnNames << QString("column_%1").arg(c + 1);
    }

    // ---- Data rows used for type detection and preview
    const int firstData = header ? 1 : 0;
    QList<QStringList> dataRows;
    for (int r = firstData; r < rows.size(); ++r)
        if (rows[r].size() == ncols) dataRows.append(rows[r]);
    if (dataRows.isEmpty()) { a.error = "No data rows were found below the header."; return a; }

    for (int c = 0; c < ncols; ++c) {
        int present = 0, numeric = 0;
        for (const QStringList& r : dataRows) {
            if (CsvUtils::isMissingToken(r[c])) continue;
            ++present;
            double v;
            if (CsvUtils::parseNumber(r[c], v)) ++numeric;
        }
        a.numericColumn.append(present == 0 || numeric >= static_cast<int>(present * 0.9));
    }

    for (int r = 0; r < dataRows.size() && r < 200; ++r) a.previewRows.append(dataRows[r]);

    // ---- Label column suggestion
    const QStringList preferred = { "label", "class", "attack_cat", "attack_type", "attack",
                                    "target", "outcome", "result", "category", "type" };
    a.suggestedLabelColumn = ncols - 1;
    bool found = false;
    for (const QString& p : preferred) {
        for (int c = 0; c < ncols && !found; ++c)
            if (norm(a.columnNames[c]) == p) { a.suggestedLabelColumn = c; found = true; }
        if (found) break;
    }

    if (!found && ncols != 42 && ncols != 43) {
        const QSet<QString> known = { "0", "1", "normal", "benign", "attack", "anomaly", "malicious", "suspicious" };
        bool looksLikeLabel = true;
        for (const QStringList& r : dataRows)
            if (!CsvUtils::isMissingToken(r[ncols - 1]) && !known.contains(norm(r[ncols - 1]))) { looksLikeLabel = false; break; }
        if (!looksLikeLabel) a.suggestedLabelColumn = -1;
    }

    // ---- Default feature selection (skip IDs, timestamps, addresses and answer-like columns)
    const QSet<QString> skip = {
        "id", "flow id", "flow_id", "timestamp", "srcip", "dstip", "src ip", "dst ip",
        "source ip", "destination ip", "stime", "ltime", "difficulty_level", "difficulty",
        "label", "class", "attack_cat", "attack_type", "attack", "target"
    };
    for (int c = 0; c < ncols; ++c)
        a.defaultUseAsFeature.append(c != a.suggestedLabelColumn && !skip.contains(norm(a.columnNames[c])));

    return a;
}

QString Dataset::labelName(qint64 i) const
{
    if (labelNames_.isEmpty()) return QStringLiteral("(unlabeled)");
    return labelNames_.at(labelNameIndex_[static_cast<size_t>(i)]);
}

QString Dataset::featureText(qint64 i, int f) const
{
    const float v = row(i)[f];
    const FeatureInfo& info = features_[static_cast<size_t>(f)];
    if (std::isnan(v)) return QStringLiteral("(missing)");
    if (info.nominal) {
        const int idx = static_cast<int>(v);
        return (idx >= 0 && idx < info.categories.size()) ? info.categories.at(idx) : QString::number(idx);
    }
    return QString::number(static_cast<double>(v), 'g', 8);
}

QString Dataset::fileName() const { return QFileInfo(filePath_).fileName(); }

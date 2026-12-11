// CsvUtils.h - small helper functions for reading CSV text safely.
#pragma once
#include <QChar>
#include <QString>
#include <QStringList>
#include <cmath>

namespace CsvUtils {

// Splits one CSV line into cells. Supports "quoted, cells" and "" escapes.
inline QStringList splitLine(const QString& line, QChar delimiter)
{
    QStringList cells;
    QString current;
    bool inQuotes = false;
    for (int i = 0; i < line.size(); ++i) {
        const QChar c = line.at(i);
        if (inQuotes) {
            if (c == u'"') {
                if (i + 1 < line.size() && line.at(i + 1) == u'"') { current += u'"'; ++i; }
                else inQuotes = false;
            } else {
                current += c;
            }
        } else if (c == u'"') {
            inQuotes = true;
        } else if (c == delimiter) {
            cells << current.trimmed();
            current.clear();
        } else {
            current += c;
        }
    }
    cells << current.trimmed();
    return cells;
}

// Chooses the most frequent delimiter candidate found in the first line.
inline QChar detectDelimiter(const QString& line)
{
    const QChar candidates[4] = { QChar(u','), QChar(u';'), QChar(u'\t'), QChar(u'|') };
    QChar best = candidates[0];
    int bestCount = -1;
    for (const QChar& c : candidates) {
        const int n = static_cast<int>(line.count(c));
        if (n > bestCount) { best = c; bestCount = n; }
    }
    return best;
}

// True for empty cells and common "no value" markers.
inline bool isMissingToken(const QString& s)
{
    if (s.isEmpty()) return true;
    const QString l = s.toLower();
    return l == QLatin1String("?") || l == QLatin1String("na") || l == QLatin1String("n/a")
        || l == QLatin1String("nan") || l == QLatin1String("null") || l == QLatin1String("none")
        || l == QLatin1String("-");
}

// Converts text to a finite number. Returns false for text, NaN and Infinity.
inline bool parseNumber(const QString& s, double& value)
{
    bool ok = false;
    value = s.toDouble(&ok);
    return ok && std::isfinite(value);
}

} // namespace CsvUtils

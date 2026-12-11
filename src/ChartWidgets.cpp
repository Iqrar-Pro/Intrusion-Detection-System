#include "ChartWidgets.h"
#include "Theme.h"

#include <QLinearGradient>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <algorithm>
#include <cmath>

namespace {

void drawCardBackground(QPainter& p, const QRectF& r, const QString& title)
{
    p.setPen(QPen(Theme::Border, 1));
    p.setBrush(Theme::Card);
    p.drawRoundedRect(r.adjusted(0.5, 0.5, -0.5, -0.5), 12, 12);
    QFont f = p.font();
    f.setPointSizeF(11);
    f.setBold(true);
    p.setFont(f);
    p.setPen(Theme::TextPrimary);
    p.drawText(QRectF(16, 10, r.width() - 32, 24), Qt::AlignLeft | Qt::AlignVCenter, title);
    f.setPointSizeF(8.5);
    f.setBold(false);
    p.setFont(f);
}

void drawEmpty(QPainter& p, const QRectF& r, const QString& text)
{
    p.setPen(Theme::TextMuted);
    p.drawText(r, Qt::AlignCenter, text);
}

double niceCeil(double v)
{
    if (v <= 0) return 1;
    const double e = std::pow(10.0, std::floor(std::log10(v)));
    const double m = v / e;
    const double n = m <= 1 ? 1 : m <= 2 ? 2 : m <= 5 ? 5 : 10;
    return n * e;
}

QString shortNumber(double v)
{
    if (v >= 1e6) return QString::number(v / 1e6, 'g', 3) + "M";
    if (v >= 1e3) return QString::number(v / 1e3, 'g', 3) + "k";
    return QString::number(v, 'g', 4);
}

} // namespace

// ============================== LineChartWidget ==============================
LineChartWidget::LineChartWidget(const QString& title, QWidget* parent) : QWidget(parent), title_(title)
{
    setMinimumHeight(230);
}

void LineChartWidget::setSeries(const QVector<QString>& names, const QVector<QColor>& colors)
{
    names_ = names; colors_ = colors; update();
}

void LineChartWidget::setData(const QVector<QVector<double>>& data) { data_ = data; update(); }

void LineChartWidget::setFixedYRange(double lo, double hi) { fixedRange_ = true; lo_ = lo; hi_ = hi; update(); }

void LineChartWidget::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    drawCardBackground(p, rect(), title_);

    // legend (top right)
    qreal lx = width() - 16;
    for (int i = names_.size() - 1; i >= 0; --i) {
        const int tw = p.fontMetrics().horizontalAdvance(names_[i]);
        lx -= tw;
        p.setPen(Theme::TextMuted);
        p.drawText(QPointF(lx, 26), names_[i]);
        lx -= 14;
        p.setPen(Qt::NoPen);
        p.setBrush(colors_.value(i, Theme::Accent));
        p.drawEllipse(QPointF(lx + 4, 21.5), 4, 4);
        lx -= 12;
    }

    const QRectF plot(54, 46, width() - 54 - 18, height() - 46 - 30);
    int n = 0;
    double maxV = 0;
    for (const auto& s : data_) {
        n = std::max<int>(n, s.size());
        for (double v : s) if (!std::isnan(v)) maxV = std::max(maxV, v);
    }
    if (n == 0) { drawEmpty(p, plot, "No data yet - start processing"); return; }

    const double yMin = fixedRange_ ? lo_ : 0.0;
    const double yMax = fixedRange_ ? hi_ : niceCeil(maxV * 1.05);

    // grid + y labels
    for (int g = 0; g <= 4; ++g) {
        const double frac = g / 4.0;
        const double y = plot.bottom() - frac * plot.height();
        p.setPen(QPen(QColor(255, 255, 255, 18), 1));
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        const double val = yMin + frac * (yMax - yMin);
        p.setPen(Theme::TextMuted);
        p.drawText(QRectF(0, y - 9, plot.left() - 8, 18), Qt::AlignRight | Qt::AlignVCenter,
                   percent_ ? QString::number(val * 100, 'f', 0) + "%" : shortNumber(val));
    }
    if (!xLabel_.isEmpty()) {
        p.setPen(Theme::TextMuted);
        p.drawText(QRectF(plot.left(), height() - 22, plot.width(), 18), Qt::AlignCenter, xLabel_);
    }

    // series
    for (int si = 0; si < data_.size(); ++si) {
        const auto& s = data_[si];
        const QColor col = colors_.value(si, Theme::Accent);
        QPainterPath path;
        bool started = false;
        QPointF first, last;
        for (int i = 0; i < s.size(); ++i) {
            if (std::isnan(s[i])) { started = false; continue; }
            const double x = n > 1 ? plot.left() + plot.width() * i / (n - 1) : plot.center().x();
            const double yy = plot.bottom() - (std::min(std::max(s[i], yMin), yMax) - yMin) / (yMax - yMin) * plot.height();
            if (!started) { path.moveTo(x, yy); started = true; first = QPointF(x, yy); }
            else path.lineTo(x, yy);
            last = QPointF(x, yy);
        }
        if (path.isEmpty()) continue;
        if (si == 0 && s.size() > 1) {
            QPainterPath fill = path;
            fill.lineTo(last.x(), plot.bottom());
            fill.lineTo(first.x(), plot.bottom());
            fill.closeSubpath();
            QLinearGradient g(0, plot.top(), 0, plot.bottom());
            QColor c1 = col; c1.setAlpha(70);
            QColor c2 = col; c2.setAlpha(0);
            g.setColorAt(0, c1); g.setColorAt(1, c2);
            p.setPen(Qt::NoPen);
            p.setBrush(g);
            p.drawPath(fill);
        }
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(col, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        if (s.size() == 1) { p.setBrush(col); p.drawEllipse(first, 3, 3); }
        else p.drawPath(path);
    }
}

// ============================== DonutChartWidget =============================
DonutChartWidget::DonutChartWidget(const QString& title, QWidget* parent) : QWidget(parent), title_(title)
{
    setMinimumHeight(260);
}

void DonutChartWidget::setValues(const QVector<QString>& labels, const QVector<double>& values, const QVector<QColor>& colors)
{
    labels_ = labels; values_ = values; colors_ = colors; update();
}

void DonutChartWidget::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    drawCardBackground(p, rect(), title_);

    double total = 0;
    for (double v : values_) total += v;

    const int legendH = 22 + 18 * static_cast<int>(labels_.size());
    const int side = std::max(60, std::min(width() - 60, height() - 52 - legendH));
    const QRectF ring((width() - side) / 2.0, 44, side, side);

    if (total <= 0) {
        p.setPen(QPen(QColor(255, 255, 255, 25), side * 0.16));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(ring.adjusted(side * 0.08, side * 0.08, -side * 0.08, -side * 0.08));
        drawEmpty(p, ring, "No data yet");
        return;
    }

    int start = 90 * 16;
    p.setPen(Qt::NoPen);
    for (int i = 0; i < values_.size(); ++i) {
        const int span = static_cast<int>(-values_[i] / total * 360.0 * 16.0);
        p.setBrush(colors_.value(i, Theme::Accent));
        p.drawPie(ring, start, span);
        start += span;
    }
    p.setBrush(Theme::Card);
    const QRectF hole = ring.adjusted(side * 0.17, side * 0.17, -side * 0.17, -side * 0.17);
    p.drawEllipse(hole);

    QFont f = p.font();
    f.setPointSizeF(15); f.setBold(true);
    p.setFont(f);
    p.setPen(Theme::TextPrimary);
    p.drawText(QRectF(hole.left(), hole.center().y() - 20, hole.width(), 26), Qt::AlignCenter, centerBig_);
    f.setPointSizeF(8.5); f.setBold(false);
    p.setFont(f);
    p.setPen(Theme::TextMuted);
    p.drawText(QRectF(hole.left(), hole.center().y() + 6, hole.width(), 18), Qt::AlignCenter, centerSmall_);

    // legend under the ring (one line per entry)
    qreal y = ring.bottom() + 24;
    for (int i = 0; i < labels_.size(); ++i) {
        const QString text = QString("%1:  %2  (%3%)").arg(labels_[i], QLocale().toString(static_cast<qint64>(values_[i])))
                                 .arg(values_[i] / total * 100.0, 0, 'f', 1);
        p.setPen(Qt::NoPen);
        p.setBrush(colors_.value(i, Theme::Accent));
        p.drawRoundedRect(QRectF(20, y - 9, 10, 10), 2, 2);
        p.setPen(Theme::TextMuted);
        p.drawText(QPointF(38, y), text);
        y += 18;
    }
}

// =============================== BarChartWidget ==============================
BarChartWidget::BarChartWidget(const QString& title, QWidget* parent) : QWidget(parent), title_(title)
{
    setMinimumHeight(200);
}

void BarChartWidget::setBars(const QVector<QString>& labels, const QVector<double>& values,
                             const QVector<QColor>& colors, bool percentMode)
{
    labels_ = labels; values_ = values; colors_ = colors; percent_ = percentMode; update();
}

void BarChartWidget::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    drawCardBackground(p, rect(), title_);

    if (labels_.isEmpty()) { drawEmpty(p, QRectF(0, 40, width(), height() - 40), emptyText_); return; }

    double maxV = percent_ ? 1.0 : 0.0;
    if (!percent_) for (double v : values_) maxV = std::max(maxV, v);
    if (maxV <= 0) maxV = 1;

    const int labelW = 130, valueW = 64;
    const qreal top = 46;
    const qreal rowH = std::min<qreal>(40.0, (height() - top - 12) / labels_.size());
    for (int i = 0; i < labels_.size(); ++i) {
        const qreal y = top + i * rowH;
        p.setPen(Theme::TextMuted);
        p.drawText(QRectF(16, y, labelW, rowH), Qt::AlignLeft | Qt::AlignVCenter,
                   p.fontMetrics().elidedText(labels_[i], Qt::ElideRight, labelW));
        const QRectF track(16 + labelW, y + rowH * 0.25, width() - 32 - labelW - valueW, rowH * 0.5);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 14));
        p.drawRoundedRect(track, 5, 5);
        const double frac = std::min(1.0, std::max(0.0, values_[i] / maxV));
        if (frac > 0) {
            p.setBrush(colors_.value(i, Theme::Accent));
            p.drawRoundedRect(QRectF(track.left(), track.top(), std::max(8.0, track.width() * frac), track.height()), 5, 5);
        }
        p.setPen(Theme::TextPrimary);
        p.drawText(QRectF(track.right() + 6, y, valueW - 6, rowH), Qt::AlignRight | Qt::AlignVCenter,
                   percent_ ? QString::number(values_[i] * 100, 'f', 1) + "%" : QLocale().toString(static_cast<qint64>(values_[i])));
    }
}

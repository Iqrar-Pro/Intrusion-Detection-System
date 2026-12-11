// ChartWidgets.h - lightweight charts painted with QPainter (no Qt Charts add-on needed).
#pragma once
#include <QColor>
#include <QString>
#include <QVector>
#include <QWidget>

class LineChartWidget : public QWidget {
public:
    explicit LineChartWidget(const QString& title, QWidget* parent = nullptr);
    void setSeries(const QVector<QString>& names, const QVector<QColor>& colors);
    void setData(const QVector<QVector<double>>& data);     // NaN = gap
    void setFixedYRange(double lo, double hi);
    void setXLabel(const QString& text) { xLabel_ = text; update(); }
    void setPercentAxis(bool on) { percent_ = on; update(); }
protected:
    void paintEvent(QPaintEvent*) override;
private:
    QString title_, xLabel_;
    QVector<QString> names_;
    QVector<QColor> colors_;
    QVector<QVector<double>> data_;
    bool fixedRange_ = false, percent_ = false;
    double lo_ = 0, hi_ = 1;
};

class DonutChartWidget : public QWidget {
public:
    explicit DonutChartWidget(const QString& title, QWidget* parent = nullptr);
    void setValues(const QVector<QString>& labels, const QVector<double>& values, const QVector<QColor>& colors);
    void setCenterText(const QString& big, const QString& small) { centerBig_ = big; centerSmall_ = small; update(); }
protected:
    void paintEvent(QPaintEvent*) override;
private:
    QString title_, centerBig_, centerSmall_;
    QVector<QString> labels_;
    QVector<double> values_;
    QVector<QColor> colors_;
};

class BarChartWidget : public QWidget {
public:
    explicit BarChartWidget(const QString& title, QWidget* parent = nullptr);
    // percentMode: values are 0..1 and shown as percentages
    void setBars(const QVector<QString>& labels, const QVector<double>& values,
                 const QVector<QColor>& colors, bool percentMode);
    void setEmptyText(const QString& t) { emptyText_ = t; update(); }
protected:
    void paintEvent(QPaintEvent*) override;
private:
    QString title_, emptyText_ = "No data yet";
    QVector<QString> labels_;
    QVector<double> values_;
    QVector<QColor> colors_;
    bool percent_ = false;
};

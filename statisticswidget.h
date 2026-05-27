#pragma once

#include <QWidget>
#include <QMap>
#include <QRectF>
#include <QVector>

class StatisticsWidget : public QWidget
{
    Q_OBJECT

public:
    explicit StatisticsWidget(QWidget *parent = nullptr);

    void setYearCounts(const QMap<int, int> &yearCounts);
    void setGenreCounts(const QMap<QString, int> &genreCounts);
    void setChartType(int type); // 0=годы, 1=жанры, 2=активность

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    void drawBarChart(QPainter &p);
    void drawPieChart(QPainter &p);
    void drawHeatmap(QPainter &p);

    QMap<int, int> m_yearData;
    QMap<QString, int> m_genreData;
    QVector<QRectF> m_barRects;
    int m_hoveredIndex = -1;
    int m_chartType = 0; // 0=годы, 1=жанры, 2=активность
};
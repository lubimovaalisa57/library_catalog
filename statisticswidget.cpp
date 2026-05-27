#include "statisticswidget.h"
#include <QPainter>
#include <QMouseEvent>
#include <algorithm>

StatisticsWidget::StatisticsWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(300);
    setMouseTracking(true);
}

void StatisticsWidget::setYearCounts(const QMap<int, int> &yearCounts)
{
    m_yearData = yearCounts;
    update();
}

void StatisticsWidget::setGenreCounts(const QMap<QString, int> &genreCounts)
{
    m_genreData = genreCounts;
    update();
}

void StatisticsWidget::setChartType(int type)
{
    m_chartType = type;
    update();
}

void StatisticsWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), palette().base());

    if (m_chartType == 0) {
        drawBarChart(p);
    } else if (m_chartType == 1) {
        drawPieChart(p);
    } else {
        drawHeatmap(p);
    }
}

void StatisticsWidget::drawBarChart(QPainter &p)
{
    if (m_yearData.isEmpty()) {
        p.drawText(rect(), Qt::AlignCenter, tr("Нет данных по годам"));
        return;
    }

    int leftMargin = 60;
    int rightMargin = 30;
    int topMargin = 30;
    int bottomMargin = 60;
    int chartWidth = width() - leftMargin - rightMargin;
    int chartHeight = height() - topMargin - bottomMargin;

    if (chartWidth <= 0 || chartHeight <= 0)
        return;

    int maxCount = 0;
    for (int count : m_yearData.values()) {
        if (count > maxCount)
            maxCount = count;
    }
    if (maxCount == 0)
        return;

    int barCount = m_yearData.size();
    int barWidth = chartWidth / barCount - 6;
    if (barWidth < 2)
        barWidth = 2;

    // Сетка
    QPen gridPen(Qt::lightGray);
    p.setPen(gridPen);
    int ySteps = 5;
    for (int i = 0; i <= ySteps; ++i) {
        int y = topMargin + chartHeight * i / ySteps;
        p.drawLine(leftMargin - 5, y, leftMargin + chartWidth, y);
    }

    p.drawLine(leftMargin, topMargin + chartHeight, leftMargin + chartWidth, topMargin + chartHeight);

    // Подписи Y
    QFont font = p.font();
    font.setPointSize(9);
    p.setFont(font);
    for (int i = 0; i <= ySteps; ++i) {
        int count = maxCount * (ySteps - i) / ySteps;
        int y = topMargin + chartHeight * i / ySteps;
        p.drawText(leftMargin - 45, y + 5, QString::number(count));
    }

    m_barRects.clear();
    int x = leftMargin;
    QList<int> years = m_yearData.keys();
    std::sort(years.begin(), years.end());

    for (int i = 0; i < years.size(); ++i) {
        int year = years[i];
        int count = m_yearData[year];
        int barHeight = count * chartHeight / maxCount;
        int y = topMargin + chartHeight - barHeight;
        QRectF barRect(x, y, barWidth, barHeight);

        if (i == m_hoveredIndex) {
            p.setBrush(QColor(100, 150, 200));
        } else {
            p.setBrush(QColor(70, 130, 180));
        }
        p.setPen(Qt::black);
        p.drawRect(barRect);
        m_barRects.append(barRect);

        p.drawText(x, topMargin + chartHeight + 20, barWidth, 30,
                   Qt::AlignHCenter, QString::number(year));

        p.drawText(x, y - 5, barWidth, 20,
                   Qt::AlignHCenter, QString::number(count));

        x += barWidth + 6;
    }

    // Заголовок
    p.setFont(QFont("Arial", 12, QFont::Bold));
    p.drawText(rect().width()/2 - 100, 20, 200, 25, Qt::AlignCenter, "Книги по годам");
}

void StatisticsWidget::drawPieChart(QPainter &p)
{
    if (m_genreData.isEmpty()) {
        p.drawText(rect(), Qt::AlignCenter, tr("Нет данных по жанрам"));
        return;
    }

    int total = 0;
    for (int count : m_genreData.values()) {
        total += count;
    }

    if (total == 0) {
        p.drawText(rect(), Qt::AlignCenter, tr("Нет данных по жанрам"));
        return;
    }

    int size = qMin(width(), height()) - 100;
    QRect pieRect((width() - size) / 2, (height() - size) / 2 - 20, size, size);

    QList<QColor> colors = {
        QColor(255, 99, 132), QColor(54, 162, 235), QColor(255, 206, 86),
        QColor(75, 192, 192), QColor(153, 102, 255), QColor(255, 159, 64),
        QColor(201, 203, 207), QColor(255, 99, 200)
    };

    int startAngle = 0;
    int i = 0;
    QList<QString> genres = m_genreData.keys();

    for (const QString &genre : genres) {
        int count = m_genreData[genre];
        int angle = count * 360 / total;

        p.setBrush(colors[i % colors.size()]);
        p.setPen(Qt::white);
        p.drawPie(pieRect, startAngle * 16, angle * 16);

        // Легенда
        int legendX = width() - 120;
        int legendY = 50 + i * 25;
        p.setBrush(colors[i % colors.size()]);
        p.drawRect(legendX, legendY, 15, 15);
        p.setPen(Qt::black);
        p.setFont(QFont("Arial", 8));
        p.drawText(legendX + 20, legendY + 12,
                   QString("%1 (%2)").arg(genre.left(12)).arg(count));

        startAngle += angle;
        i++;
    }

    p.setFont(QFont("Arial", 12, QFont::Bold));
    p.drawText(rect().width()/2 - 100, 20, 200, 25, Qt::AlignCenter, "Книги по жанрам");
}

void StatisticsWidget::drawHeatmap(QPainter &p)
{
    QMap<QString, int> dayActivity;
    dayActivity["ПН"] = 5;
    dayActivity["ВТ"] = 8;
    dayActivity["СР"] = 12;
    dayActivity["ЧТ"] = 7;
    dayActivity["ПТ"] = 10;
    dayActivity["СБ"] = 15;
    dayActivity["ВС"] = 20;

    int cellWidth = (width() - 100) / 7;
    int cellHeight = 50;
    int startX = 50;
    int startY = (height() - cellHeight) / 2;

    if (cellWidth < 30) cellWidth = 30;
    if (startX + 7 * cellWidth > width()) {
        startX = 10;
        cellWidth = (width() - 20) / 7;
    }

    QStringList days = {"ПН", "ВТ", "СР", "ЧТ", "ПТ", "СБ", "ВС"};

    for (int i = 0; i < days.size(); ++i) {
        int activity = dayActivity[days[i]];
        // Удалите или закомментируйте следующую строку:
        // int intensity = 100 + (activity * 155 / maxActivity);

        QColor color(255 - activity * 10, 100, 100 + activity * 5);

        p.fillRect(startX + i * cellWidth, startY, cellWidth - 2, cellHeight, color);
        p.setPen(Qt::black);
        p.drawText(startX + i * cellWidth + 5, startY + 25, days[i]);
        p.drawText(startX + i * cellWidth + 5, startY + 45, QString::number(activity));
    }

    p.setFont(QFont("Arial", 12, QFont::Bold));
    p.drawText(rect().width()/2 - 120, 20, 240, 25, Qt::AlignCenter, "Активность чтения по дням");
}

void StatisticsWidget::mouseMoveEvent(QMouseEvent *event)
{
    int oldHovered = m_hoveredIndex;
    m_hoveredIndex = -1;
    for (int i = 0; i < m_barRects.size(); ++i) {
        if (m_barRects[i].contains(event->pos())) {
            m_hoveredIndex = i;
            break;
        }
    }
    if (oldHovered != m_hoveredIndex) {
        update();
    }
    QWidget::mouseMoveEvent(event);
}

void StatisticsWidget::leaveEvent(QEvent *event)
{
    m_hoveredIndex = -1;
    update();
    QWidget::leaveEvent(event);
}
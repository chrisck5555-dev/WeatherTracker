#pragma once

#include <QColor>
#include <QFontMetrics>
#include <QList>
#include <QPainter>
#include <QRectF>
#include <QString>
#include <algorithm>
#include <optional>

// CH2: lines are labelled directly at their right end, instead of with a legend. Each label
// sits just right of the plot, level with its line's last value: a short stroke in the line's
// colour, then the name in the text colour (C1: text needs 4.5:1, which chart colours don't
// promise). Labels that would touch are pushed apart so both stay readable.
namespace ChartLabels {

struct Label {
    QString text;
    QColor color;
    std::optional<double> y;        // the last value's y on screen; unset: no label
};

// The room the labels need to the right of the plot.
inline double width(const QFontMetrics &fm, const QList<Label> &labels)
{
    int w = 0;
    for (const Label &l : labels)
        w = std::max(w, fm.horizontalAdvance(l.text));
    return w > 0 ? w + 8.0 + 12.0 + 4.0 : 0.0;          // gap, stroke, gap, words
}

inline void draw(QPainter &p, const QRectF &plot, const QFontMetrics &fm, QList<Label> labels,
                 const QColor &textColor)
{
    labels.erase(std::remove_if(labels.begin(), labels.end(),
                                [](const Label &l) { return !l.y; }), labels.end());
    std::sort(labels.begin(), labels.end(), [](const Label &a, const Label &b) { return *a.y < *b.y; });
    const double line = fm.height();
    for (int i = 1; i < labels.size(); ++i)                       // push apart, downward
        if (*labels[i].y - *labels[i - 1].y < line)
            labels[i].y = *labels[i - 1].y + line;
    for (const Label &l : labels) {
        const double y = std::clamp(*l.y, plot.top() + line / 2, plot.bottom() - line / 2);
        p.setPen(QPen(l.color, 3, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(plot.right() + 8, y), QPointF(plot.right() + 20, y));
        p.setPen(textColor);
        p.drawText(QRectF(plot.right() + 24, y - line / 2, 400, line), Qt::AlignLeft | Qt::AlignVCenter, l.text);
    }
}

} // namespace ChartLabels

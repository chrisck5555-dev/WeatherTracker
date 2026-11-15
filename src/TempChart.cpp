#include "TempChart.h"

#include <QFontMetrics>
#include <QPainter>
#include <QPolygonF>
#include <algorithm>

#include "ChartLabels.h"
#include "ClayPaint.h"
#include "Format.h"
#include "ThemeManager.h"
#include "Typography.h"

namespace {

// Draw each unbroken stretch as one line; a lone day becomes a dot.
template <typename XOf, typename YOf>
void drawSeries(QPainter &p, const QList<std::optional<double>> &values,
                const QColor &color, XOf xOf, YOf yOf)
{
    p.setPen(QPen(color, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(color);
    for (const QList<int> &run : ChartMath::runs(values)) {
        if (run.size() == 1) {
            p.drawEllipse(QPointF(xOf(run[0]), yOf(*values[run[0]])), 4.0, 4.0);
            continue;
        }
        QPolygonF line;
        for (int i : run)
            line << QPointF(xOf(i), yOf(*values[i]));
        p.setBrush(Qt::NoBrush);
        p.drawPolyline(line);
        p.setBrush(color);
    }
}

} // namespace

TempChart::TempChart(QWidget *parent) : QWidget(parent) {}

void TempChart::setData(const ChartMath::TempSeries &series, Period period, Units::System units,
                        const QString &when)
{
    m_when = when;
    m_data = series;
    m_period = period;
    m_units = units;
    setAccessibleName("Temperature, " + when);
    setAccessibleDescription(ChartMath::describeTemperatures(series, Units::tempUnit(units)));
    update();                                   // schedule a repaint; never paint directly
}

void TempChart::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QPalette pal = palette();
    const auto theme = ThemeManager::instance()->colors();
    ClayPaint::drawCard(p, QRectF(rect()).adjusted(1, 1, -1, -1), 14, pal.color(QPalette::Base));

    QFont f = tabularDigits(font());
    f = textFont(Design::TextStyle::Caption, f);
    QFont title = f;
    title = semibold(title);
    title = textFont(Design::TextStyle::Body, title);
    const QFontMetrics fm(f);

    // --- Title and legend ---
    p.setPen(pal.color(QPalette::WindowText));
    p.setFont(title);
    p.drawText(QRectF(12, 6, width() - 24, 28), Qt::AlignVCenter | Qt::AlignLeft,
               "Temperature, " + m_when + " (" + Units::tempUnit(m_units) + ")");   // CH5
    p.setFont(f);

    const auto axis = ChartMath::temperatureAxis(m_data);
    if (!axis) {
        p.drawText(rect(), Qt::AlignCenter, "Nothing recorded for this period yet.");
        return;
    }

    // --- Plot area and coordinate helpers ---
    // CH2: room at the right for the lines' names instead of a legend.
    const double labelRoom = ChartLabels::width(fm, {{"High", theme.high, 0.0}, {"Low", theme.low, 0.0}});
    const QRectF plot(64, 44, width() - 64 - 16 - labelRoom, height() - 44 - 38);
    const int n = m_data.days();
    // Screen y grows DOWNWARD, so a bigger value must give a smaller y.
    auto yOf = [&](double v) {
        return plot.bottom() - (v - axis->min) / (axis->max - axis->min) * plot.height();
    };
    auto xOf = [&](int i) { return plot.left() + (i + 0.5) * plot.width() / n; };

    // --- Grid lines and y labels ---
    const int ticks = int(std::lround((axis->max - axis->min) / axis->step));
    for (int k = 0; k <= ticks; ++k) {          // integer loop: no accumulated rounding error
        const double v = axis->min + k * axis->step;
        const double y = yOf(v);
        p.setPen(QPen(pal.color(QPalette::Mid), 1));
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
        p.setPen(pal.color(QPalette::WindowText));
        p.drawText(QRectF(0, y - 12, plot.left() - 8, 24), Qt::AlignVCenter | Qt::AlignRight,
                   Format::number(v, 2));
    }

    // --- Freezing line: strongest text color, thick, bold label ---
    const double freezing = Units::cToDisplay(0.0, m_units);
    if (freezing >= axis->min && freezing <= axis->max) {
        p.setPen(QPen(pal.color(QPalette::WindowText), 3, Qt::DashLine));
        p.drawLine(QPointF(plot.left(), yOf(freezing)), QPointF(plot.right(), yOf(freezing)));
        QFont bold = f;
        bold = semibold(bold);
        p.setFont(bold);
        p.drawText(QRectF(plot.left() + 6, yOf(freezing) - 24, 120, 22),
                   Qt::AlignVCenter | Qt::AlignLeft, "Freezing");
        p.setFont(f);
    }

    // --- The two lines (low first, so high is on top) ---
    drawSeries(p, m_data.low, theme.low, xOf, yOf);
    drawSeries(p, m_data.high, theme.high, xOf, yOf);
    auto lastY = [&](const QList<std::optional<double>> &v) -> std::optional<double> {
        for (int i = int(v.size()) - 1; i >= 0; --i)
            if (v[i])
                return yOf(*v[i]);
        return std::nullopt;
    };
    ChartLabels::draw(p, plot, fm, {{"High", theme.high, lastY(m_data.high)},
                                    {"Low", theme.low, lastY(m_data.low)}},
                      pal.color(QPalette::WindowText));

    // --- x labels (no frame: CH1) ---
    p.setBrush(Qt::NoBrush);

    QList<int> where;                           // day index of each candidate label
    QStringList text;
    for (int i = 0; i < n; ++i) {
        const QDate d = m_data.first.addDays(i);
        if (m_period == Period::Month) {
            where << i;
            text << QString::number(d.day());
        } else if (d.day() == 1) {
            where << i;
            text << d.toString("MMM");
        }
    }
    int widest = 0;
    for (const QString &t : text)
        widest = std::max(widest, fm.horizontalAdvance(t));
    p.setPen(pal.color(QPalette::WindowText));
    for (int k : ChartMath::thinnedIndices(int(where.size()), plot.width(), widest)) {
        const double x = xOf(where[k]);
        p.drawLine(QPointF(x, plot.bottom()), QPointF(x, plot.bottom() + 5));
        p.drawText(QRectF(x - 30, plot.bottom() + 6, 60, 24), Qt::AlignHCenter | Qt::AlignTop,
                   text[k]);
    }
}
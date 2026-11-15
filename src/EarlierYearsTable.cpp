#include "EarlierYearsTable.h"

#include <QGridLayout>
#include <QLabel>
#include <QLocale>

#include "Design.h"
#include "Format.h"
#include "PeriodMath.h"
#include "Repository.h"
#include "Stats.h"
#include "Typography.h"

namespace {

const QString kNothing = QString::fromUtf8("–");      // nothing recorded

QString oneDecimal(const std::optional<double> &v)
{
    if (!v)
        return kNothing;
    QString t = QString::number(*v, 'f', 1);
    return t == "-0.0" ? QStringLiteral("0.0") : t;
}

std::optional<double> temp(const std::optional<double> &c, Units::System units)
{
    if (!c)
        return std::nullopt;
    return Units::cToDisplay(*c, units);
}

} // namespace

EarlierYearsTable::EarlierYearsTable(QWidget *parent)
    : QWidget(parent)
    , m_grid(new QGridLayout(this))
{
    m_grid->setContentsMargins(0, 0, 0, 0);
    m_grid->setHorizontalSpacing(Design::kGapLabel);
    m_grid->setVerticalSpacing(Design::kGapButtons);
}

void EarlierYearsTable::clear()
{
    while (QLayoutItem *item = m_grid->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    for (int c = 0; c < m_grid->columnCount(); ++c)
        m_grid->setColumnStretch(c, 0);
}

void EarlierYearsTable::addRow(int row, const QStringList &cells, const QList<int> &numberColumns,
                               bool strong)
{
    for (int c = 0; c < cells.size(); ++c) {
        auto *cell = new QLabel(cells[c]);
        cell->setTextFormat(Qt::PlainText);
        QFont f = tabularDigits(textFont(Design::TextStyle::Body, cell->font()));   // T5
        if (strong)
            f = semibold(f);                                                       // TB5
        cell->setFont(f);
        if (row == 0 || cells[c] == kNothing || cells[c] == Format::notRecorded())
            cell->setForegroundRole(QPalette::PlaceholderText);       // headers and gaps: muted
        const bool number = numberColumns.contains(c);
        if (row == 0 && number)
            cell->setAlignment(Qt::AlignRight | Qt::AlignBottom);           // headers over their numbers
        m_grid->addWidget(cell, row, c, (number ? Qt::AlignRight : Qt::AlignLeft)
                                            | (row == 0 ? Qt::AlignBottom : Qt::AlignTop));
    }
}

bool EarlierYearsTable::showDay(const QDate &date, Repository &repo, Units::System units)
{
    clear();
    QList<QPair<QDate, WeatherDay>> rows;
    const auto first = repo.firstWeatherDate();
    for (int back = 1; first && rows.size() < kDayYears; ++back) {
        const QDate earlier = date.addYears(-back);       // February 29 becomes the 28th
        if (!earlier.isValid() || earlier.year() < first->year())
            break;
        if (const auto w = repo.weatherFor(earlier))
            rows << qMakePair(earlier, *w);
    }
    setVisible(!rows.isEmpty());
    if (rows.isEmpty())
        return false;

    const QString unit = Units::tempUnit(units);
    addRow(0, {"Year", "High (" + unit + ")", "Low (" + unit + ")", "Precipitation"}, {1, 2}, false);
    for (int r = 0; r < rows.size(); ++r) {
        const QDate &d = rows[r].first;
        const WeatherDay &w = rows[r].second;
        QString year = QString::number(d.year());
        if (d.day() != date.day())
            year += " (" + QLocale().toString(d, "MMMM d") + ")";
        addRow(r + 1, {year, oneDecimal(temp(w.highC, units)), oneDecimal(temp(w.lowC, units)),
                       Format::precipitation(w.precipType, w.precipMm, units)},
               {1, 2}, false);
    }
    m_grid->setColumnStretch(3, 1);
    return true;
}

bool EarlierYearsTable::showPeriod(const QDate &date, Period period, Repository &repo,
                                   Units::System units)
{
    clear();
    const auto first = repo.firstWeatherDate();
    struct Line { QString name; Stats::Summary s; };
    QList<Line> lines;
    // This period, then each earlier year's same period that has something recorded.
    for (int back = 0; first && lines.size() <= kPeriodYears; ++back) {
        const QDate when = date.addYears(-back);
        const QDate from = PeriodMath::startOf(when, period);
        const QDate to = PeriodMath::endOf(when, period);
        if (to < *first)
            break;
        const auto days = repo.weatherInRange(from, to);
        const Stats::Summary s = Stats::summarize(days.values());
        if (back == 0 || s.daysRecorded > 0) {
            // A season that starts in December is named by its start year and the next.
            QString name = QString::number(from.year());
            if (from.year() != to.year())
                name += QString::fromUtf8("–") + QString::number(to.year() % 100).rightJustified(2, '0');
            lines << Line{name, s};
        }
    }
    const bool any = lines.size() > 1;                    // at least one earlier year
    setVisible(any);
    if (!any)
        return false;

    const QString unit = Units::tempUnit(units);
    addRow(0, {"Year", "Average high\n(" + unit + ")", "Average low\n(" + unit + ")",
               "Precipitation\n(" + Units::rainUnit(units) + ")", "Days\nrecorded"},
           {1, 2, 3, 4}, false);
    for (int r = 0; r < lines.size(); ++r) {
        const Stats::Summary &s = lines[r].s;
        const std::optional<double> precip = s.precipTotalMm
            ? std::optional<double>(Units::mmToDisplay(*s.precipTotalMm, units)) : std::nullopt;
        addRow(r + 1, {lines[r].name, oneDecimal(temp(s.high.value, units)),
                       oneDecimal(temp(s.low.value, units)), oneDecimal(precip),
                       QString::number(s.daysRecorded)},
               {1, 2, 3, 4}, r == 0);
    }
    m_grid->setColumnStretch(5, 1);
    return true;
}

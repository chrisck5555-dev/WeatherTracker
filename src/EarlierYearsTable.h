#pragma once

#include <QDate>
#include <QWidget>

#include "Period.h"
#include "Units.h"

class QGridLayout;
class QLabel;
class Repository;

// The table shared by the Day view's "On this day in earlier years" card and the Analytics tab
// (plan 2.3, 2.6), so both say and show the same thing.
// - For a day: the same date's high, low and precipitation in each of the last five years
//   that have it, newest first (TB4). February 29 uses the 28th and names the date.
// - For a week, month, season or year: this period first, in Semibold (TB5), then the same
//   period in each earlier year with something recorded, newest first: average high and
//   low, total precipitation and the days recorded.
// Units are in the headers, numbers have one decimal, same-width digits and are right-aligned
// (TB1, TB2, T5). "–" (muted) means nothing was recorded.
class EarlierYearsTable : public QWidget
{
    Q_OBJECT

public:
    explicit EarlierYearsTable(QWidget *parent = nullptr);

    // Returns false (and shows nothing) when no earlier year has anything to show.
    bool showDay(const QDate &date, Repository &repo, Units::System units);
    bool showPeriod(const QDate &date, Period period, Repository &repo, Units::System units);

    static constexpr int kDayYears = 5;
    static constexpr int kPeriodYears = 10;

private:
    void clear();
    void addRow(int row, const QStringList &cells, const QList<int> &numberColumns, bool strong);

    QGridLayout *m_grid = nullptr;
};

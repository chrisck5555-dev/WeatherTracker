#pragma once

#include <QList>
#include <QDate>
#include <QWidget>

#include "RecordRows.h"

class AppState;
class Card;
class EarlierYearsTable;
class QBoxLayout;
class QGridLayout;
class QLabel;
class QVBoxLayout;
class Repository;

// The Analytics tab (plan 2.6): cards on the page.
// - "Averages" ("This day" for a day): 1.1.0's rows as a label–value list, values right-aligned
//   with same-width digits (T5), at most 640 wide (RZ10).
// - "Compared with earlier years" ("On this day in earlier years" for a day): the comparison in
//   sentences, then EarlierYearsTable, shared with the Day view.
// - For a week, month, season or year, also "Highlights" (the period's records, rows that open
//   their day, as on the Records tab) and "Sky and precipitation" (how many of the recorded days
//   had each cloud cover and precipitation type, with short bars).
// Two columns in Wide windows when they fit, one otherwise (RZ9). Nothing recorded: one line.
class StatsView : public QWidget
{
    Q_OBJECT

public:
    // Hidden in a page stack, the page answers at once (PageHints).
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    int heightForWidth(int width) const override;
    StatsView(AppState &state, Repository &repo, QWidget *parent = nullptr);

signals:
    void dayActivated(const QDate &date);      // a highlight was clicked

protected:
    void paintEvent(QPaintEvent *) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    void reload();
    void arrange();
    void clearAverages();

    AppState &m_state;
    Repository &m_repo;
    QLabel *m_empty = nullptr;
    Card *m_averages = nullptr;
    QLabel *m_averagesTitle = nullptr;
    QGridLayout *m_averagesGrid = nullptr;
    Card *m_compare = nullptr;
    QLabel *m_compareTitle = nullptr;
    QVBoxLayout *m_highlights = nullptr;
    QLabel *m_compareEmpty = nullptr;
    EarlierYearsTable *m_table = nullptr;
    QBoxLayout *m_cards = nullptr;
    QVBoxLayout *m_left = nullptr;
    QVBoxLayout *m_right = nullptr;
    Card *m_records = nullptr;
    QVBoxLayout *m_recordRows = nullptr;
    QList<RecordRows::Look> m_recordLooks;
    int m_recordLabelWidth = 0;
    int m_recordValueWidth = 0;
    Card *m_sky = nullptr;
    QGridLayout *m_skyGrid = nullptr;
    QWidget *m_holder = nullptr;
    bool m_wide = false;
    bool m_arranged = false;
};

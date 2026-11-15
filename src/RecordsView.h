#pragma once

#include <QList>
#include <QWidget>

#include "Records.h"

class AppState;
class Card;
class QBoxLayout;
class QVBoxLayout;
class Repository;

// The Records tab (plan 2.6): three cards, Records, Streaks, and Hot and cold days.
// - A record that points at a day is a 44 px button row with a chevron that opens it, 8 apart
//   (TB6, Z2); rows with nothing to open have no chevron and aren't buttons.
// - The label, then the value in Semibold (TB5). Values line up in one column per card; when
//   a card is too narrow, every value goes under its label.
// - Dates leave out the weekday, and the year when the period is within one year.
// - Two columns in Wide windows (Records | Streaks over Hot and cold days), one otherwise;
//   cards at most 640 wide (RZ10).
class RecordsView : public QWidget
{
    Q_OBJECT

public:
    // Hidden in a page stack, the page answers at once (PageHints).
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    int heightForWidth(int width) const override;
    RecordsView(AppState &state, Repository &repo, QWidget *parent = nullptr);

signals:
    void dayActivated(const QDate &date);

protected:
    void paintEvent(QPaintEvent *) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    void reload();
    void arrange();
    void placeRows();

    AppState &m_state;
    Repository &m_repo;
    QList<Records::Item> m_items;
    QList<Card *> m_cards;
    QList<QVBoxLayout *> m_rowLists;
    QWidget *m_empty = nullptr;
    QBoxLayout *m_columns = nullptr;
    QWidget *m_holder = nullptr;
    QVBoxLayout *m_left = nullptr;
    QVBoxLayout *m_right = nullptr;
    bool m_wide = false;
    bool m_stacked = false;          // values under their labels
    bool m_arranged = false;
};

#pragma once

#include <QDate>
#include <QWidget>

class DatePicker;
class FieldError;
class QLineEdit;
class QPushButton;
class QStackedLayout;

// Asks for a date: typed in a box, or clicked in the calendar under it; the two stay in step.
// Shown by PanelHost, with its buttons pinned at the card's bottom (footer()).
class GoToDatePanel : public QWidget
{
    Q_OBJECT

public:
    explicit GoToDatePanel(const QDate &start, QWidget *parent = nullptr);

    // [Go to date] (primary) and [Cancel], the action on the left and the safe answer on the
    // right (DLG3, B2). PanelHost takes it.
    QWidget *footer() const { return m_footer; }

signals:
    void dateChosen(const QDate &date);
    void cancelled();

private:
    void tryAccept();
    void showHint();

    QLineEdit *m_input = nullptr;
    FieldError *m_error = nullptr;
    QStackedLayout *m_hintOrError = nullptr;
    DatePicker *m_calendar = nullptr;
    QWidget *m_footer = nullptr;
};

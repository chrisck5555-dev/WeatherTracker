#pragma once

#include <QDate>
#include <QWidget>

class HoverFade;
class QLabel;
class QPushButton;

// The Go to date panel's calendar, drawn like the Month view (CAL1, K3): [Previous] the
// month's name [Next], the weekday names, then six weeks of day tiles (CAL3), each 44 high
// (Z1) and 4 apart. The chosen day is accent-filled, today outlined, other months' days muted.
// One Tab stop; the arrow keys move the day (F2), Page Up and Page Down the month, and Enter
// goes there. A click chooses a day.
class DatePicker : public QWidget
{
    Q_OBJECT

public:
    explicit DatePicker(const QDate &date, QWidget *parent = nullptr);

    QDate date() const { return m_date; }
    void setDate(const QDate &date);           // shows its month

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void dateChanged(const QDate &date);       // she clicked or moved to a day
    void activated(const QDate &date);         // Enter on a day

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void choose(const QDate &date);
    void showMonth(int year, int month);
    QDate gridStart() const;
    QRectF tileRect(int index) const;
    int indexAt(const QPointF &pos) const;
    int gridTop() const;
    void updateAccessibleText();

    QDate m_date;
    int m_year = 0, m_month = 0;               // the month shown
    QPushButton *m_prev = nullptr;
    QPushButton *m_next = nullptr;
    QLabel *m_title = nullptr;
    HoverFade *m_hover = nullptr;
    QDate m_pressDate;
};

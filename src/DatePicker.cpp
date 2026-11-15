#include "DatePicker.h"

#include <QAccessible>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>

#include "CalendarTile.h"
#include "Design.h"
#include "HoverFade.h"
#include "Icons.h"
#include "PeriodMath.h"
#include "Typography.h"

namespace {
constexpr int kGap = 4;                                   // S1: between tiles
constexpr int kRowHeight = Design::kTarget;               // Z1
constexpr int kCellMin = Design::kTarget;
constexpr int kInset = 4;                                 // Today's outline is 2 px outside, 2 wide
int weekdayHeight() { return Design::type(Design::TextStyle::Caption).lineHeight; }
}

DatePicker::DatePicker(const QDate &date, QWidget *parent) : QWidget(parent)
{
    setFocusPolicy(Qt::TabFocus);                         // F1: the tint only with the keyboard
    setAccessibleName("Calendar");
    m_prev = new QPushButton("Previous", this);
    m_prev->setIcon(Icons::icon("chevron_left"));
    m_prev->setToolTip("The month before (Page Up)");
    m_next = new QPushButton("Next", this);
    m_next->setIcon(Icons::icon("chevron_right"));
    m_next->setProperty("wtIconAfter", true);             // the chevron after the word
    m_next->setToolTip("The month after (Page Down)");
    for (QPushButton *b : {m_prev, m_next}) {
        b->setAutoDefault(false);
        b->setFocusPolicy(Qt::TabFocus);
    }
    m_title = new QLabel(this);
    m_title->setFont(semibold(tabularDigits(font())));
    m_title->setAlignment(Qt::AlignCenter);
    connect(m_prev, &QPushButton::clicked, this, [this] {
        const QDate d = QDate(m_year, m_month, 1).addMonths(-1);
        showMonth(d.year(), d.month());
    });
    connect(m_next, &QPushButton::clicked, this, [this] {
        const QDate d = QDate(m_year, m_month, 1).addMonths(1);
        showMonth(d.year(), d.month());
    });
    m_hover = new HoverFade(this, [this](const QPointF &pos) { return indexAt(pos); });
    setDate(date.isValid() ? date : QDate::currentDate());
}

void DatePicker::setDate(const QDate &date)
{
    if (!date.isValid())
        return;
    m_date = date;
    showMonth(date.year(), date.month());
}

void DatePicker::choose(const QDate &date)
{
    if (!date.isValid() || date == m_date)
        return;
    m_date = date;
    if (date.year() != m_year || date.month() != m_month)
        showMonth(date.year(), date.month());
    else
        update();
    updateAccessibleText();
    emit dateChanged(date);
}

void DatePicker::showMonth(int year, int month)
{
    m_year = year;
    m_month = month;
    m_title->setText(QLocale().toString(QDate(year, month, 1), "MMMM yyyy"));   // CF1
    m_hover->recheck();
    update();
}

QDate DatePicker::gridStart() const { return PeriodMath::monthGridStart(m_year, m_month); }

int DatePicker::gridTop() const { return kRowHeight + Design::kGapButtons + weekdayHeight() + kGap; }

QSize DatePicker::sizeHint() const
{
    const int w = 7 * 64 + 6 * kGap + 2 * kInset;
    return {w, gridTop() + 6 * kRowHeight + 5 * kGap + kInset};
}

QSize DatePicker::minimumSizeHint() const
{
    const int buttons = m_prev->sizeHint().width() + m_next->sizeHint().width() + 2 * Design::kGapButtons;
    const int w = std::max(7 * kCellMin + 6 * kGap + 2 * kInset, buttons + m_title->sizeHint().width());
    return {w, gridTop() + 6 * kRowHeight + 5 * kGap + kInset};
}

void DatePicker::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    const QSize pb = m_prev->sizeHint(), nb = m_next->sizeHint();
    m_prev->setGeometry(0, 0, pb.width(), kRowHeight);
    m_next->setGeometry(width() - nb.width(), 0, nb.width(), kRowHeight);
    m_title->setGeometry(pb.width() + Design::kGapButtons, 0,
                         width() - pb.width() - nb.width() - 2 * Design::kGapButtons, kRowHeight);
    m_hover->recheck();
}

QRectF DatePicker::tileRect(int index) const
{
    const double w = (width() - 2.0 * kInset - 6.0 * kGap) / 7.0;
    const int row = index / 7, col = index % 7;
    return {kInset + col * (w + kGap), double(gridTop() + row * (kRowHeight + kGap)), w,
            double(kRowHeight)};
}

int DatePicker::indexAt(const QPointF &pos) const
{
    for (int i = 0; i < 42; ++i)
        if (tileRect(i).contains(pos))
            return i;
    return -1;
}

void DatePicker::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    // Weekday names, as the Month view's (CF2).
    const QFont caption = textFont(Design::TextStyle::Caption, font());
    p.setFont(caption);
    p.setPen(palette().color(QPalette::WindowText));
    const QDate start = gridStart();
    for (int col = 0; col < 7; ++col) {
        const QRectF t = tileRect(col);
        const QRectF r(t.left(), kRowHeight + Design::kGapButtons, t.width(), weekdayHeight());
        p.drawText(r, Qt::AlignCenter, QLocale().dayName(start.addDays(col).dayOfWeek(), QLocale::ShortFormat));
    }
    const QFont number = tabularDigits(font());
    for (int i = 0; i < 42; ++i) {
        const QDate d = start.addDays(i);
        CalendarTile::State s;
        s.selected = d == m_date;
        s.focus = s.selected && hasFocus();
        s.pressed = d == m_pressDate;
        s.muted = d.month() != m_month;
        s.hover = m_hover->amount(i);
        const QRectF tile = tileRect(i);
        const QColor text = CalendarTile::paint(p, tile, s);
        p.setFont(s.selected ? semibold(number) : number);
        p.setPen(text);
        p.drawText(CalendarTile::contents(tile, s), Qt::AlignCenter, QString::number(d.day()));
    }
    const qint64 today = start.daysTo(QDate::currentDate());
    if (today >= 0 && today < 42)
        CalendarTile::paintToday(p, tileRect(int(today)));
}

void DatePicker::mousePressEvent(QMouseEvent *event)
{
    const int i = indexAt(event->position());
    m_pressDate = i >= 0 ? gridStart().addDays(i) : QDate();
    update();
    event->accept();
}

void DatePicker::mouseReleaseEvent(QMouseEvent *event)
{
    const QDate pressed = m_pressDate;
    m_pressDate = QDate();
    update();
    const int i = indexAt(event->position());
    if (pressed.isValid() && i >= 0 && gridStart().addDays(i) == pressed)   // M7
        choose(pressed);
    event->accept();
}

void DatePicker::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Left:     choose(m_date.addDays(-1)); break;
    case Qt::Key_Right:    choose(m_date.addDays(1)); break;
    case Qt::Key_Up:       choose(m_date.addDays(-7)); break;
    case Qt::Key_Down:     choose(m_date.addDays(7)); break;
    case Qt::Key_PageUp:   choose(m_date.addMonths(-1)); break;
    case Qt::Key_PageDown: choose(m_date.addMonths(1)); break;
    case Qt::Key_Return:
    case Qt::Key_Enter:    emit activated(m_date); break;
    default:               QWidget::keyPressEvent(event); return;
    }
    event->accept();
}

void DatePicker::focusInEvent(QFocusEvent *event)
{
    QWidget::focusInEvent(event);
    if (m_date.year() != m_year || m_date.month() != m_month)
        showMonth(m_date.year(), m_date.month());        // the chosen day is where focus is
    updateAccessibleText();
    update();
}

void DatePicker::focusOutEvent(QFocusEvent *event)
{
    QWidget::focusOutEvent(event);
    update();
}

void DatePicker::updateAccessibleText()
{
    setAccessibleDescription(QLocale().toString(m_date, QLocale::LongFormat));   // F3
    if (hasFocus()) {
        QAccessibleEvent e(this, QAccessible::DescriptionChanged);
        QAccessible::updateAccessibility(&e);
    }
}

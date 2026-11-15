#include "RecordRows.h"

#include <QFontMetrics>
#include <QPainter>
#include <QStyleOptionButton>
#include <QStylePainter>

#include "Design.h"
#include "Icons.h"
#include "Typography.h"

namespace RecordRows {

QFont labelFont(const QFont &base) { return textFont(Design::TextStyle::Body, base); }
QFont valueFont(const QFont &base) { return semibold(tabularDigits(labelFont(base))); }   // TB5, T5

bool needsStacking(const QFont &base, int labelWidth, int valueWidth, int inner)
{
    Q_UNUSED(base);
    return 2 * kPad + labelWidth + kValueGap + valueWidth + kChevron + kPad > inner;
}

namespace {

int rowHeight(const QWidget *w, const Look &look)
{
    const int line = QFontMetrics(labelFont(w->font())).height();
    const int h = look.stacked ? 2 * line + Design::kGapButtons / 2 : line;
    return std::max(Design::kTarget, h + 2 * Design::kGapButtons);          // Z1, TB6
}

void drawRow(QPainter &p, const QRect &r, const Look &look, const QColor &color, const QWidget *w)
{
    const QFont lf = labelFont(w->font());
    const QFont vf = valueFont(w->font());
    const int right = r.right() - kPad - (look.chevron ? kChevron + kPad : 0);
    p.setPen(color);
    if (look.stacked) {
        const int line = QFontMetrics(lf).height();
        const int top = r.top() + (r.height() - (2 * line + Design::kGapButtons / 2)) / 2;
        p.setFont(lf);
        p.drawText(QRect(r.left() + kPad, top, right - r.left() - kPad, line),
                   Qt::AlignLeft | Qt::AlignVCenter, look.label);
        p.setFont(vf);
        p.drawText(QRect(r.left() + kPad, top + line + Design::kGapButtons / 2, right - r.left() - kPad, line),
                   Qt::AlignLeft | Qt::AlignVCenter,
                   QFontMetrics(vf).elidedText(look.value, Qt::ElideRight, right - r.left() - kPad));
    } else {
        p.setFont(lf);
        p.drawText(QRect(r.left() + kPad, r.top(), look.labelWidth, r.height()),
                   Qt::AlignLeft | Qt::AlignVCenter, look.label);
        p.setFont(vf);
        const int x = r.left() + kPad + look.labelWidth + kValueGap;
        p.drawText(QRect(x, r.top(), right - x, r.height()), Qt::AlignLeft | Qt::AlignVCenter,
                   QFontMetrics(vf).elidedText(look.value, Qt::ElideRight, right - x));
    }
    if (look.chevron) {
        const QPixmap chevron = Icons::pixmap("chevron_right", kChevron, color, false, w->devicePixelRatioF());
        p.drawPixmap(QPoint(r.right() - kPad - kChevron + 1, r.top() + (r.height() - kChevron) / 2), chevron);
    }
}

} // namespace

Button::Button(const Look &look) : m_look(look)
{
    setAccessibleName(look.label + ": " + look.value);
    setToolTip("Open this day.");
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void Button::setLook(const Look &look)
{
    m_look = look;
    updateGeometry();
    update();
}

QSize Button::sizeHint() const { return {200, rowHeight(this, m_look)}; }

void Button::paintEvent(QPaintEvent *)
{
    QStylePainter p(this);
    QStyleOptionButton opt;
    initStyleOption(&opt);
    opt.text.clear();
    opt.icon = QIcon();
    p.drawControl(QStyle::CE_PushButtonBevel, opt);
    p.setRenderHint(QPainter::Antialiasing);
    drawRow(p, rect(), m_look, palette().color(isEnabled() ? QPalette::ButtonText : QPalette::PlaceholderText), this);
}

Line::Line(const Look &look) : m_look(look)
{
    setAccessibleName(look.label + ": " + look.value);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void Line::setLook(const Look &look)
{
    m_look = look;
    updateGeometry();
    update();
}

QSize Line::sizeHint() const { return {200, rowHeight(this, m_look)}; }

void Line::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    drawRow(p, rect(), m_look, palette().color(QPalette::WindowText), this);
}

} // namespace RecordRows

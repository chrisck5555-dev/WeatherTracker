#include "PanelHost.h"

#include <QApplication>
#include <QEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollArea>
#include <QScrollBar>
#include <QShortcut>
#include <QTimer>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>
#include <memory>

#include "ClayPaint.h"
#include "Design.h"
#include "FrameLog.h"
#include "Glass.h"
#include "Motion.h"
#include "ThemeManager.h"

namespace {

// The card: glass (G2, G3), or solid where glass is off (G9). Tab stays inside it (KB8).
class PanelCard : public QWidget
{
public:
    PanelCard(GlassBackdrop *backdrop, QWidget *parent) : QWidget(parent), m_backdrop(backdrop)
    {
        setAttribute(Qt::WA_NoMousePropagation);       // clicks on the card never close it
        setProperty("wtFloats", true);                 // the layout check: it floats on purpose
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        Glass::paintShape(p, this, QRectF(rect()), ClayPaint::cardRadius(), m_backdrop, true);
    }

    bool focusNextPrevChild(bool next) override
    {
        QWidget *from = QApplication::focusWidget();
        if (!from || !isAncestorOf(from))
            return QWidget::focusNextPrevChild(next);
        QWidget *w = from;
        do {
            w = next ? w->nextInFocusChain() : w->previousInFocusChain();
        } while (w != from && !(isAncestorOf(w) && w->isVisible() && w->isEnabled()
                                && (w->focusPolicy() & Qt::TabFocus) && !w->focusProxy()));
        if (w != from)
            w->setFocus(next ? Qt::TabFocusReason : Qt::BacktabFocusReason);
        return true;
    }

private:
    GlassBackdrop *m_backdrop;
};

// The strip the pinned buttons sit in. While the part above scrolls, a 1 px line marks where
// it meets the strip (SC4's hard edge; 3 px in high contrast, E2).
class FooterBox : public QWidget
{
public:
    FooterBox(QScrollArea *scroll) : m_scroll(scroll) {}

protected:
    void paintEvent(QPaintEvent *) override
    {
        if (m_scroll->verticalScrollBar()->maximum() <= 0)
            return;
        QPainter p(this);
        const int line = ClayPaint::outlineWidth();
        const QColor c = ThemeManager::instance() ? ThemeManager::instance()->colors().border
                                                  : palette().color(QPalette::Mid);
        p.fillRect(QRect(0, 0, width(), line), c);
    }

private:
    QScrollArea *m_scroll;
};

} // namespace

PanelHost::PanelHost(QWidget *parent, GlassBackdrop *backdrop, std::function<int()> top)
    : QWidget(parent)
    , m_backdrop(backdrop)
    , m_top(std::move(top))
{
    setFocusPolicy(Qt::NoFocus);
    setProperty("wtFloats", true);
    m_card = new PanelCard(backdrop, this);
    auto *layout = new QVBoxLayout(m_card);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    // Taller content than the room scrolls inside the card (RZ3).
    m_scroll = new QScrollArea;
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setWidgetResizable(true);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->viewport()->setAutoFillBackground(false);
    m_scroll->setAutoFillBackground(false);
    m_scroll->setStyleSheet("QScrollArea { background: transparent; }");
    layout->addWidget(m_scroll, 1);
    m_footerBox = new FooterBox(m_scroll);
    auto *fl = new QVBoxLayout(m_footerBox);
    fl->setContentsMargins(Design::kPadCard, Design::kPadCard, Design::kPadCard, Design::kPadCard);
    layout->addWidget(m_footerBox);
    m_footerBox->hide();
    connect(m_scroll->verticalScrollBar(), &QScrollBar::rangeChanged, m_footerBox,
            qOverload<>(&QWidget::update));

    auto *esc = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    esc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(esc, &QShortcut::activated, this, &PanelHost::closePanel);

    parent->installEventFilter(this);
    setGeometry(parent->rect());

    // While the card grows, the real card is already there (focused, taking keys and clicks)
    // and this veil above it shows the picture growing over what was under it.
    struct Veil : QWidget {
        std::function<void(QPainter &)> paint;
        explicit Veil(QWidget *parent) : QWidget(parent)
        {
            setAttribute(Qt::WA_TransparentForMouseEvents);
            setFocusPolicy(Qt::NoFocus);
        }
        void paintEvent(QPaintEvent *) override { QPainter p(this); if (paint) paint(p); }
    };
    auto *veil = new Veil(this);
    veil->paint = [this](QPainter &p) {
        const QRect c = m_card->geometry();
        const int reach = Design::kElevationPanel;            // room for the shadow
        p.setClipRect(c.adjusted(-reach, -reach, reach, reach));
        p.drawPixmap(0, 0, m_under);
        const double t = m_grow.currentValue().toDouble();
        const double e = 1 - std::pow(1 - t, 3);              // M4: entering eases out
        const double s = Motion::level() == Motion::Level::Full ? 0.94 + 0.06 * e : 1.0;
        const QPointF o = growOrigin();
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        p.setOpacity(e);
        p.translate(o);
        p.scale(s, s);
        p.translate(-o);
        if (!Glass::solid())
            Glass::drawShadow(p, QRectF(c), ClayPaint::cardRadius(), Design::kElevationPanel);
        p.drawPixmap(c.topLeft(), m_picture);
    };
    m_veil = veil;
    m_veil->hide();

    m_grow.setStartValue(0.0);
    m_grow.setEndValue(1.0);
    connect(&m_grow, &QVariantAnimation::valueChanged, this, [this] {
        if (m_growing)
            m_veil->update();
        else
            update();
        FrameLog::frame("panel");
    });
    connect(&m_grow, &QVariantAnimation::finished, this, &PanelHost::endGrow);
    hide();
}

QPointF PanelHost::growOrigin() const
{
    const QRect c = m_card->geometry();
    if (!m_anchor)
        return {c.left() + c.width() / 2.0, double(c.top())};  // Ctrl+K: from its top centre
    const int left = mapFrom(window(), m_anchor->mapTo(window(), QPoint(0, 0))).x();
    return {std::abs(left - c.left()) <= 1 ? c.left() : c.right() + 1.0, double(c.top())};
}

void PanelHost::startGrow(bool opening)
{
    m_grow.stop();
    if (m_growing || m_shrinking) {                   // M5: a new one ends the old at once
        m_veil->hide();
        m_growing = m_shrinking = false;
        m_picture = QPixmap();
        setAttribute(Qt::WA_TransparentForMouseEvents, false);
    }
    const Motion::Level level = Motion::level();
    if (level == Motion::Level::Off || Motion::lastInputWasKeyboard() || !m_card->isVisible()) {
        if (!opening)
            hide();
        return;
    }
    QCoreApplication::sendPostedEvents(nullptr, QEvent::LayoutRequest);
    if (opening)
        place();                                      // its final size, before the picture
    m_picture = m_card->grab();
    m_growing = opening;
    m_shrinking = !opening;
    if (opening) {
        m_veil->setGeometry(rect());
        m_veil->show();
        m_veil->raise();
    } else {
        m_card->hide();
        setAttribute(Qt::WA_TransparentForMouseEvents);       // clicks reach the window at once
    }
    m_grow.setDuration(level == Motion::Level::Reduced ? 120 : opening ? 150 : 100);
    FrameLog::start("panel");
    m_grow.start();
}

void PanelHost::endGrow()
{
    FrameLog::stop("panel");
    m_grow.stop();
    m_veil->hide();
    m_picture = QPixmap();
    m_under = QPixmap();
    const bool wasShrinking = m_shrinking;
    m_growing = m_shrinking = false;
    setAttribute(Qt::WA_TransparentForMouseEvents, false);
    if (wasShrinking) {
        if (!m_content)
            hide();
        return;
    }
    update();
}

void PanelHost::setUnderlying(QWidget *widget)
{
    m_underlying = widget;
}

void PanelHost::showPanel(QWidget *content, const QSize &preferred, QWidget *anchor,
                          QWidget *footer)
{
    if (m_content)
        closePanel();

    m_previousFocus = QApplication::focusWidget();
    m_content = content;
    m_preferred = preferred;
    m_anchor = anchor;
    // S2: 16 from the card's edge to what's inside it.
    auto *inner = new QWidget;
    inner->setAutoFillBackground(false);
    auto *v = new QVBoxLayout(inner);
    v->setContentsMargins(Design::kPadCard, Design::kPadCard, Design::kPadCard,
                          footer ? 0 : Design::kPadCard);
    v->addWidget(content);
    m_scroll->setWidget(inner);
    inner->setAutoFillBackground(false);              // setWidget() turns it on: keep the glass
    inner->installEventFilter(this);                  // the card follows its content's height
    content->installEventFilter(this);
    content->show();
    if (footer) {
        m_footerBox->layout()->addWidget(footer);
        footer->show();
    }
    m_footerBox->setVisible(footer != nullptr);

    setGeometry(parentWidget()->rect());
    if (Motion::level() != Motion::Level::Off && !Motion::lastInputWasKeyboard())
        m_under = parentWidget()->grab();             // what the card grows over
    show();
    raise();
    m_card->show();                                   // a shrink before may have hidden it
    place();
    content->setFocus();
    place();
    startGrow(true);
    QTimer::singleShot(0, this, &PanelHost::place);   // again, once everything is polished
    emit opened();
}

void PanelHost::closePanel()
{
    if (!m_content)
        return;
    if (m_growing)
        endGrow();
    startGrow(false);                                 // a picture of the card shrinks away
    m_content = nullptr;                    // isOpen() is false from here on
    if (QWidget *inner = m_scroll->takeWidget()) {
        inner->hide();
        inner->deleteLater();               // may be running inside the content's own signal
    }
    while (QLayoutItem *item = m_footerBox->layout()->takeAt(0)) {   // after the picture
        if (QWidget *w = item->widget()) {
            w->hide();
            w->deleteLater();
        }
        delete item;
    }
    m_footerBox->hide();
    if (!m_shrinking)
        hide();
    if (m_previousFocus)
        m_previousFocus->setFocus();
    emit closed();
}

void PanelHost::setAvoid(const QRect &area)
{
    m_avoid = area;
    place();
}

QRect PanelHost::cardGeometry() const { return m_card->geometry(); }

void PanelHost::place()
{
    if (!m_content)
        return;
    const int margin = Design::kWindowMargin;                     // L8
    QRect area = rect().adjusted(margin, 0, -margin, -margin);
    if (!m_avoid.isNull()) {                          // the tour card: use the side without it
        if (m_avoid.center().x() > width() / 2)
            area.setRight(m_avoid.left() - margin);
        else
            area.setLeft(m_avoid.right() + margin);
    }
    area.setTop(std::max(margin, m_top ? m_top() : margin));      // G6: below the bars
    const int w = std::min(kPanelWidth, area.width());
    QWidget *inner = m_scroll->widget();
    int wanted = m_preferred.height();
    if (inner && inner->layout()) {
        inner->layout()->activate();
        QLayout *l = inner->layout();
        wanted = l->hasHeightForWidth() ? l->totalHeightForWidth(w) : l->totalSizeHint().height();
    }
    if (m_footerBox->isVisibleTo(m_card))
        wanted += m_footerBox->sizeHint().height();
    wanted += 2 * ClayPaint::outlineWidth();          // the contents sit inside the outline
    const int h = std::min(std::max(wanted, Design::kTarget), area.height());
    int x = area.left() + (area.width() - w) / 2;                 // Ctrl+K: centred (G8)
    if (m_anchor && m_avoid.isNull()) {                           // G8: lined up with its button
        const int left = mapFrom(window(), m_anchor->mapTo(window(), QPoint(0, 0))).x();
        const int right = left + m_anchor->width();
        x = left + w <= area.right() + 1 ? left : right - w;      // its right edge, if need be
        x = std::clamp(x, area.left(), std::max(area.left(), area.right() + 1 - w));
    }
    // The contents stay inside the card's outline (E2: 1 px, 3 in high contrast).
    const int ow = ClayPaint::outlineWidth();
    m_card->layout()->setContentsMargins(ow, ow, ow, ow);
    m_card->setGeometry(x, area.top(), w, h);
    update();
}

void PanelHost::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    if (m_growing)
        return;
    if (m_shrinking) {
        const double t = m_grow.currentValue().toDouble();
        const double e = 1 - t * t;                   // M4: leaving eases in
        const bool moves = Motion::level() == Motion::Level::Full;
        const double s = moves ? 0.94 + 0.06 * e : 1.0;
        const QPointF o = growOrigin();
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        p.setOpacity(e);
        p.translate(o);
        p.scale(s, s);
        p.translate(-o);
        if (!Glass::solid())
            Glass::drawShadow(p, QRectF(m_card->geometry()), ClayPaint::cardRadius(),
                              Design::kElevationPanel);
        p.drawPixmap(m_card->geometry().topLeft(), m_picture);
        return;
    }
    if (!m_content || Glass::solid())
        return;                                       // no dim (DLG7); high contrast: no shadow
    Glass::drawShadow(p, QRectF(m_card->geometry()), ClayPaint::cardRadius(), Design::kElevationPanel);
}

void PanelHost::mousePressEvent(QMouseEvent *event)
{
    m_pressedOutside = !m_card->geometry().contains(event->pos());
    event->accept();
}

void PanelHost::mouseReleaseEvent(QMouseEvent *event)
{
    // Close on release, and only if the press was also outside: no click-through.
    const bool outside = !m_card->geometry().contains(event->pos());
    const bool close = m_pressedOutside && outside;
    m_pressedOutside = false;
    event->accept();
    if (close)
        closePanel();
}

void PanelHost::wheelEvent(QWheelEvent *event)
{
    event->accept();                                  // the page doesn't scroll under a panel
}

bool PanelHost::eventFilter(QObject *watched, QEvent *event)
{

    if (watched == parentWidget() && event->type() == QEvent::Resize) {
        setGeometry(parentWidget()->rect());
        place();
    } else if (m_content && (watched == m_scroll->widget() || watched == m_content)
               && event->type() == QEvent::LayoutRequest) {
        QTimer::singleShot(0, this, &PanelHost::place);   // after the content has laid out
    }
    return QWidget::eventFilter(watched, event);
}

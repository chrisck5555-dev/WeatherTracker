#include "ViewTransition.h"

#include <QCoreApplication>
#include <QPainter>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <QImage>
#include <QWidget>

#include "Artwork.h"
#include "FrameLog.h"
#include "Motion.h"

// Draws the two pictures over the window's background. Always fully covered.
class ViewTransition::Cover : public QWidget
{
public:
    explicit Cover(QWidget *parent) : QWidget(parent)
    {
        setAttribute(Qt::WA_OpaquePaintEvent);
        setAttribute(Qt::WA_TransparentForMouseEvents);   // clicks go to the real view
        setFocusPolicy(Qt::NoFocus);
        setObjectName("viewTransitionCover");
    }

    QPixmap from, to;          // the view before and after the change
    QPixmap background;        // the window's own background behind them (Artwork::paintPage)
    Kind kind = Kind::Forward;
    bool reduced = false;
    QPointF origin;            // zooms grow out of here (cover coordinates)
    QRegion still;             // rows that are the same on both pages: they don't move
    double ms = 0;             // time since the start

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        p.drawPixmap(0, 0, background);         // the background never moves
        if (to.isNull()) {                       // captured, change not shown yet
            p.drawPixmap(0, 0, from);
            return;
        }
        // What is the same on both pages (a "Nothing is recorded" line, an empty card) stays
        // put; only what changes moves (Chris, 2026-11-15).
        if (!still.isEmpty()) {
            p.save();
            p.setClipRegion(still);
            p.drawPixmap(0, 0, to);
            p.restore();
            p.setClipRegion(QRegion(rect()) - still);
        }
        auto ease = [](double t) { t = std::clamp(t, 0.0, 1.0); return 1 - std::pow(1 - t, 3); };
        if (reduced) {                           // a fade, nothing moves
            p.drawPixmap(0, 0, from);
            p.setOpacity(ease(ms / kReducedMs));
            p.drawPixmap(0, 0, to);
            return;
        }
        if (kind == Kind::Sink) {
            // The old page sinks away over the new one, which is already in place.
            const double t = ease(ms / kSinkMs);
            p.drawPixmap(0, 0, to);
            p.setOpacity(1 - t);
            p.drawPixmap(QPointF(0, kSink * t), from);
            return;
        }
        // The old page fades out over the window's background in 80 ms; the new one fades in
        // from 40 ms as it moves into place, so the two barely overlap (no double picture).
        // One movement for both pages, so nothing pauses halfway: the old page carries on
        // the way the new one comes, fading out in 80 ms; the new one fades in from 40 ms
        // (straight fades, so the two never dim the screen together).
        const double t = ease(ms / kStepMs);
        const double outA = 1 - std::clamp(ms / kFadeOutMs, 0.0, 1.0);
        const double inA = std::clamp((ms - kFadeOutMs / 2.0) / 100.0, 0.0, 1.0);
        auto zoom = [&](double scale) {
            p.translate(origin);
            p.scale(scale, scale);
            p.translate(-origin);
        };
        p.save();
        p.setOpacity(outA);
        switch (kind) {
        case Kind::Forward:  p.drawPixmap(QPointF(-kMove * t, 0), from); break;
        case Kind::Backward: p.drawPixmap(QPointF(kMove * t, 0), from); break;
        case Kind::ZoomIn:   zoom(1 + 0.04 * t); p.drawPixmap(0, 0, from); break;
        case Kind::ZoomOut:  zoom(1 - 0.04 * t); p.drawPixmap(0, 0, from); break;
        case Kind::Rise:
        case Kind::Sink:     p.drawPixmap(0, 0, from); break;
        }
        p.restore();
        p.setOpacity(inA);
        switch (kind) {
        case Kind::Forward:  p.drawPixmap(QPointF(kMove * (1 - t), 0), to); break;
        case Kind::Backward: p.drawPixmap(QPointF(-kMove * (1 - t), 0), to); break;
        case Kind::Rise:     p.drawPixmap(QPointF(0, kMove * (1 - t)), to); break;
        case Kind::ZoomIn:   zoom(0.94 + 0.06 * t); p.drawPixmap(0, 0, to); break;   // M15
        case Kind::ZoomOut:  zoom(1.04 - 0.04 * t); p.drawPixmap(0, 0, to); break;
        case Kind::Sink:     break;
        }
    }
};

ViewTransition::ViewTransition(QWidget *host)
    : QObject(host)
    , m_host(host)
{
    m_cover = new Cover(host);
    m_cover->hide();

    m_anim.setStartValue(0.0);
    m_anim.setEndValue(1.0);
    m_anim.setEasingCurve(QEasingCurve::Linear);           // the curves are in the Cover
    connect(&m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_cover->ms = v.toDouble() * m_anim.duration();
        m_cover->update();
        FrameLog::frame("page");
    });
    connect(&m_anim, &QVariantAnimation::finished, this, &ViewTransition::finish);
}

void ViewTransition::setEnabled(bool on)
{
    m_enabled = on;
    if (!on)
        finish();
}

bool ViewTransition::isPlaying() const
{
    return m_cover->isVisible();
}

void ViewTransition::setFloating(const QList<QWidget *> &widgets)
{
    m_floating.clear();
    for (QWidget *w : widgets)
        m_floating << w;
}

QPixmap ViewTransition::grab()
{
    // The views as she sees them, minus the floating widgets, and without the window's
    // background (drawn on its own, still, under both pictures).
    QList<QWidget *> hidden;
    for (const auto &w : m_floating)
        if (w && w->isVisible() && !m_withFloating) {
            w->hide();
            hidden << w;
        }
    QPixmap picture;
    if (m_content) {
        const qreal dpr = m_host->devicePixelRatioF();
        picture = QPixmap(m_rect.size() * dpr);
        picture.setDevicePixelRatio(dpr);
        picture.fill(Qt::transparent);
        const QPoint at = m_rect.topLeft() - m_content->mapTo(m_host, QPoint(0, 0));
        m_content->render(&picture, QPoint(), QRegion(QRect(at, m_rect.size())), QWidget::DrawChildren);
    } else {
        picture = m_host->grab(m_rect);
    }
    for (QWidget *w : hidden)
        w->show();
    return picture;
}

void ViewTransition::capture(QWidget *area, bool withFloating)
{
    finish();                                   // M5: never stack two animations
    m_withFloating = withFloating;
    if (!m_enabled || Motion::level() == Motion::Level::Off || !area || !area->isVisible()
        || area->size().isEmpty())
        return;
    m_rect = QRect(area->mapTo(m_host, QPoint(0, 0)), area->size());
    m_cover->background = QPixmap(m_rect.size() * m_host->devicePixelRatioF());
    m_cover->background.setDevicePixelRatio(m_host->devicePixelRatioF());
    {
        QPainter bp(&m_cover->background);
        bp.translate(-QPointF(m_rect.topLeft()));
        Artwork::paintPage(bp, QRectF(m_host->rect()), m_host->palette().color(QPalette::Window));
    }
    m_cover->from = grab();
    m_cover->to = QPixmap();
    m_cover->ms = 0;
    m_cover->setGeometry(m_rect);
    m_cover->show();                            // hides the change that follows
    m_cover->raise();
    for (const auto &w : m_floating)
        if (w && w->isVisible() && !m_withFloating)
            w->raise();
    m_captured = true;
}

void ViewTransition::play(Kind kind, const QPoint &origin)
{
    if (!m_captured)
        return;
    // Let the new view lay itself out, then take its picture (with the cover out of it).
    // A page that rearranges for its new size (the editor) asks for another layout, so a
    // few rounds settle it.
    for (int i = 0; i < 4; ++i)
        QCoreApplication::sendPostedEvents(nullptr, QEvent::LayoutRequest);
    m_cover->hide();
    m_cover->to = grab();
    m_cover->show();
    m_cover->raise();
    for (const auto &w : m_floating)
        if (w && w->isVisible() && !m_withFloating)
            w->raise();
    m_cover->kind = kind;
    // Rows that are the same on both pages stay still (steps only: a zoom changes them all).
    m_cover->still = QRegion();
    if (kind == Kind::Forward || kind == Kind::Backward) {
        const QImage a = m_cover->from.toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
        const QImage b = m_cover->to.toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
        if (a.size() == b.size()) {
            const qreal dpr = m_cover->from.devicePixelRatio();
            QRegion changed;
            int start = -1;
            for (int y = 0; y <= a.height(); ++y) {
                const bool differs = y < a.height()
                    && std::memcmp(a.constScanLine(y), b.constScanLine(y), size_t(a.bytesPerLine())) != 0;
                if (differs && start < 0)
                    start = y;
                if (!differs && start >= 0) {
                    const int top = int(std::floor(start / dpr)), bottom = int(std::ceil(y / dpr));
                    changed += QRect(0, top, m_rect.width(), bottom - top);
                    start = -1;
                }
            }
            if (changed.isEmpty()) {                  // nothing changed: nothing to move
                finish();
                return;
            }
            m_cover->still = QRegion(0, 0, m_rect.width(), m_rect.height()) - changed;
        }
    }
    m_cover->reduced = Motion::level() == Motion::Level::Reduced;
    m_cover->origin = origin.isNull() ? QPointF(m_rect.width() / 2.0, m_rect.height() / 3.0)
                                      : QPointF(origin - m_rect.topLeft());
    m_anim.stop();
    m_anim.setDuration(m_cover->reduced ? kReducedMs : kind == Kind::Sink ? kSinkMs : kStepMs);
    FrameLog::start("page");
    m_anim.start();
}

void ViewTransition::finish()
{
    FrameLog::stop("page");          // both when it ends and when it's cut short (M16)
    m_anim.stop();
    m_captured = false;
    m_cover->hide();
    m_cover->from = QPixmap();                  // free the pictures
    m_cover->to = QPixmap();
    m_cover->background = QPixmap();
}

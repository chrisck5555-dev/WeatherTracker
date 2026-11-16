#pragma once

#include <QElapsedTimer>
#include <QList>
#include <QObject>
#include <QPixmap>
#include <QPointer>
#include <QRect>
#include <QVariantAnimation>

class QWidget;

// The page-change animations of plan 3.5 (M3, M4, M13, M15). The views are pictured once
// before and once after the change, so nothing is redrawn on each frame:
//   Forward / Backward: the new page moves 24 px into place from the side it lies on
//     (later on the right, M8) over 200 ms, while the old one fades out in 80 ms.
//   ZoomIn: the new page grows from 94% to 100% out of the tile she clicked.
//   ZoomOut: the new page settles from 104% to 100%.
//   Rise: the editor or Settings rises 24 px into place over 200 ms.
//   Sink: leaving them, the old page sinks 16 px and fades over 150 ms.
// At the Reduced level (Windows' "Animation effects" off) every kind is a 120 ms fade with
// no movement; at Off nothing animates (M11, M19). A new change ends the one playing at
// once, from wherever it is (M5); clicks always reach the real views.
class ViewTransition : public QObject
{
    Q_OBJECT

public:
    enum class Kind { Forward, Backward, ZoomIn, ZoomOut, Rise, Sink };

    explicit ViewTransition(QWidget *host);     // `host`: the window area that holds the views

    void setEnabled(bool on);
    bool isEnabled() const { return m_enabled; }
    bool isPlaying() const;

    // Widgets that float above the views (the bars, the undo bar): kept out of the pictures
    // and kept on top while the animation plays.
    void setFloating(const QList<QWidget *> &widgets);
    // The widget holding all the views (above the host's background). Its pictures are taken
    // without the background, which stays still while the pages move (Chris, 2026-11-15).
    void setContent(QWidget *content) { m_content = content; }

    // `withFloating`: the floating widgets are part of the change (the editor and Settings
    // hide the bars), so they are in the pictures instead of above them.
    void capture(QWidget *area, bool withFloating = false);
    // `origin`: for ZoomIn and ZoomOut, the point (in the host) the page grows out of.
    void play(Kind kind, const QPoint &origin = QPoint());
    void finish();                              // jump to the end

    static constexpr int kStepMs = 200;         // M3: page changes 150–200 ms
    static constexpr int kFadeOutMs = 80;
    static constexpr int kSinkMs = 150;
    static constexpr int kReducedMs = 120;      // M19's Reduced level
    static constexpr int kMove = 24;            // M15
    static constexpr int kSink = 16;

private:
    class Cover;
    QPixmap grab();                             // the host as shown, inside m_rect

    QWidget *m_host;
    QPointer<QWidget> m_content;
    Cover *m_cover = nullptr;
    QList<QPointer<QWidget>> m_floating;
    QVariantAnimation m_anim;
    QRect m_rect;
    bool m_enabled = true;
    bool m_captured = false;
    bool m_withFloating = false;
};

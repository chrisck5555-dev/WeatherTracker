#pragma once

#include <QPointer>
#include <QSize>
#include <QWidget>
#include <functional>

class GlassBackdrop;
class QScrollArea;

// The floating panels: Search, Go to date and Ctrl+K (DLG6, G8). One glass card at
// elevation 32 (E1), 528 px wide or the window minus 32 (RZ3), lined up with the button that
// opened it and starting 16 below the tab row, over the page only (G6, G8). Ctrl+K's card is
// centred. Nothing is dimmed (DLG7): the window stays as it was, and a click outside the card
// or Esc closes it. Tab cycles inside the card (KB8). Content taller than the room scrolls
// inside the card.
class PanelHost : public QWidget
{
    Q_OBJECT

public:
    // `top`: where the page starts under the bars (or the window margin when they scroll).
    PanelHost(QWidget *parent, GlassBackdrop *backdrop, std::function<int()> top);

    void setUnderlying(QWidget *widget);              // kept for the tour's hooks
    // `anchor`: the button that opened it (null: centred, as Ctrl+K). `footer`: buttons pinned
    // at the card's bottom, outside the part that scrolls (Chris, 2026-11-15).
    void showPanel(QWidget *content, const QSize &preferred, QWidget *anchor = nullptr,
                   QWidget *footer = nullptr);
    void closePanel();
    bool isOpen() const { return m_content != nullptr; }
    void setAvoid(const QRect &area);                 // keep the card out of this rectangle
    QRect cardGeometry() const;

    static constexpr int kPanelWidth = 528;

signals:
    void opened();
    void closed();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void place();

    GlassBackdrop *m_backdrop;
    std::function<int()> m_top;
    QWidget *m_card = nullptr;
    QScrollArea *m_scroll = nullptr;
    QWidget *m_footerBox = nullptr;
    QWidget *m_content = nullptr;
    QPointer<QWidget> m_underlying;
    QPointer<QWidget> m_previousFocus;
    QPointer<QWidget> m_anchor;
    QSize m_preferred;
    QRect m_avoid;
    bool m_pressedOutside = false;
};

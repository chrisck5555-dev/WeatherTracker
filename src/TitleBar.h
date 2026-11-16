#pragma once

#include <QAbstractButton>
#include <QWidget>
#include <functional>

class QMainWindow;

// RZ6 (D77): the toolbar row is the window's title bar. The window draws no title bar of its
// own: its whole area is the app's, and the app answers Windows' questions about it (which
// part is a border, the caption or the maximize button), so Windows keeps the border,
// shadow, edge resizing, Aero Snap, the window menu and, on Windows 11, Snap Layouts.

// One caption button: Windows' own shape and size (46 x 32 shown, at the top of a 44 high
// target, Z1), a neutral hover tint, and red only on Close (C4). Never a Tab stop, as in
// Windows.
class CaptionButton : public QAbstractButton
{
    Q_OBJECT

public:
    enum class Kind { Minimize, Maximize, Close };
    CaptionButton(Kind kind, QWidget *parent = nullptr);

    void setMaximized(bool maximized);     // Maximize shows Restore
    // Over the maximize button Windows itself tracks the mouse (for Snap Layouts), so its
    // hover and press are set from there.
    void setNativeHover(bool on);
    void setNativePressed(bool on);
    bool nativePressed() const { return m_nativePressed; }

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    Kind m_kind;
    bool m_maximized = false;
    bool m_hover = false;
    bool m_nativeHover = false;
    bool m_nativePressed = false;
};

class TitleBar : public QObject
{
    Q_OBJECT

public:
    static constexpr int kButtonWidth = 46;
    static constexpr int kButtonHeight = 32;    // what is drawn
    static bool enabled();                      // Windows (or WT_CAPTIONS=1 for screenshots)

    // `isCaption`: whether a point (window coordinates) drags the window.
    TitleBar(QMainWindow *window, std::function<bool(const QPoint &)> isCaption);

    int width() const { return 3 * kButtonWidth; }   // the room the buttons take, top right
    void place();                                    // after the window's size or state changed
    bool nativeEvent(void *message, qintptr *result);
    int maximizedMargin() const;                     // the window's edge past the screen

private:
    QMainWindow *m_window;
    std::function<bool(const QPoint &)> m_isCaption;
    QWidget *m_buttons = nullptr;
    CaptionButton *m_min = nullptr;
    CaptionButton *m_max = nullptr;
    CaptionButton *m_close = nullptr;
};

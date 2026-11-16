#include "TitleBar.h"

#include <QEnterEvent>
#include <QHBoxLayout>
#include <QMainWindow>
#include <QPainter>
#include <QWindow>
#include <cmath>

#include "ClayPaint.h"
#include "Design.h"
#include "ThemeManager.h"

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#ifndef SM_CXPADDEDBORDER
#define SM_CXPADDEDBORDER 92
#endif
#ifndef WM_NCMOUSELEAVE
#define WM_NCMOUSELEAVE 0x02A2
#endif
#ifndef TME_NONCLIENT
#define TME_NONCLIENT 0x00000010
#endif

namespace {

// Windows' resize border, in physical pixels at the window's DPI. The DPI functions are
// looked up at run time, so the build doesn't depend on the SDK's version settings.
int frameThickness(HWND hwnd)
{
    using DpiForWindow = UINT(WINAPI *)(HWND);
    using MetricsForDpi = int(WINAPI *)(int, UINT);
    static const HMODULE user32 = GetModuleHandleW(L"user32.dll");
    static const auto dpiFor = reinterpret_cast<DpiForWindow>(
        reinterpret_cast<void *>(GetProcAddress(user32, "GetDpiForWindow")));
    static const auto metrics = reinterpret_cast<MetricsForDpi>(
        reinterpret_cast<void *>(GetProcAddress(user32, "GetSystemMetricsForDpi")));
    if (dpiFor && metrics) {
        const UINT dpi = dpiFor(hwnd);
        return metrics(SM_CXSIZEFRAME, dpi) + metrics(SM_CXPADDEDBORDER, dpi);
    }
    return GetSystemMetrics(SM_CXSIZEFRAME) + GetSystemMetrics(SM_CXPADDEDBORDER);
}

} // namespace
#endif

// ---------------- CaptionButton ----------------

CaptionButton::CaptionButton(Kind kind, QWidget *parent) : QAbstractButton(parent), m_kind(kind)
{
    setFocusPolicy(Qt::NoFocus);
    setAttribute(Qt::WA_Hover);
    switch (kind) {
    case Kind::Minimize: setAccessibleName("Minimize"); setToolTip("Minimize"); break;
    case Kind::Maximize: setAccessibleName("Maximize"); setToolTip("Maximize"); break;
    case Kind::Close:    setAccessibleName("Close"); setToolTip("Close Weather Tracker (Alt+F4)"); break;
    }
}

void CaptionButton::setMaximized(bool maximized)
{
    m_maximized = maximized;
    if (m_kind == Kind::Maximize) {
        setAccessibleName(maximized ? "Restore down" : "Maximize");
        setToolTip(maximized ? "Restore down" : "Maximize");
    }
    update();
}

void CaptionButton::setNativeHover(bool on)
{
    if (m_nativeHover != on) {
        m_nativeHover = on;
        if (!on)
            m_nativePressed = false;
        update();
    }
}

void CaptionButton::setNativePressed(bool on)
{
    m_nativePressed = on;
    update();
}

QSize CaptionButton::sizeHint() const { return {TitleBar::kButtonWidth, Design::kTarget}; }

void CaptionButton::enterEvent(QEnterEvent *event)
{
    m_hover = true;
    update();
    QAbstractButton::enterEvent(event);
}

void CaptionButton::leaveEvent(QEvent *event)
{
    m_hover = false;
    update();
    QAbstractButton::leaveEvent(event);
}

void CaptionButton::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    const auto c = ThemeManager::instance()->colors();
    const bool hover = m_hover || m_nativeHover;
    const bool pressed = isDown() || m_nativePressed;
    const QRect shown(0, 0, width(), TitleBar::kButtonHeight);
    QColor glyph = palette().color(QPalette::WindowText);
    if (hover || pressed) {
        QColor fill;
        if (m_kind == Kind::Close) {                     // Windows' close red, white glyph
            fill = QColor(0xC4, 0x2B, 0x1C);
            if (pressed)
                fill = fill.lighter(112);
            glyph = Qt::white;
        } else {                                         // a neutral tint, as Windows does
            fill = palette().color(QPalette::WindowText);
            fill.setAlphaF(pressed ? 0.12f : 0.07f);
        }
        if (ClayPaint::contrastLook()) {                 // high contrast: the accent pair
            fill = c.accent;
            glyph = c.accentText;
        }
        p.fillRect(shown, fill);
    }
    // The glyphs, 10 px, drawn on whole pixels so they stay sharp.
    p.setRenderHint(QPainter::Antialiasing, m_kind == Kind::Close);
    QPen pen(glyph, 1.0);
    pen.setCosmetic(true);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    const QPointF centre(shown.center().x() + 0.5, shown.center().y() + 0.5);
    const QRectF box(centre.x() - 5, centre.y() - 5, 10, 10);
    switch (m_kind) {
    case Kind::Minimize:
        p.drawLine(QPointF(box.left(), centre.y()), QPointF(box.right(), centre.y()));
        break;
    case Kind::Maximize:
        if (m_maximized) {
            const QRectF front = box.adjusted(0, 2, -2, 0);
            p.drawRect(front);
            p.drawLine(QPointF(box.left() + 2, box.top()), QPointF(box.right(), box.top()));
            p.drawLine(QPointF(box.right(), box.top()), QPointF(box.right(), box.bottom() - 2));
        } else {
            p.drawRect(box);
        }
        break;
    case Kind::Close:
        p.drawLine(box.topLeft(), box.bottomRight());
        p.drawLine(box.topRight(), box.bottomLeft());
        break;
    }
}

// ---------------- TitleBar ----------------

bool TitleBar::enabled()
{
#ifdef Q_OS_WIN
    return true;
#else
    return qEnvironmentVariableIsSet("WT_CAPTIONS");
#endif
}

TitleBar::TitleBar(QMainWindow *window, std::function<bool(const QPoint &)> isCaption)
    : QObject(window), m_window(window), m_isCaption(std::move(isCaption))
{
    m_buttons = new QWidget(window);                // above the whole page, panels included
    m_buttons->setProperty("wtFloats", true);
    auto *row = new QHBoxLayout(m_buttons);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(0);
    m_min = new CaptionButton(CaptionButton::Kind::Minimize);
    m_max = new CaptionButton(CaptionButton::Kind::Maximize);
    m_close = new CaptionButton(CaptionButton::Kind::Close);
    for (CaptionButton *b : {m_min, m_max, m_close})
        row->addWidget(b);
    connect(m_min, &QAbstractButton::clicked, window, &QWidget::showMinimized);
    connect(m_max, &QAbstractButton::clicked, window, [window] {
        window->isMaximized() ? window->showNormal() : window->showMaximized();
    });
    connect(m_close, &QAbstractButton::clicked, window, &QWidget::close);

#ifdef Q_OS_WIN
    // Qt draws no frame; Windows still gets a resizable, captioned window (Snap, the window
    // menu, minimize and maximize animations) and draws its shadow.
    window->setWindowFlag(Qt::FramelessWindowHint, true);
    window->winId();
    HWND hwnd = reinterpret_cast<HWND>(window->winId());
    const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    SetWindowLongPtrW(hwnd, GWL_STYLE, style | WS_CAPTION | WS_THICKFRAME | WS_SYSMENU
                                           | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
    const MARGINS shadow{0, 0, 1, 0};
    DwmExtendFrameIntoClientArea(hwnd, &shadow);
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                 SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
#endif
    place();
}

int TitleBar::maximizedMargin() const
{
#ifdef Q_OS_WIN
    if (!m_window->isMaximized())
        return 0;
    const int frame = frameThickness(reinterpret_cast<HWND>(m_window->winId()));
    return int(std::ceil(frame / m_window->devicePixelRatioF()));
#else
    return 0;
#endif
}

void TitleBar::place()
{
    // A maximized window reaches past the screen by its border: keep everything inside.
    const int m = maximizedMargin();
    if (m_window->contentsMargins() != QMargins(m, m, m, m))
        m_window->setContentsMargins(m, m, m, m);
    m_max->setMaximized(m_window->isMaximized());
    m_buttons->setGeometry(m_window->width() - m - width(), m, width(), Design::kTarget);
    m_buttons->raise();
}

bool TitleBar::nativeEvent(void *message, qintptr *result)
{
#ifdef Q_OS_WIN
    MSG *msg = static_cast<MSG *>(message);
    HWND hwnd = msg->hwnd;
    auto toLocal = [this, hwnd](LPARAM lp) {
        POINT pt{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
        ScreenToClient(hwnd, &pt);
        const qreal dpr = m_window->devicePixelRatioF();
        return QPoint(qRound(pt.x / dpr), qRound(pt.y / dpr));
    };
    auto overMax = [this](const QPoint &p) {
        return QRect(m_max->mapTo(m_window, QPoint(0, 0)), m_max->size()).contains(p);
    };
    switch (msg->message) {
    case WM_NCCALCSIZE:
        if (msg->wParam) {                          // the whole window is the app's
            *result = 0;
            return true;
        }
        break;
    case WM_NCACTIVATE:                             // no frame to repaint, so no flicker
        *result = DefWindowProcW(hwnd, msg->message, msg->wParam, -1);
        return true;
    case WM_NCHITTEST: {
        POINT pt{GET_X_LPARAM(msg->lParam), GET_Y_LPARAM(msg->lParam)};
        ScreenToClient(hwnd, &pt);
        RECT rc;
        GetClientRect(hwnd, &rc);
        if (!IsZoomed(hwnd)) {                      // Windows' own resize border width
            const int b = frameThickness(hwnd);
            const bool left = pt.x < b, right = pt.x >= rc.right - b;
            const bool top = pt.y < b, bottom = pt.y >= rc.bottom - b;
            if (top && left)     { *result = HTTOPLEFT; return true; }
            if (top && right)    { *result = HTTOPRIGHT; return true; }
            if (bottom && left)  { *result = HTBOTTOMLEFT; return true; }
            if (bottom && right) { *result = HTBOTTOMRIGHT; return true; }
            if (left)            { *result = HTLEFT; return true; }
            if (right)           { *result = HTRIGHT; return true; }
            if (bottom)          { *result = HTBOTTOM; return true; }
            if (top)             { *result = HTTOP; return true; }
        }
        const QPoint p = toLocal(msg->lParam);
        if (overMax(p)) {                           // Windows 11 shows Snap Layouts here
            *result = HTMAXBUTTON;
            return true;
        }
        if (m_isCaption && m_isCaption(p)) {
            *result = HTCAPTION;
            return true;
        }
        *result = HTCLIENT;
        return true;
    }
    case WM_NCMOUSEMOVE:
        m_max->setNativeHover(msg->wParam == HTMAXBUTTON);
        if (msg->wParam == HTMAXBUTTON) {
            TRACKMOUSEEVENT track{sizeof(TRACKMOUSEEVENT), TME_LEAVE | TME_NONCLIENT, hwnd, 0};
            TrackMouseEvent(&track);
        }
        break;
    case WM_NCMOUSELEAVE:
        m_max->setNativeHover(false);
        break;
    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONDBLCLK:
        if (msg->wParam == HTMAXBUTTON) {
            m_max->setNativePressed(true);
            *result = 0;
            return true;
        }
        break;
    case WM_NCLBUTTONUP:
        if (msg->wParam == HTMAXBUTTON) {
            const bool was = m_max->nativePressed();
            m_max->setNativePressed(false);
            if (was)
                m_window->isMaximized() ? m_window->showNormal() : m_window->showMaximized();
            *result = 0;
            return true;
        }
        break;
    default:
        break;
    }
#else
    Q_UNUSED(message);
    Q_UNUSED(result);
#endif
    return false;
}

#include "Motion.h"

#include "Display.h"

#include <QCoreApplication>
#include <QEvent>

namespace Motion {

namespace {
bool g_userEnabled = true;
bool g_keyboard = false;

class InputWatch : public QObject
{
public:
    bool eventFilter(QObject *, QEvent *event) override
    {
        switch (event->type()) {
        case QEvent::KeyPress:
            g_keyboard = true;
            break;
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonDblClick:
        case QEvent::Wheel:
            g_keyboard = false;
            break;
        default:
            break;
        }
        return false;
    }
};
}

bool lastInputWasKeyboard() { return g_keyboard; }

void watchInput()
{
    static InputWatch watch;
    qApp->installEventFilter(&watch);
}

void setUserEnabled(bool on) { g_userEnabled = on; }
bool userEnabled() { return g_userEnabled; }

Level level()
{
    if (!g_userEnabled)
        return Level::Off;
    return Display::animationsAllowed() ? Level::Full : Level::Reduced;
}

int fadeMs(int fullMs) { return level() == Level::Off ? 0 : fullMs; }
int moveMs(int fullMs) { return level() == Level::Full ? fullMs : 0; }

} // namespace Motion

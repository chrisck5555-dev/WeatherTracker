#pragma once

#include <QWidget>

// Qt's page stacks measure every page, hidden ones too, each time the visible page's layout
// changes. The calendar views measure a lot of text to answer, which made switching to
// Analytics take seconds (Chris, 2026-11-14). While a view is hidden in a window that is
// showing, it answers "nothing" at once; showing it asks again (Qt redoes the layout).
namespace PageHints {

inline bool skip(const QWidget *w)
{
    return !w->isVisible() && w->window()->isVisible();
}

} // namespace PageHints

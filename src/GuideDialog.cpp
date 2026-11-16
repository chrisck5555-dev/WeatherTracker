#include "GuideDialog.h"
#include "Design.h"
#include "Icons.h"
#include "Typography.h"

#include <QHBoxLayout>
#include <QPushButton>
#include <QTextBrowser>
#include <QVBoxLayout>

GuideDialog::GuideDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("User guide");
    setProperty("wtNoSmoke", true);           // DLG7: it asks nothing, so nothing is dimmed
    resize(Design::kParagraphMaxWidth + 2 * Design::kPadCard + 2 * 24 + 24, 660);   // T4

    QFont f = font();
    f = textFont(Design::TextStyle::Body, f);
    setFont(f);

    auto *text = new QTextBrowser;
    text->setOpenExternalLinks(false);
    text->setFrameShape(QFrame::NoFrame);
    // T6: Heading for the sections, Body for the rest; Semibold, never Bold, for emphasis.
    text->document()->setDefaultStyleSheet(
        QString("h2 { font-size: %1px; font-weight: 600; margin-top: 24px; margin-bottom: 8px; }"
                "p { margin-top: 0px; margin-bottom: 12px; }"
                "b { font-weight: 600; } td { padding: 4px 12px 4px 0px; }")
            .arg(Design::type(Design::TextStyle::Heading).px));
    text->setHtml(
        "<h2>Writing down the weather</h2>"
        "<p>Press <b>Add today's weather</b> at the top left. Fill in what you know and "
        "leave the rest empty; nothing is required. Press <b>Save</b> (or Ctrl+S) when "
        "you're done, or <b>Cancel</b> to leave without saving.</p>"
        "<p>For the wind and the gusts, press the side the wind is blowing <b>toward</b>. "
        "A forecast's “northwest wind” comes from the northwest, so it is going to the SE. "
        "To take back a choice, press <b>Clear</b> beside it.</p>"
        "<p>If a number can't be right, a short message in red says how to fix it, and the "
        "day is saved once it's fixed.</p>"
        "<p>For another day, open it on the Calendar tab and press <b>Edit this day</b> (or "
        "<b>Add this day's weather</b> if it has nothing yet). Besides the weather, each "
        "day has a <b>note</b> for anything you want to remember and a list of "
        "<b>events</b>, such as the first snow.</p>"
        "<p>To remove everything recorded for a day, open it and press <b>Delete day</b>. "
        "A message at the bottom of the window lets you <b>Undo</b> it (or press "
        "<b>Ctrl+Z</b>).</p>"

        "<h2>Looking at your days</h2>"
        "<p>On the <b>Calendar</b> tab, <b>Show</b> chooses a Day, a Week, a Month or a Year. "
        "Click a day to open it. <b>Previous</b> and <b>Next</b> move through time, and "
        "<b>Today</b> comes back. Click the title to see the month or year around it. "
        "After opening a day, <b>Back to …</b> returns to where you were.</p>"

        "<h2>Analytics</h2>"
        "<p>Averages and totals for a day, a week, a month, a season or a year, and how they "
        "compare with earlier years. For a week or longer, <b>Highlights</b> shows its "
        "hottest, coldest and wettest days (click one to open it), and <b>Sky and "
        "precipitation</b> counts the days of each kind of sky, rain and snow.</p>"

        "<h2>Charts</h2>"
        "<p>Pick <b>Temperature and rain</b>, <b>Wind</b>, <b>Pressure</b> or <b>Humidity</b>. "
        "Each line has its name at its right end. Gaps in a line are days without a "
        "recording.</p>"

        "<h2>Records</h2>"
        "<p>The hottest, coldest, wettest, snowiest and windiest days, the highest gust, the "
        "longest dry and wet streaks, and how many days were above 25 °C or below "
        "−35 °C. Choose a month, a season, a year or all time. A row with an arrow opens "
        "that day when you click it.</p>"

        "<h2>Search and Go to date</h2>"
        "<p><b>Search</b> finds days by the words in their notes or by their events; click "
        "a day to open it. <b>Go to date</b> jumps to any date: type it, like 2026-10-21 or "
        "October 21, 2026, or click it in the calendar. To close either one, press "
        "<b>Esc</b> or click outside it.</p>"

        "<h2>Keyboard shortcuts</h2>"
        "<table>"
        "<tr><td><b>Ctrl+K</b></td><td>Find anything Weather Tracker can do: type a few "
        "letters, then press Enter</td></tr>"
        "<tr><td><b>Left</b>, <b>Right</b></td><td>The day, week, month or year before or "
        "after</td></tr>"
        "<tr><td><b>Ctrl+T</b></td><td>Today</td></tr>"
        "<tr><td><b>Ctrl+N</b></td><td>Add or edit today's weather</td></tr>"
        "<tr><td><b>Ctrl+F</b></td><td>Search</td></tr>"
        "<tr><td><b>Ctrl+G</b></td><td>Go to date</td></tr>"
        "<tr><td><b>Ctrl+S</b></td><td>Save, while you're writing down a day's weather</td></tr>"
        "<tr><td><b>Ctrl+Z</b></td><td>Undo the last change</td></tr>"
        "<tr><td><b>F1</b></td><td>This guide</td></tr>"
        "<tr><td><b>F6</b></td><td>Move between the buttons at the top, the tabs and the "
        "page</td></tr>"
        "<tr><td><b>Esc</b></td><td>Close Search, Go to date or the Ctrl+K menu</td></tr>"
        "</table>"
        "<p>Hold the mouse over a button to see its key.</p>"
        "<p><b>Without a mouse:</b> <b>Tab</b> moves from one button or group to the next, "
        "and what you're on shows a blue tint. <b>Space</b> or <b>Enter</b> presses it. "
        "In the calendar, the arrow keys move from day to day (in the Year view, from month "
        "to month), <b>Page Up</b> and <b>Page Down</b> move a whole month or year, and "
        "<b>Enter</b> opens the tinted one. Windows Narrator reads out each day as you "
        "move.</p>"
        "<p><b>In the weather editor:</b> the arrow keys move between the buttons of a group, "
        "such as the wind's compass or the events. Press <b>Space</b> or <b>Enter</b> to "
        "choose the tinted one, and <b>Tab</b> to go on.</p>"

        "<h2>Settings</h2>"
        "<p>Choose metric or imperial units, the text size, and the look (soft or high "
        "contrast, light or dark), and whether the view moves a little when it changes "
        "(<b>Short animations when the view changes</b>). Your changes show at once: press "
        "<b>Done</b> to keep them, "
        "<b>Cancel</b> to put everything back, or <b>Use the default settings</b>. A new text "
        "size is used when you press Done, and Weather Tracker restarts for it. Your records "
        "are always stored in metric, so switching units never changes them.</p>"

        "<h2>Backups, and moving your data</h2>"
        "<p>We save a backup of your data every day, in "
        "<i>Documents\\Weather Tracker backups</i>, and keep the last 10 days. "
        "In <b>Settings</b> you can <b>Back up now</b>, <b>Restore from backup</b>, or "
        "<b>Save a copy</b> on a USB stick and <b>Load a copy</b> on another computer.</p>"

        "<h2>Your privacy</h2>"
        "<p>Everything you type stays on this computer. We use the internet only when you "
        "press <b>Check for updates</b>, and you can turn that off in Settings, under "
        "<b>Your privacy</b>.</p>"
        "<p><b>Erase all weather data</b> removes every day from Weather Tracker, and "
        "<b>Delete all backups</b> removes the backup files. Both ask first.</p>"

        "<h2>If something goes wrong</h2>"
        "<p>In Settings, press <b>Show my problem report</b>. It shows you the report first; "
        "press <b>Save the report</b> and attach the file to an email. It never contains "
        "your weather values or notes, and your Windows user name is replaced with "
        "&lt;user&gt;.</p>");

    auto *close = new QPushButton("Close");
    close->setIcon(Icons::icon("dismiss"));
    close->setToolTip("Close the guide (Esc)");
    close->setAutoDefault(false);
    auto *buttons = new QHBoxLayout;
    buttons->addStretch(1);
    buttons->addWidget(close);

    // T4: lines of about 60 characters.
    text->setMinimumWidth(Design::kParagraphMaxWidth + 2 * Design::kPadCard);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(Design::kPadCard);
    layout->addWidget(text, 1);
    layout->addLayout(buttons);
    connect(close, &QPushButton::clicked, this, &QDialog::accept);
}

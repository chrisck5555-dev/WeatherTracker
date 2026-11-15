#include "GoToDatePanel.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStackedLayout>
#include <QVBoxLayout>

#include "DatePicker.h"
#include "Design.h"
#include "FieldError.h"
#include "Icons.h"
#include "Typography.h"
#include "WeatherInput.h"

namespace {
QString shown(const QDate &d) { return QLocale().toString(d, "MMMM d, yyyy"); }
}

GoToDatePanel::GoToDatePanel(const QDate &start, QWidget *parent)
    : QWidget(parent)
{
    // The title names the box (FM1); Semibold Body keeps the screen to 3 text sizes (T6).
    auto *title = new QLabel("Go to date");
    title->setFont(semibold(font()));
    auto *prompt = new QLabel("Type a date, or click one in the calendar");
    prompt->setWordWrap(true);

    m_input = new QLineEdit(shown(start));
    m_input->setMinimumHeight(Design::kTarget);
    m_input->setAccessibleName("Date");
    prompt->setBuddy(m_input);
    m_input->selectAll();

    // The example sits under the box (FM11), and an error takes its place, so nothing below
    // moves (Chris, 2026-11-14).
    auto *hint = new QLabel("For example: 2026-10-21 or October 21, 2026");
    hint->setFont(textFont(Design::TextStyle::Caption, font()));
    hint->setForegroundRole(QPalette::PlaceholderText);
    hint->setWordWrap(true);
    m_error = new FieldError;
    auto *hintBox = new QWidget;
    m_hintOrError = new QStackedLayout(hintBox);
    m_hintOrError->addWidget(hint);
    m_hintOrError->addWidget(m_error);

    m_calendar = new DatePicker(start);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(title);
    layout->addSpacing(Design::kGapButtons);
    layout->addWidget(prompt);
    layout->addSpacing(Design::kGapButtons);                  // S2: a control and its label
    layout->addWidget(m_input);
    layout->addSpacing(Design::kGapButtons / 2);
    layout->addWidget(hintBox);
    layout->addSpacing(Design::kPadCard);
    layout->addWidget(m_calendar);

    // The buttons, pinned under the part that scrolls (Chris, 2026-11-15).
    auto *go = new QPushButton("Go to date");
    go->setIcon(Icons::icon("calendar_arrow_right"));
    go->setProperty("wtKind", "primary");
    go->setToolTip("Show this date (Enter)");
    auto *cancel = new QPushButton("Cancel");
    cancel->setIcon(Icons::icon("dismiss"));
    cancel->setToolTip("Close without going anywhere (Esc)");
    m_footer = new QWidget;
    auto *buttons = new QHBoxLayout(m_footer);
    buttons->setContentsMargins(0, 0, 0, 0);
    buttons->setSpacing(Design::kGapButtons);
    buttons->addStretch(1);
    buttons->addWidget(go);
    buttons->addWidget(cancel);
    for (auto *b : {go, cancel})
        b->setAutoDefault(false);

    // Typing moves the calendar (when the text is a date); clicking fills the box.
    connect(m_input, &QLineEdit::textChanged, this, [this](const QString &text) {
        showHint();
        if (const auto d = WeatherInput::parseDate(text)) {
            const QSignalBlocker block(m_calendar);
            m_calendar->setDate(*d);
        }
    });
    connect(m_calendar, &DatePicker::dateChanged, this, [this](const QDate &d) {
        const QSignalBlocker block(m_input);
        m_input->setText(shown(d));
        showHint();
    });
    connect(m_calendar, &DatePicker::activated, this, &GoToDatePanel::dateChosen);
    connect(m_input, &QLineEdit::returnPressed, this, &GoToDatePanel::tryAccept);
    connect(go, &QPushButton::clicked, this, &GoToDatePanel::tryAccept);
    connect(cancel, &QPushButton::clicked, this, &GoToDatePanel::cancelled);

    setFocusProxy(m_input);
}

void GoToDatePanel::showHint()
{
    m_error->setMessage(QString());
    m_hintOrError->setCurrentIndex(0);
}

void GoToDatePanel::tryAccept()
{
    const auto d = WeatherInput::parseDate(m_input->text());
    if (!d) {
        m_error->setMessage("We can't read that date. Try 2026-10-21 or October 21, 2026.");
        m_hintOrError->setCurrentWidget(m_error);
        return;
    }
    emit dateChosen(*d);
}

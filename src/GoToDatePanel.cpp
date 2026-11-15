#include "GoToDatePanel.h"

#include <QCalendarWidget>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStackedLayout>
#include <QVBoxLayout>

#include "FieldError.h"
#include "ThemeManager.h"
#include "WeatherInput.h"
#include "Typography.h"

namespace {
QString shown(const QDate &d) { return d.toString("MMMM d, yyyy"); }
}

GoToDatePanel::GoToDatePanel(const QDate &start, QWidget *parent)
    : QWidget(parent)
{
    QFont f = font();
    f = textFont(Design::TextStyle::Body, f);
    setFont(f);

    auto *title = new QLabel("Go to date");
    QFont tf = font();
    tf = textFont(Design::TextStyle::Body, tf);
    tf = semibold(tf);
    title->setFont(tf);

    auto *prompt = new QLabel("Type a date, or click one in the calendar:");

    m_input = new QLineEdit(shown(start));
    m_input->setMinimumHeight(48);
    m_input->selectAll();

    // The example sits under the box (FM11), and an error takes its place, so the calendar
    // never moves (Chris, 2026-11-14).
    auto *hint = new QLabel("For example: 2026-10-21 or October 21, 2026");
    hint->setFont(textFont(Design::TextStyle::Caption, font()));
    hint->setForegroundRole(QPalette::PlaceholderText);
    hint->setWordWrap(true);
    m_error = new FieldError;
    auto *hintBox = new QWidget;
    m_hintOrError = new QStackedLayout(hintBox);
    m_hintOrError->addWidget(hint);
    m_hintOrError->addWidget(m_error);

    m_calendar = new QCalendarWidget;
    m_calendar->setGridVisible(true);
    m_calendar->setFirstDayOfWeek(Qt::Sunday);
    m_calendar->setSelectedDate(start);
    m_calendar->setMinimumHeight(320);              // day cells about 44 px tall

    auto *cancel = new QPushButton("Cancel");
    auto *go = new QPushButton("Go to date");
    for (auto *b : {cancel, go}) {
        b->setMinimumSize(160, 52);
        b->setAutoDefault(false);
    }
    auto *buttons = new QHBoxLayout;
    buttons->addWidget(cancel);
    buttons->addStretch(1);
    buttons->addWidget(go);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(title);
    layout->addWidget(prompt);
    layout->addWidget(m_input);
    layout->addWidget(hintBox);
    layout->addWidget(m_calendar, 1);
    layout->addLayout(buttons);

    // Typing moves the calendar (when the text is a date); clicking fills the box.
    connect(m_input, &QLineEdit::textChanged, this, [this](const QString &text) {
        showHint();
        if (const auto d = WeatherInput::parseDate(text)) {
            const QSignalBlocker block(m_calendar);
            m_calendar->setSelectedDate(*d);
        }
    });
    connect(m_calendar, &QCalendarWidget::selectionChanged, this, [this] {
        const QSignalBlocker block(m_input);
        m_input->setText(shown(m_calendar->selectedDate()));
        showHint();
    });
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

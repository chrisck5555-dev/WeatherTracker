#include "SearchPanel.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMap>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

#include "EventTypes.h"
#include "Repository.h"
#include "Design.h"
#include "Icons.h"
#include "PanelRow.h"
#include "Typography.h"

namespace {

constexpr int kMaxResults = 200;
constexpr int kMaxShown = 50;                  // rows on screen at once

// A short piece of the note around the first match, on one line.
QString snippet(const QString &note, const QString &needle)
{
    const QString flat = note.simplified();
    const int at = flat.indexOf(needle, 0, Qt::CaseInsensitive);
    constexpr int kLength = 110;
    int start = 0;
    if (at > 40)
        start = at - 40;
    QString piece = flat.mid(start, kLength);
    if (start > 0)
        piece = QStringLiteral("…") + piece;
    if (start + kLength < flat.size())
        piece += QStringLiteral("…");
    return piece;
}

} // namespace

SearchPanel::SearchPanel(Repository &repo, QWidget *parent)
    : QWidget(parent), m_repo(repo)
{
    auto *title = new QLabel("Search notes and events");
    title->setFont(semibold(font()));                         // T6: Semibold Body
    auto *prompt = new QLabel("Type a word from a note, or the name of an event");
    prompt->setWordWrap(true);

    m_input = new QLineEdit;
    m_input->setMinimumHeight(Design::kTarget);
    m_input->setClearButtonEnabled(true);
    m_input->setAccessibleName("Search for");
    prompt->setBuddy(m_input);
    auto *hint = new QLabel("For example: frost, garden, first snow");   // FM11
    hint->setFont(textFont(Design::TextStyle::Caption, font()));
    hint->setForegroundRole(QPalette::PlaceholderText);
    hint->setWordWrap(true);

    m_status = new QLabel;
    m_status->setWordWrap(true);
    m_status->setTextFormat(Qt::PlainText);       // it repeats what she typed: never read it as HTML

    auto *results = new QWidget;
    m_list = new QVBoxLayout(results);
    m_list->setContentsMargins(0, 0, 0, 0);
    m_list->setSpacing(Design::kGapButtons);      // Z2

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(title);
    layout->addSpacing(Design::kGapButtons);
    layout->addWidget(prompt);
    layout->addSpacing(Design::kGapButtons);
    layout->addWidget(m_input);
    layout->addSpacing(Design::kGapButtons / 2);
    layout->addWidget(hint);
    layout->addSpacing(Design::kPadCard);
    layout->addWidget(m_status);
    layout->addSpacing(Design::kGapButtons);
    layout->addWidget(results);

    auto *close = new QPushButton("Close");
    close->setIcon(Icons::icon("dismiss"));
    close->setToolTip("Close the search (Esc)");
    close->setAutoDefault(false);
    m_footer = new QWidget;
    auto *buttons = new QHBoxLayout(m_footer);
    buttons->setContentsMargins(0, 0, 0, 0);
    buttons->addStretch(1);
    buttons->addWidget(close);

    // Search a moment after she stops typing, so every key does not run a query.
    m_delay = new QTimer(this);
    m_delay->setSingleShot(true);
    m_delay->setInterval(300);
    connect(m_delay, &QTimer::timeout, this, &SearchPanel::runSearch);
    connect(m_input, &QLineEdit::textChanged, m_delay, qOverload<>(&QTimer::start));
    connect(m_input, &QLineEdit::returnPressed, this, &SearchPanel::runSearch);
    connect(close, &QPushButton::clicked, this, &SearchPanel::closeRequested);

    m_status->setText("Nothing searched yet.");
    setFocusProxy(m_input);
}

void SearchPanel::runSearch()
{
    m_delay->stop();
    while (QLayoutItem *item = m_list->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    const QString needle = m_input->text().trimmed();
    if (needle.isEmpty()) {
        m_status->setText("Nothing searched yet.");
        return;
    }

    struct Hit {
        QString noteSnippet;
        QStringList events;
    };
    QMap<QDate, Hit> hits;                         // sorted by date

    for (const auto &n : m_repo.searchNotes(needle, kMaxResults))
        hits[n.date].noteSnippet = snippet(n.text, needle);

    QStringList keys;
    for (const EventType &e : eventTypes())
        if (e.label.contains(needle, Qt::CaseInsensitive))
            keys << e.key;
    for (const QDate &d : m_repo.datesWithEventKeys(keys, kMaxResults)) {
        QStringList labels;
        const QSet<QString> onDay = m_repo.events(d);
        for (const EventType &e : eventTypes())    // fixed order, as everywhere else
            if (onDay.contains(e.key))
                labels << e.label;
        hits[d].events = labels;
    }

    if (hits.isEmpty()) {
        m_status->setText("No days found for \u201c" + needle + "\u201d.");
        return;
    }

    int shown = 0;
    for (auto it = hits.constEnd(); it != hits.constBegin() && shown < kMaxShown; ++shown) {
        --it;                                      // newest day first
        QStringList lines{QLocale().toString(it.key(), "dddd, MMMM d, yyyy")};   // CF1
        if (!it->noteSnippet.isEmpty())
            lines << "Note: " + it->noteSnippet;
        if (!it->events.isEmpty())
            lines << "Events: " + it->events.join(", ");
        auto *row = new PanelRow(lines, QString(), QString(), true);
        row->setToolTip("Open this day.");
        const QDate d = it.key();
        connect(row, &QPushButton::clicked, this, [this, d] {
            if (m_done)
                return;
            m_done = true;
            emit dayChosen(d);
        });
        m_list->addWidget(row);
    }
    if (shown >= kMaxShown && hits.size() > kMaxShown)
        m_status->setText(QString("We found more than %1 days; these are the newest. "
                                  "Type more to narrow it down.").arg(kMaxShown));
    else
        m_status->setText(shown == 1 ? QString("We found 1 day. Click it to open it.")
                                     : QString("We found %1 days. Click one to open it.").arg(shown));
}

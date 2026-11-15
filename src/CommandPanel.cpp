#include "CommandPanel.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QShortcut>
#include <QVBoxLayout>

#include "Design.h"
#include "Icons.h"
#include "PanelRow.h"
#include "Typography.h"

namespace {

// Typos between two words: letters added, left out, changed or swapped with the next
// (Damerau–Levenshtein, the optimal-string-alignment form).
int distance(const QString &a, const QString &b)
{
    const int n = a.size(), m = b.size();
    QList<QList<int>> d(n + 1, QList<int>(m + 1));
    for (int i = 0; i <= n; ++i) d[i][0] = i;
    for (int j = 0; j <= m; ++j) d[0][j] = j;
    for (int i = 1; i <= n; ++i)
        for (int j = 1; j <= m; ++j) {
            const int cost = a[i - 1] == b[j - 1] ? 0 : 1;
            d[i][j] = std::min({d[i - 1][j] + 1, d[i][j - 1] + 1, d[i - 1][j - 1] + cost});
            if (i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1])
                d[i][j] = std::min(d[i][j], d[i - 2][j - 2] + 1);
        }
    return d[n][m];
}

} // namespace

bool CommandPanel::matches(const Command &c, const QString &typed)
{
    const QString hay = (c.label + ' ' + c.keys + ' ' + c.words).toLower();
    const QStringList words = hay.split(QRegularExpression("[^\\w+]+"), Qt::SkipEmptyParts);
    for (const QString &raw : typed.toLower().split(' ', Qt::SkipEmptyParts)) {
        if (hay.contains(raw))
            continue;
        bool near = false;
        if (raw.size() >= 4)                      // short words: no guessing
            for (const QString &w : words)
                if (distance(raw, w.left(raw.size())) <= 1          // the start of a word
                    || distance(raw, w.left(raw.size() + 1)) <= 1 || distance(raw, w) <= 1) {
                    near = true;
                    break;
                }
        if (!near)
            return false;
    }
    return true;
}

CommandPanel::CommandPanel(QList<Command> commands, QWidget *parent)
    : QWidget(parent)
    , m_commands(std::move(commands))
{
    auto *title = new QLabel("What would you like to do?");
    title->setFont(semibold(font()));                   // T6: Semibold Body

    m_input = new QLineEdit;
    m_input->setMinimumHeight(Design::kTarget);
    m_input->setClearButtonEnabled(true);
    m_input->setAccessibleName("Find a command");
    m_input->installEventFilter(this);              // Up, Down and Enter move in the list
    title->setBuddy(m_input);
    auto *hint = new QLabel("Type a few letters, for example: chart, backup, week");   // FM11
    hint->setFont(textFont(Design::TextStyle::Caption, font()));
    hint->setForegroundRole(QPalette::PlaceholderText);
    hint->setWordWrap(true);

    auto *list = new QWidget;
    auto *rows = new QVBoxLayout(list);
    rows->setContentsMargins(0, 0, 0, 0);
    rows->setSpacing(Design::kGapButtons);            // Z2
    for (int i = 0; i < m_commands.size(); ++i) {
        const Command &c = m_commands[i];
        auto *row = new PanelRow({c.label}, c.icon, c.keys);
        row->setFocusPolicy(Qt::NoFocus);              // the keys stay in the box
        connect(row, &QPushButton::clicked, this, [this, i] {
            setCurrent(i);
            runCurrent();
        });
        rows->addWidget(row);
        m_rows << row;
    }
    m_none = new QLabel("No command matches that. Try another word.");
    m_none->setWordWrap(true);
    rows->addWidget(m_none);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(title);
    layout->addSpacing(Design::kGapButtons);
    layout->addWidget(m_input);
    layout->addSpacing(Design::kGapButtons / 2);
    layout->addWidget(hint);
    layout->addSpacing(Design::kPadCard);
    layout->addWidget(list);

    // The note and [Close], pinned at the card's bottom.
    auto *keysNote = new QLabel("The keys on the right also work without this menu.");
    keysNote->setFont(textFont(Design::TextStyle::Caption, font()));
    keysNote->setWordWrap(true);
    auto *close = new QPushButton("Close");
    close->setIcon(Icons::icon("dismiss"));
    close->setToolTip("Close this menu (Ctrl+K or Esc)");
    close->setAutoDefault(false);
    m_footer = new QWidget;
    auto *buttons = new QHBoxLayout(m_footer);
    buttons->setContentsMargins(0, 0, 0, 0);
    buttons->setSpacing(Design::kGapLabel);
    buttons->addWidget(keysNote, 1);
    buttons->addWidget(close);

    // CMD1: the key that opened it closes it.
    auto *again = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_K), this);
    again->setContext(Qt::WidgetWithChildrenShortcut);
    connect(again, &QShortcut::activated, this, &CommandPanel::closeRequested);

    connect(m_input, &QLineEdit::textChanged, this, &CommandPanel::filter);
    connect(close, &QPushButton::clicked, this, &CommandPanel::closeRequested);
    filter(QString());
    setFocusProxy(m_input);
}

void CommandPanel::filter(const QString &text)
{
    const bool typed = !text.trimmed().isEmpty();
    int first = -1;
    for (int i = 0; i < m_rows.size(); ++i) {
        const bool show = typed ? matches(m_commands[i], text) : m_commands[i].common;   // CMD3
        m_rows[i]->setVisible(show);
        if (show && first < 0)
            first = i;
    }
    m_none->setVisible(first < 0);
    setCurrent(first);                              // Enter runs the best match
}

void CommandPanel::setCurrent(int row)
{
    if (m_current >= 0 && m_current < m_rows.size())
        m_rows[m_current]->setCurrent(false);
    m_current = row;
    if (row < 0)
        return;
    m_rows[row]->setCurrent(true);
    for (QWidget *w = parentWidget(); w; w = w->parentWidget())
        if (auto *area = qobject_cast<QScrollArea *>(w)) {
            area->ensureWidgetVisible(m_rows[row], 0, Design::kGapButtons);
            break;
        }
}

void CommandPanel::runCurrent()
{
    if (m_current < 0 || !m_rows[m_current]->isVisible())
        return;
    emit chosen(m_commands[m_current]);
}

bool CommandPanel::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_input && event->type() == QEvent::KeyPress) {
        const int key = static_cast<QKeyEvent *>(event)->key();
        if (key == Qt::Key_Return || key == Qt::Key_Enter) {
            runCurrent();
            return true;
        }
        if (key == Qt::Key_Down || key == Qt::Key_Up) {
            // Move the highlight while the typing stays in the box.
            const int step = key == Qt::Key_Down ? 1 : -1;
            for (int i = m_current + step; i >= 0 && i < m_rows.size(); i += step)
                if (m_rows[i]->isVisibleTo(this)) {
                    setCurrent(i);
                    break;
                }
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

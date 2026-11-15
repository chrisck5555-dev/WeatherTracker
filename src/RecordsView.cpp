#include "RecordsView.h"

#include <QBoxLayout>
#include <QFontMetrics>
#include <QLabel>
#include <QLocale>
#include <QPainter>
#include <QResizeEvent>
#include <QShowEvent>

#include "AppState.h"
#include "Card.h"
#include "RecordRows.h"
#include "Design.h"
#include "PageHints.h"
#include "PeriodMath.h"
#include "Repository.h"
#include "Responsive.h"
#include "ThemeManager.h"
#include "Typography.h"
#include "Units.h"

namespace {

constexpr int kCardMaxWidth = 640;              // RZ10

} // namespace

RecordsView::RecordsView(AppState &state, Repository &repo, QWidget *parent)
    : QWidget(parent), m_state(state), m_repo(repo)
{
    auto *empty = new QLabel;
    empty->setWordWrap(true);
    empty->setTextFormat(Qt::PlainText);
    empty->setFont(textFont(Design::TextStyle::Body, empty->font()));
    m_empty = empty;

    m_left = new QVBoxLayout;
    m_right = new QVBoxLayout;
    for (QVBoxLayout *l : {m_left, m_right}) {
        l->setContentsMargins(0, 0, 0, 0);
        l->setSpacing(Design::kGapCards);
    }
    for (const QString &title : {QString("Records"), QString("Streaks"), QString("Hot and cold days")}) {
        auto *card = new Card;
        card->setAccessibleName(title);
        auto *heading = new QLabel(title);
        heading->setFont(textFont(Design::TextStyle::Heading, heading->font()));
        card->body()->addWidget(heading);
        auto *rows = new QVBoxLayout;
        rows->setContentsMargins(0, 0, 0, 0);
        rows->setSpacing(Design::kGapButtons);              // Z2: 8 between rows
        card->body()->addLayout(rows);
        m_cards << card;
        m_rowLists << rows;
    }
    m_columns = new QBoxLayout(QBoxLayout::TopToBottom);
    m_columns->setContentsMargins(0, 0, 0, 0);
    m_columns->setSpacing(Design::kGapCards);
    m_columns->addLayout(m_left, 1);
    m_columns->addLayout(m_right, 1);

    // The columns fill from the left up to their 640 px cards; any extra width stays empty
    // at the right (RZ10). (An HBox with a stretch: a box would centre a capped widget.)
    m_holder = new QWidget;
    m_holder->setLayout(m_columns);
    auto *across = new QHBoxLayout;
    across->setContentsMargins(0, 0, 0, 0);
    across->setSpacing(0);
    across->addWidget(m_holder, 1);
    across->addStretch(0);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(Design::kGapCards);
    layout->addWidget(m_empty);
    layout->addLayout(across);
    layout->addStretch(1);

    connect(&m_state, &AppState::currentDateChanged, this, [this] {
        if (isVisible()) reload();
    });
    connect(&m_state, &AppState::periodChanged, this, [this](Tab tab) {
        if (tab == Tab::Records && isVisible()) reload();
    });
    connect(ThemeManager::instance(), &ThemeManager::themeChanged, this, [this] {
        if (isVisible()) update();
    });
}

void RecordsView::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    reload();                                   // data may have changed while hidden
}

void RecordsView::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    arrange();
}

void RecordsView::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    Card::paintShadows(p, this);                // E1
}

void RecordsView::reload()
{
    const Period p = m_state.period(Tab::Records);
    const QDate date = m_state.currentDate();
    const auto units = Units::fromSetting(m_repo.setting("units", "metric"));
    const QDate from = PeriodMath::startOf(date, p);
    const QDate to = PeriodMath::endOf(date, p);
    const auto days = m_repo.weatherInRange(from, to);           // ONE query
    m_items = Records::build(days, units, m_state.today());

    // EM1: what would be here, and why it isn't.
    auto *empty = static_cast<QLabel *>(m_empty);
    empty->setText("Nothing is recorded in this period yet. The hottest, coldest and wettest "
                   "days, and the longest dry and wet streaks, show here once you record the weather.");
    const bool any = !m_items.isEmpty();
    m_empty->setVisible(!any);
    for (Card *c : m_cards)
        c->setVisible(any);
    placeRows();
    m_arranged = false;
    arrange();
}

// Builds the rows from m_items: a header starts the next card.
void RecordsView::placeRows()
{
    for (QVBoxLayout *rows : m_rowLists) {
        while (QLayoutItem *item = rows->takeAt(0)) {
            delete item->widget();
            delete item;
        }
    }
    int card = -1;
    for (const Records::Item &item : m_items) {
        if (item.header) {
            ++card;
            continue;
        }
        if (card < 0 || card >= m_rowLists.size())
            continue;
        RecordRows::Look look{item.label, item.value, 0, m_stacked, item.date.isValid()};
        if (item.date.isValid()) {
            auto *b = new RecordRows::Button(look);
            const QDate d = item.date;
            connect(b, &QPushButton::clicked, this, [this, d] { emit dayActivated(d); });
            m_rowLists[card]->addWidget(b);
        } else {
            m_rowLists[card]->addWidget(new RecordRows::Line(look));
        }
    }
}

// Two columns in Wide windows; and in each card, the label column as wide as its widest
// label, or every value under its label when the card is too narrow for that.
void RecordsView::arrange()
{
    const bool wide = Responsive::twoColumns(Responsive::band(window()->width()));
    if (!m_arranged || wide != m_wide) {
        m_wide = wide;
        for (Card *c : m_cards) {
            m_left->removeWidget(c);
            m_right->removeWidget(c);
        }
        while (QLayoutItem *item = m_left->takeAt(0)) delete item;
        while (QLayoutItem *item = m_right->takeAt(0)) delete item;
        m_columns->setDirection(wide ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
        m_left->addWidget(m_cards[0]);
        (wide ? m_right : m_left)->addWidget(m_cards[1]);
        (wide ? m_right : m_left)->addWidget(m_cards[2]);
        m_left->addStretch(1);
        m_right->addStretch(1);
        m_holder->setMaximumWidth(wide ? 2 * kCardMaxWidth + Design::kGapCards : kCardMaxWidth);
    }
    m_arranged = true;

    // The narrowest card decides, so every card looks the same (K3).
    const int column = wide ? (std::min(width(), 2 * kCardMaxWidth + Design::kGapCards) - Design::kGapCards) / 2
                            : std::min(width(), kCardMaxWidth);
    const int inner = column - 2 * Design::kPadCard;
    const QFontMetrics lf(RecordRows::labelFont(font()));
    const QFontMetrics vf(RecordRows::valueFont(font()));
    int labelW = 0, valueW = 0;
    for (const Records::Item &item : m_items) {
        if (item.header)
            continue;
        labelW = std::max(labelW, lf.horizontalAdvance(item.label));
        valueW = std::max(valueW, vf.horizontalAdvance(item.value));
    }
    const bool stacked = RecordRows::needsStacking(font(), labelW, valueW, inner);
    m_stacked = stacked;
    // Re-apply the look to every row, in order.
    int card = -1, row = 0;
    for (const Records::Item &item : m_items) {
        if (item.header) {
            ++card;
            row = 0;
            continue;
        }
        if (card < 0 || card >= m_rowLists.size() || row >= m_rowLists[card]->count())
            continue;
        RecordRows::Look look{item.label, item.value, labelW, stacked, item.date.isValid()};
        QWidget *w = m_rowLists[card]->itemAt(row++)->widget();
        if (auto *b = dynamic_cast<RecordRows::Button *>(w))
            b->setLook(look);
        else if (auto *l = dynamic_cast<RecordRows::Line *>(w))
            l->setLook(look);
    }
}

QSize RecordsView::sizeHint() const
{
    return PageHints::skip(this) ? QSize(0, 0) : QWidget::sizeHint();
}

QSize RecordsView::minimumSizeHint() const
{
    return PageHints::skip(this) ? QSize(0, 0) : QWidget::minimumSizeHint();
}

int RecordsView::heightForWidth(int width) const
{
    return PageHints::skip(this) ? 0 : QWidget::heightForWidth(width);
}

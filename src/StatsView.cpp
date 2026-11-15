#include "StatsView.h"

#include <QBoxLayout>
#include <algorithm>
#include <QGridLayout>
#include <QLabel>
#include <QMap>
#include <QPushButton>
#include <QPainter>
#include <QResizeEvent>
#include <QShowEvent>

#include "AppState.h"
#include "Card.h"
#include "Design.h"
#include "EarlierYearsTable.h"
#include "Format.h"
#include "History.h"
#include "PageHints.h"
#include "PeriodMath.h"
#include "Repository.h"
#include "WeatherInput.h"
#include "Records.h"
#include "RecordRows.h"
#include "Responsive.h"
#include "Stats.h"
#include "StatsRows.h"
#include "ThemeManager.h"
#include "Typography.h"
#include "Units.h"
#include "WrapLabel.h"

namespace {

constexpr int kListMaxWidth = 640;          // RZ10: lists and tables at most 640 wide

QLabel *text(const QString &t, Design::TextStyle style = Design::TextStyle::Body, bool wrap = true)
{
    QLabel *l = wrap ? new WrapLabel(t) : new QLabel(t);
    l->setTextFormat(Qt::PlainText);
    l->setFont(textFont(style, l->font()));
    return l;
}

QString periodWord(Period p)
{
    switch (p) {
    case Period::Day:    return "day";
    case Period::Week:   return "week";
    case Period::Month:  return "month";
    case Period::Season: return "season";
    case Period::Year:   return "year";
    case Period::All:    return "time";
    }
    return "period";
}

// A short bar for "how many of the recorded days" in the Sky and precipitation card. The
// words beside it give the number, so the bar is never the only way to read it (C3).
class CountBar : public QWidget
{
public:
    CountBar(double fraction, const QColor &color) : m_fraction(fraction), m_color(color)
    {
        setMinimumWidth(2 * Design::kTarget);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setFixedHeight(Design::kGapLabel);                               // 12
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        QColor track = palette().color(QPalette::WindowText);
        track.setAlphaF(0.08f);
        const qreal r = height() / 2.0;
        p.setBrush(track);
        p.drawRoundedRect(QRectF(rect()), r, r);
        if (m_fraction > 0) {
            p.setBrush(m_color);
            p.drawRoundedRect(QRectF(0, 0, std::max<qreal>(height(), width() * m_fraction), height()), r, r);
        }
    }

private:
    double m_fraction;
    QColor m_color;
};

QString dayCount(int n) { return QString("%1 day%2").arg(n).arg(n == 1 ? "" : "s"); }

} // namespace

StatsView::StatsView(AppState &state, Repository &repo, QWidget *parent)
    : QWidget(parent), m_state(state), m_repo(repo)
{
    m_empty = text(QString());

    m_averages = new Card;
    m_averagesTitle = text(QString(), Design::TextStyle::Heading);
    m_averages->body()->addWidget(m_averagesTitle);
    auto *list = new QWidget;
    m_averagesGrid = new QGridLayout(list);
    m_averagesGrid->setContentsMargins(0, 0, 0, 0);
    m_averagesGrid->setHorizontalSpacing(Design::kGapLabel);            // 12 (S2)
    m_averagesGrid->setVerticalSpacing(Design::kGapButtons);
    m_averages->body()->addWidget(list);
    m_averages->body()->addStretch(1);

    m_compare = new Card;
    m_compareTitle = text(QString(), Design::TextStyle::Heading);
    m_compare->body()->addWidget(m_compareTitle);
    m_highlights = new QVBoxLayout;
    m_highlights->setContentsMargins(0, 0, 0, 0);
    m_highlights->setSpacing(Design::kGapButtons);
    m_compare->body()->addLayout(m_highlights);
    m_compareEmpty = text(QString());
    m_compareEmpty->setForegroundRole(QPalette::PlaceholderText);
    m_compare->body()->addWidget(m_compareEmpty);
    m_table = new EarlierYearsTable;
    m_compare->body()->addWidget(m_table);
    m_compare->body()->addStretch(1);

    // "Highlights": this period's records, rows that open their day (Chris, 2026-11-14).
    m_records = new Card;
    m_records->setAccessibleName("Highlights");
    m_records->body()->addWidget(text("Highlights", Design::TextStyle::Heading));
    m_recordRows = new QVBoxLayout;
    m_recordRows->setContentsMargins(0, 0, 0, 0);
    m_recordRows->setSpacing(Design::kGapButtons);                  // Z2
    m_records->body()->addLayout(m_recordRows);
    m_records->body()->addStretch(1);

    // "Sky and precipitation": how many of the recorded days had each (Chris, 2026-11-14).
    m_sky = new Card;
    m_sky->setAccessibleName("Sky and precipitation");
    m_sky->body()->addWidget(text("Sky and precipitation", Design::TextStyle::Heading));
    auto *skyList = new QWidget;
    m_skyGrid = new QGridLayout(skyList);
    m_skyGrid->setContentsMargins(0, 0, 0, 0);
    m_skyGrid->setHorizontalSpacing(Design::kGapLabel);
    m_skyGrid->setVerticalSpacing(Design::kGapButtons);
    m_sky->body()->addWidget(skyList);
    m_sky->body()->addStretch(1);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(Design::kGapCards);
    layout->addWidget(m_empty);
    // Two columns that stack on their own (Averages, Sky and precipitation | Compared with
    // earlier years, Highlights), or one column in reading order.
    m_cards = new QBoxLayout(QBoxLayout::TopToBottom);
    m_cards->setContentsMargins(0, 0, 0, 0);
    m_cards->setSpacing(Design::kGapCards);
    m_left = new QVBoxLayout;
    m_right = new QVBoxLayout;
    for (QVBoxLayout *c : {m_left, m_right}) {
        c->setContentsMargins(0, 0, 0, 0);
        c->setSpacing(Design::kGapCards);
    }
    m_cards->addLayout(m_left, 1);
    m_cards->addLayout(m_right, 1);
    // Fill from the left up to the 640 px cards; extra width stays empty at the right (RZ10).
    m_holder = new QWidget;
    m_holder->setLayout(m_cards);
    auto *across = new QHBoxLayout;
    across->setContentsMargins(0, 0, 0, 0);
    across->setSpacing(0);
    across->addWidget(m_holder, 1);
    across->addStretch(0);
    layout->addLayout(across);
    layout->addStretch(1);

    connect(&m_state, &AppState::currentDateChanged, this, [this] {
        if (isVisible()) reload();
    });
    connect(&m_state, &AppState::periodChanged, this, [this](Tab tab) {
        if (tab == Tab::Analytics && isVisible()) reload();
    });
    connect(ThemeManager::instance(), &ThemeManager::themeChanged, this, [this] {
        if (isVisible()) reload();
    });
}

void StatsView::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    reload();                                   // data or units may have changed while hidden
}

void StatsView::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    arrange();
}

void StatsView::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    Card::paintShadows(p, this);                // E1: the cards' shadows fall on the page
}

// Two columns from the Wide band (RZ9) when they fit, one otherwise; cards at most 640 wide.
void StatsView::arrange()
{
    const QList<Card *> all = {m_averages, m_compare, m_records, m_sky};
    // The page never holds the window wider than one card needs, or the window could never
    // narrow into one column (Z5); two columns only where both fit at their narrowest.
    int one = 0;
    for (Card *c : all)
        one = std::max(one, c->minimumSizeHint().width());
    if (minimumWidth() != one)
        setMinimumWidth(one);
    const bool wide = Responsive::twoColumns(Responsive::band(window()->width()))
                      && width() >= 2 * one + Design::kGapCards;
    if (!m_arranged || wide != m_wide) {
        m_arranged = true;
        m_wide = wide;
        for (Card *c : all) {
            m_left->removeWidget(c);
            m_right->removeWidget(c);
        }
        while (QLayoutItem *item = m_left->takeAt(0)) delete item;
        while (QLayoutItem *item = m_right->takeAt(0)) delete item;
        m_cards->setDirection(wide ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
        if (wide) {
            m_left->addWidget(m_averages);
            m_left->addWidget(m_sky);
            m_right->addWidget(m_compare);
            m_right->addWidget(m_records);
        } else {
            for (Card *c : {m_averages, m_compare, m_records, m_sky})
                m_left->addWidget(c);
        }
        m_left->addStretch(1);
        m_right->addStretch(1);
        m_holder->setMaximumWidth(wide ? 2 * kListMaxWidth + Design::kGapCards : kListMaxWidth);
    }
    // The Highlights rows: values beside their labels, or under them when the card is narrow.
    const int column = wide ? (std::min(width(), 2 * kListMaxWidth + Design::kGapCards) - Design::kGapCards) / 2
                            : std::min(width(), kListMaxWidth);
    const bool stacked = RecordRows::needsStacking(font(), m_recordLabelWidth, m_recordValueWidth,
                                                   column - 2 * Design::kPadCard);
    for (int i = 0; i < m_recordRows->count(); ++i) {
        QWidget *w = m_recordRows->itemAt(i)->widget();
        if (i >= m_recordLooks.size() || !w)
            continue;
        RecordRows::Look look = m_recordLooks[i];
        look.stacked = stacked;
        if (auto *b = dynamic_cast<RecordRows::Button *>(w))
            b->setLook(look);
        else if (auto *l = dynamic_cast<RecordRows::Line *>(w))
            l->setLook(look);
    }
}

void StatsView::clearAverages()
{
    for (QLayout *l : {static_cast<QLayout *>(m_recordRows), static_cast<QLayout *>(m_skyGrid)}) {
        while (QLayoutItem *item = l->takeAt(0)) {
            delete item->widget();
            delete item;
        }
    }
    m_recordLooks.clear();
    while (QLayoutItem *item = m_averagesGrid->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    while (QLayoutItem *item = m_highlights->takeAt(0)) {
        delete item->widget();
        delete item;
    }
}

void StatsView::reload()
{
    const Period p = m_state.period(Tab::Analytics);
    const QDate date = m_state.currentDate();
    const QDate from = PeriodMath::startOf(date, p);
    const QDate to = PeriodMath::endOf(date, p);
    const bool single = p == Period::Day;

    const auto days = m_repo.weatherInRange(from, to);          // ONE query for the period
    const auto summary = Stats::summarize(days.values());
    const auto units = Units::fromSetting(m_repo.setting("units", "metric"));
    const QList<StatsRows::Row> rows = StatsRows::build(summary, int(from.daysTo(to)) + 1, single, units);

    clearAverages();
    const bool any = !rows.isEmpty();
    // EM1: say what would be here and why it isn't.
    m_empty->setText(QString("Nothing is recorded for this %1 yet. Averages and comparisons "
                             "with earlier years show here once you record its weather.")
                         .arg(periodWord(p)));
    m_empty->setVisible(!any);
    m_averages->setVisible(any);
    m_compare->setVisible(any);
    m_records->setVisible(any && !single);       // a single day has no highlights or counts
    m_sky->setVisible(any && !single);
    if (!any)
        return;

    // --- Averages: label | value (right-aligned, same-width digits) ---
    m_averagesTitle->setText(single ? "This day" : "Averages");
    m_averages->setAccessibleName(m_averagesTitle->text());
    int r = 0;
    for (const StatsRows::Row &row : rows) {
        if (!single && row.header && row.label == "Precipitation by type")
            break;                                   // the Sky and precipitation card shows these
        if (row.header) {
            QLabel *h = text(row.label);
            h->setFont(semibold(h->font()));
            if (r > 0)
                m_averagesGrid->setRowMinimumHeight(r++, Design::kGapButtons);   // a little air
            m_averagesGrid->addWidget(h, r++, 0, 1, 3);
            continue;
        }
        // "12.3 °C  (based on 14 days)": the value right-aligned in its own column, and how
        // many days it rests on, muted, in the next (T5, H3).
        QString shown = row.value, basis;
        const int split = shown.indexOf("  (based on ");
        if (split >= 0) {
            basis = shown.mid(split + 2);
            shown = shown.left(split);
        }
        QLabel *label = text(row.label);              // wraps in a narrow card
        QLabel *value = text(shown, Design::TextStyle::Body, false);
        value->setFont(tabularDigits(value->font()));                          // T5
        value->setTextInteractionFlags(Qt::TextSelectableByMouse);
        if (row.value == Format::notRecorded())
            value->setForegroundRole(QPalette::PlaceholderText);              // quieter (H3)
        m_averagesGrid->addWidget(label, r, 0, Qt::AlignLeft | Qt::AlignTop);
        m_averagesGrid->addWidget(value, r, 1, Qt::AlignRight | Qt::AlignTop);
        if (!basis.isEmpty()) {
            QLabel *b = text(basis, Design::TextStyle::Body, false);
            b->setFont(tabularDigits(b->font()));
            b->setForegroundRole(QPalette::PlaceholderText);
            m_averagesGrid->addWidget(b, r, 2, Qt::AlignLeft | Qt::AlignTop);
        }
        ++r;
    }
    m_averagesGrid->setColumnStretch(3, 1);

    if (!single) {
        // --- Highlights: the Records section of Records::build, for this period ---
        const QFontMetrics lf(RecordRows::labelFont(font()));
        const QFontMetrics vf(RecordRows::valueFont(font()));
        m_recordLabelWidth = m_recordValueWidth = 0;
        int section = 0;
        QList<QDate> dates;
        for (const Records::Item &item : Records::build(days, units, m_state.today())) {
            if (item.header) {
                ++section;
                continue;
            }
            if (section != 1)
                break;                                   // only the records, not streaks or counts
            const RecordRows::Look look{item.label, item.value, 0, false, item.date.isValid()};
            m_recordLooks << look;
            dates << item.date;
            m_recordLabelWidth = std::max(m_recordLabelWidth, lf.horizontalAdvance(item.label));
            m_recordValueWidth = std::max(m_recordValueWidth, vf.horizontalAdvance(item.value));
        }
        for (int i = 0; i < m_recordLooks.size(); ++i) {
            RecordRows::Look &look = m_recordLooks[i];
            look.labelWidth = m_recordLabelWidth;
            if (look.chevron) {
                auto *b = new RecordRows::Button(look);
                const QDate d = dates[i];
                connect(b, &QPushButton::clicked, this, [this, d] { emit dayActivated(d); });
                m_recordRows->addWidget(b);
            } else {
                m_recordRows->addWidget(new RecordRows::Line(look));
            }
        }

        // --- Sky and precipitation: days of each, out of the recorded days ---
        const auto colors = ThemeManager::instance()->colors();
        QMap<QString, int> clouds;
        for (const WeatherDay &w : days)
            if (!w.cloud.isEmpty())
                ++clouds[w.cloud];
        const int recorded = std::max(1, summary.daysRecorded);
        int row = 0;
        auto addCount = [&](const QString &label, int n, const QString &extra, const QColor &color) {
            QLabel *name = text(label, Design::TextStyle::Body, false);
            QLabel *count = text(dayCount(n) + extra, Design::TextStyle::Body, false);
            count->setFont(tabularDigits(count->font()));
            auto *bar = new CountBar(double(n) / recorded, color);
            bar->setAccessibleName(label + ": " + count->text());
            m_skyGrid->addWidget(name, row, 0, Qt::AlignLeft | Qt::AlignVCenter);
            m_skyGrid->addWidget(bar, row, 1, Qt::AlignVCenter);
            m_skyGrid->addWidget(count, row, 2, Qt::AlignLeft | Qt::AlignVCenter);
            ++row;
        };
        auto addHeading = [&](const QString &label) {
            QLabel *h = text(label, Design::TextStyle::Body, false);
            h->setFont(semibold(h->font()));
            if (row > 0)
                m_skyGrid->setRowMinimumHeight(row++, Design::kGapButtons);
            m_skyGrid->addWidget(h, row++, 0, 1, 3);
        };
        if (!clouds.isEmpty()) {
            addHeading("Cloud cover");
            for (const QString &c : WeatherInput::cloudCovers())
                if (clouds.value(c) > 0)
                    addCount(c, clouds.value(c), QString(), colors.snow);
        }
        if (!summary.precipByType.isEmpty()) {
            addHeading("Precipitation");
            const bool imp = units == Units::System::Imperial;
            for (const Stats::PrecipRow &pr : summary.precipByType) {
                QString amount;
                if (pr.type != "None") {
                    const bool snow = pr.type == "Snow";
                    const double shown = snow ? Units::snowMmToDisplay(pr.totalMm, units)
                                              : Units::mmToDisplay(pr.totalMm, units);
                    amount = ", " + Format::number(shown, imp ? 2 : 1) + " "
                             + (snow ? Units::snowUnit(units) : Units::rainUnit(units));
                }
                addCount(pr.type, pr.days, amount, colors.rain);
            }
        }
        if (row == 0) {
            QLabel *none = text("No cloud cover or precipitation is recorded for this " + periodWord(p) + " yet.");
            none->setForegroundRole(QPalette::PlaceholderText);
            m_skyGrid->addWidget(none, 0, 0, 1, 3);
        }
        m_skyGrid->setColumnStretch(1, 1);
    }

    // --- Compared with earlier years ---
    m_compareTitle->setText(single ? "On this day in earlier years" : "Compared with earlier years");
    m_compare->setAccessibleName(m_compareTitle->text());
    QStringList highlights;
    const auto first = m_repo.firstWeatherDate();
    if (first && first->year() < from.year()) {
        if (single) {
            const auto earlier = m_repo.weatherInRange(*first, QDate(date.year() - 1, 12, 31));
            highlights = History::compareDay(date, m_repo.weatherFor(date), earlier, units).highlights;
        } else {
            const auto earlier = m_repo.weatherInRange(*first, from.addDays(-1));
            highlights = History::comparePeriod(date, p, days, earlier, units).highlights;
        }
    }
    for (const QString &h : highlights) {
        QLabel *line = text(QString::fromUtf8("• ") + h);
        // No maximum width: a capped label inside a box measures its height at the wrong
        // width and gets cut off. The card is at most 640 wide (about 65 characters).
        m_highlights->addWidget(line);
    }
    const bool table = single ? m_table->showDay(date, m_repo, units)
                              : m_table->showPeriod(date, p, m_repo, units);
    m_compareEmpty->setText(single
        ? QString("No weather was recorded on this date in earlier years.")
        : QString("Nothing was recorded in this %1 in earlier years.").arg(periodWord(p)));
    m_compareEmpty->setVisible(!table);
    arrange();
}

QSize StatsView::sizeHint() const
{
    return PageHints::skip(this) ? QSize(0, 0) : QWidget::sizeHint();
}

QSize StatsView::minimumSizeHint() const
{
    return PageHints::skip(this) ? QSize(0, 0) : QWidget::minimumSizeHint();
}

int StatsView::heightForWidth(int width) const
{
    return PageHints::skip(this) ? 0 : QWidget::heightForWidth(width);
}

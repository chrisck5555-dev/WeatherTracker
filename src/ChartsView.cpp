#include "ChartsView.h"

#include <QBoxLayout>
#include <QCoreApplication>
#include <QResizeEvent>
#include <QShowEvent>
#include <QStackedWidget>
#include <QVBoxLayout>

#include "AppState.h"
#include "BarChart.h"
#include "ChartMath.h"
#include "ChoiceRow.h"
#include "Design.h"
#include "LineChart.h"
#include "PageHints.h"
#include "PeriodMath.h"
#include "Repository.h"
#include "Responsive.h"
#include "TempChart.h"
#include "ThemeManager.h"
#include "Units.h"

ChartsView::ChartsView(AppState &state, Repository &repo, QWidget *parent)
    : QWidget(parent), m_state(state), m_repo(repo)
{
    m_temp = new TempChart;
    m_rain = new BarChart;
    m_snow = new BarChart;
    m_line = new LineChart;
    m_temp->setMinimumHeight(kTempHeight);
    for (QWidget *w : {static_cast<QWidget *>(m_rain), static_cast<QWidget *>(m_snow)})
        w->setMinimumHeight(kBarHeight);
    m_line->setMinimumHeight(kTempHeight);

    // Page 0: temperature, then rain and snow; side by side in Wide windows (arrange()).
    auto *tempPage = new QWidget;
    m_tempLayout = new QBoxLayout(QBoxLayout::LeftToRight, tempPage);
    m_tempLayout->setContentsMargins(0, 0, 0, 0);
    m_tempLayout->setSpacing(Design::kGapCards);
    m_barsLayout = new QVBoxLayout;
    m_barsLayout->setContentsMargins(0, 0, 0, 0);
    m_barsLayout->setSpacing(Design::kGapCards);
    m_barsLayout->addWidget(m_rain, 1);
    m_barsLayout->addWidget(m_snow, 1);
    m_tempLayout->addWidget(m_temp, 2);             // about two thirds of the width
    m_tempLayout->addLayout(m_barsLayout, 1);

    // Page 1: one chart for wind, pressure or humidity
    m_pages = new QStackedWidget;
    m_pages->addWidget(tempPage);
    m_pages->addWidget(m_line);

    // Which chart: a choice row on the page under the header (plan 2.6, K10), wrapping in a
    // narrow window so the page never holds the window wider than it is (Z5).
    m_picker = new ChoiceRow("Chart");
    const QStringList names = {"Temperature and rain", "Wind", "Pressure", "Humidity"};
    const QStringList tips = {"High and low temperatures, with rain and snow.",
                              "Average wind speed and gusts.", "Air pressure.", "Humidity."};
    for (int i = 0; i < names.size(); ++i)
        m_picker->addChoice(i, names[i], tips[i]);
    m_picker->setChosen(0);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(Design::kGapCards);
    layout->addWidget(m_picker);
    layout->addWidget(m_pages, 1);

    connect(m_picker, &ChoiceRow::chosenChanged, this, [this] {
        if (isVisible()) reload();
    });
    connect(&m_state, &AppState::currentDateChanged, this, [this] {
        if (isVisible()) reload();
    });
    connect(&m_state, &AppState::periodChanged, this, [this](Tab tab) {
        if (tab == Tab::Charts && isVisible()) reload();
    });
    connect(ThemeManager::instance(), &ThemeManager::themeChanged, this, [this] {
        if (isVisible()) reload();
    });
}

void ChartsView::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    reload();                                   // data or units may have changed while hidden
}

void ChartsView::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    arrange();
}

// Plan 2.11: temperature beside rain and snow in Wide windows, stacked otherwise.
void ChartsView::arrange()
{
    const bool wide = Responsive::twoColumns(Responsive::band(window()->width()));
    const auto direction = wide ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom;
    if (m_tempLayout->direction() != direction) {
        m_tempLayout->setDirection(direction);
        m_tempLayout->setStretch(0, wide ? 2 : 0);
        m_tempLayout->setStretch(1, wide ? 1 : 0);
        // Stacked, the page is much taller: lay out now, so the scrolling page takes the new
        // height in this pass instead of drawing one frame with the charts on top of each
        // other (as the editor does after a big jump in width).
        m_tempLayout->activate();
        layout()->activate();
        updateGeometry();
        if (!m_settling) {
            m_settling = true;
            QCoreApplication::sendPostedEvents(nullptr, QEvent::LayoutRequest);
            m_settling = false;
        }
    }
    // The arrangement follows the window's width, so the page must never hold the window
    // wider than the stacked arrangement needs, or it could never narrow into it (Z5).
    setMinimumWidth(m_picker->minimumSizeHint().width());
}

void ChartsView::reload()
{
    const Period p = m_state.period(Tab::Charts);
    const QDate from = PeriodMath::startOf(m_state.currentDate(), p);
    const QDate to = PeriodMath::endOf(m_state.currentDate(), p);

    const auto days = m_repo.weatherInRange(from, to);          // ONE query for the period
    const auto units = Units::fromSetting(m_repo.setting("units", "metric"));
    const auto theme = ThemeManager::instance()->colors();

    const int chart = m_picker->chosen();
    const QString when = PeriodMath::title(m_state.currentDate(), p);   // CH5: what and when
    m_pages->setCurrentIndex(chart == 0 ? 0 : 1);

    if (chart == 0) {
        m_temp->setData(ChartMath::temperatureSeries(from, to, days, units), p, units, when);

        const auto rain = ChartMath::precipSeries(from, to, p, days,
                                                  ChartMath::PrecipKind::Rain, units);
        const auto snow = ChartMath::precipSeries(from, to, p, days,
                                                  ChartMath::PrecipKind::Snow, units);
        m_rain->setData(QString(p == Period::Year ? "Rain per month, %2 (%1)" : "Rain per day, %2 (%1)")
                            .arg(Units::rainUnit(units), when), rain, theme.rain);
        m_snow->setData(QString(p == Period::Year ? "Snow per month, %2 (%1)" : "Snow per day, %2 (%1)")
                            .arg(Units::snowUnit(units), when), snow, theme.snow);
        m_snow->setVisible(snow.hasAnyBar);         // only when the period has snow
        return;
    }

    if (chart == 1) {
        m_line->setData(QString("Wind, %2 (%1)").arg(Units::windUnit(units), when),
                        ChartMath::metricSeries(from, to, days, ChartMath::Metric::Wind, units),
                        {theme.low, theme.high}, p);
    } else if (chart == 2) {
        m_line->setData(QString("Pressure, %2 (%1)").arg(Units::pressureUnit(units), when),
                        ChartMath::metricSeries(from, to, days, ChartMath::Metric::Pressure, units),
                        {theme.markNote}, p);
    } else {
        m_line->setData(QString("Humidity, %1 (%)").arg(when),
                        ChartMath::metricSeries(from, to, days, ChartMath::Metric::Humidity, units),
                        {theme.markEvent}, p);
    }
}

QSize ChartsView::sizeHint() const
{
    return PageHints::skip(this) ? QSize(0, 0) : QWidget::sizeHint();
}

QSize ChartsView::minimumSizeHint() const
{
    return PageHints::skip(this) ? QSize(0, 0) : QWidget::minimumSizeHint();
}

int ChartsView::heightForWidth(int width) const
{
    return PageHints::skip(this) ? 0 : QWidget::heightForWidth(width);
}

#pragma once

#include <QWidget>

class AppState;
class BarChart;
class LineChart;
class ChoiceRow;
class QBoxLayout;
class QVBoxLayout;
class QStackedWidget;
class Repository;
class TempChart;

// The Charts tab content (plan 2.6). Owns the queries; the chart widgets only draw.
// The chart choice sits on the page under the header; temperature beside rain and snow in
// Wide windows, stacked otherwise.
class ChartsView : public QWidget
{
    Q_OBJECT

public:
    // Hidden in a page stack, the page answers at once (PageHints).
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    int heightForWidth(int width) const override;
    ChartsView(AppState &state, Repository &repo, QWidget *parent = nullptr);

protected:
    void showEvent(QShowEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void reload();
    void arrange();

    static constexpr int kTempHeight = 300;
    static constexpr int kBarHeight = 200;

    AppState &m_state;
    Repository &m_repo;
    ChoiceRow *m_picker = nullptr;
    QBoxLayout *m_tempLayout = nullptr;
    QVBoxLayout *m_barsLayout = nullptr;
    bool m_settling = false;
    QStackedWidget *m_pages = nullptr;
    TempChart *m_temp = nullptr;
    BarChart *m_rain = nullptr;
    BarChart *m_snow = nullptr;
    LineChart *m_line = nullptr;
};

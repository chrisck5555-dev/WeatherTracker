#include "PeriodSelector.h"

#include <QHash>
#include <QPushButton>

PeriodSelector::PeriodSelector(const QString &label, const QList<Period> &options, QWidget *parent)
    : ChoiceButtons(label, parent)
{
    // TP4: every button has a tooltip that adds something (TP1): "Numbers for one month".
    QString lead = label;
    lead.remove(':');
    for (Period p : options) {
        QPushButton *b = addChoice(static_cast<int>(p), periodName(p));     // id = the enum's number
        static const QHash<Period, QString> what = {
            {Period::Day, "one day"}, {Period::Week, "one week"}, {Period::Month, "one month"},
            {Period::Season, "one season (winter is December to February)"},
            {Period::Year, "one year"}, {Period::All, "all your days"}};
        b->setToolTip(lead.trimmed() + " " + what.value(p) + ".");
    }
    connect(this, &ChoiceButtons::choiceMade, this, [this](int id) {
        emit periodChosen(static_cast<Period>(id));
    });
}

void PeriodSelector::setPeriod(Period p)
{
    setChosen(static_cast<int>(p));
}

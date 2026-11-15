#pragma once

#include <QPushButton>
#include <QString>
#include <QWidget>

// The rows of the Records tab and of Analytics' "Highlights" card (plan 2.6): a record that
// opens a day is a 44 px button row with a chevron (TB6, Z2); a row with nothing to open has
// the same words without the button. The label, then the value in Semibold (TB5), in a label
// column shared by the card, or the value under its label when the card is too narrow.
namespace RecordRows {

constexpr int kPad = 12;            // inside a row, buttons and plain rows alike (S2's 12)
constexpr int kValueGap = 24;       // label column to value column
constexpr int kChevron = 16;        // Z3: icons in buttons

QFont labelFont(const QFont &base);
QFont valueFont(const QFont &base);

struct Look {
    QString label, value;
    int labelWidth = 0;             // the card's label column
    bool stacked = false;           // value under the label
    bool chevron = false;
};

// Whether a card `inner` px wide has room for the label column and the value side by side.
bool needsStacking(const QFont &base, int labelWidth, int valueWidth, int inner);

class Button : public QPushButton
{
public:
    explicit Button(const Look &look);
    void setLook(const Look &look);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent *) override;

private:
    Look m_look;
};

class Line : public QWidget
{
public:
    explicit Line(const Look &look);
    void setLook(const Look &look);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent *) override;

private:
    Look m_look;
};

} // namespace RecordRows

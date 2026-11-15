#pragma once

#include <QPushButton>
#include <QStringList>

// One row in a panel's list: a Search result or a Ctrl+K command (DLG6, CMD4, TB6). A
// secondary button at least 44 high (Z1), 8 apart in its list (Z2), drawn by ClayStyle like
// every button: an optional icon (Z3: 16), lines of Body text, the first Semibold, an
// optional muted text at the right (a shortcut) and an optional chevron (it opens a day).
// `setCurrent(true)` gives it the selected look (ST4): the row Enter runs in Ctrl+K.
class PanelRow : public QPushButton
{
public:
    PanelRow(const QStringList &lines, const QString &icon = QString(),
             const QString &right = QString(), bool chevron = false, QWidget *parent = nullptr);

    void setCurrent(bool current);
    bool isCurrent() const { return m_current; }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int width) const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int textWidth(int width) const;

    QStringList m_lines;
    QString m_icon, m_right;
    bool m_chevron;
    bool m_current = false;
};

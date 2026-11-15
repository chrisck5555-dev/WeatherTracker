#include "PanelRow.h"

#include <QFontMetrics>
#include <QStyleOptionButton>
#include <QStylePainter>
#include <QTextLayout>

#include "Design.h"
#include "Icons.h"
#include "ThemeManager.h"
#include "Typography.h"

namespace {
constexpr int kPad = Design::kGapLabel;           // 12 inside, as the Records rows (K3)
constexpr int kIcon = Design::kIconInText;         // Z3: 16
constexpr int kGap = Design::kGapButtons;          // icon to words, words to shortcut
}

PanelRow::PanelRow(const QStringList &lines, const QString &icon, const QString &right,
                   bool chevron, QWidget *parent)
    : QPushButton(parent), m_lines(lines), m_icon(icon), m_right(right), m_chevron(chevron)
{
    setAccessibleName(lines.join(". ") + (right.isEmpty() ? QString() : ". Shortcut: " + right));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    setAutoDefault(false);
}

void PanelRow::setCurrent(bool current)
{
    if (m_current == current)
        return;
    m_current = current;
    setProperty("accentFill", current);             // ClayStyle: the selected look (ST4)
    update();
}

int PanelRow::textWidth(int width) const
{
    int w = width - 2 * kPad;
    if (!m_icon.isEmpty())
        w -= kIcon + kGap;
    if (!m_right.isEmpty())
        w -= QFontMetrics(font()).horizontalAdvance(m_right) + 2 * kGap;
    if (m_chevron)
        w -= kIcon + kGap;
    return std::max(40, w);
}

int PanelRow::heightForWidth(int width) const
{
    const QFontMetrics fm(font());
    const int tw = textWidth(width);
    int lines = 0;
    for (const QString &l : m_lines)
        lines += std::max(1, fm.boundingRect(QRect(0, 0, tw, 10000), Qt::TextWordWrap, l).height()
                                 / std::max(1, fm.lineSpacing()));
    const int line = Design::type(Design::TextStyle::Body).lineHeight;
    return std::max(Design::kTarget, lines * line + 2 * kGap);       // Z1
}

QSize PanelRow::sizeHint() const { return {320, heightForWidth(320)}; }
QSize PanelRow::minimumSizeHint() const { return {160, Design::kTarget}; }

void PanelRow::paintEvent(QPaintEvent *)
{
    QStylePainter p(this);
    QStyleOptionButton opt;
    initStyleOption(&opt);
    opt.text.clear();
    opt.icon = QIcon();
    p.drawControl(QStyle::CE_PushButtonBevel, opt);
    p.setRenderHint(QPainter::Antialiasing);

    const auto c = ThemeManager::instance()->colors();
    const QColor text = m_current ? c.accentText : palette().color(QPalette::ButtonText);
    const QColor muted = m_current ? c.accentText : palette().color(QPalette::PlaceholderText);
    const int line = Design::type(Design::TextStyle::Body).lineHeight;
    int x = kPad;
    int right = width() - kPad;
    if (!m_icon.isEmpty()) {
        p.drawPixmap(x, kGap + (line - kIcon) / 2,
                     Icons::pixmap(m_icon, kIcon, text, m_current, devicePixelRatioF()));
        x += kIcon + kGap;
    }
    if (m_chevron) {
        p.drawPixmap(right - kIcon, (height() - kIcon) / 2,
                     Icons::pixmap("chevron_right", kIcon, text, false, devicePixelRatioF()));
        right -= kIcon + kGap;
    }
    if (!m_right.isEmpty()) {
        p.setFont(font());
        p.setPen(muted);
        const int w = QFontMetrics(font()).horizontalAdvance(m_right);
        p.drawText(QRect(right - w, kGap, w, line), Qt::AlignRight | Qt::AlignVCenter, m_right);
        right -= w + 2 * kGap;
    }
    int y = kGap + (height() - heightForWidth(width())) / 2;
    for (int i = 0; i < m_lines.size(); ++i) {
        const QFont f = i == 0 ? semibold(font()) : font();
        p.setFont(f);
        p.setPen(text);
        const QRect box(x, y, right - x, 10000);
        const QRect used = QFontMetrics(f).boundingRect(box, Qt::TextWordWrap, m_lines[i]);
        const int h = std::max(line, (used.height() + line - 1) / line * line);
        p.drawText(QRect(x, y, right - x, h), Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignVCenter, m_lines[i]);
        y += h;
    }
}

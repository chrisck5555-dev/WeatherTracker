#pragma once

#include <QEvent>
#include <QFontMetrics>
#include <algorithm>
#include <QHash>
#include <QLabel>

// A word-wrapped label that remembers its height at each width. Qt's nested box layouts ask
// a wrapped label for its height many times per layout pass, at a few widths, and each answer
// lays the whole text out again; with a dozen such labels the Analytics tab took about half a
// second to appear. The remembered heights are forgotten when the text or font changes.
class WrapLabel : public QLabel
{
public:
    explicit WrapLabel(const QString &text, QWidget *parent = nullptr) : QLabel(text, parent)
    {
        setWordWrap(true);
        setTextFormat(Qt::PlainText);
    }
    // It would rather be one line: as wide as its text, wrapping only when there isn't room.
    QSize sizeHint() const override
    {
        const QSize wrapped = QLabel::sizeHint();
        const int oneLine = fontMetrics().horizontalAdvance(text()) + 2 * margin() + 2;
        return {std::max(wrapped.width(), oneLine), wrapped.height()};
    }
    int heightForWidth(int width) const override
    {
        if (text() != m_text) {
            m_heights.clear();
            m_text = text();
        }
        if (const auto it = m_heights.constFind(width); it != m_heights.constEnd())
            return *it;
        const int h = QLabel::heightForWidth(width);
        m_heights.insert(width, h);
        return h;
    }

protected:
    void changeEvent(QEvent *event) override
    {
        if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange)
            m_heights.clear();
        QLabel::changeEvent(event);
    }

private:
    mutable QHash<int, int> m_heights;
    mutable QString m_text;
};

#include "FieldError.h"

#include <QHBoxLayout>
#include <QLabel>

#include "Design.h"
#include "Icons.h"
#include "ThemeManager.h"
#include "Typography.h"

#include <QEvent>
#include <QSet>
#include <algorithm>

FieldError::FieldError(QWidget *parent) : QWidget(parent)
{
    m_icon = new QLabel;
    // As tall as one line of Caption text (20), so the icon sits on the first line's middle.
    m_icon->setFixedSize(Design::kIconInText, Design::type(Design::TextStyle::Caption).lineHeight);
    m_icon->setAlignment(Qt::AlignCenter);
    m_text = new QLabel;
    m_text->setWordWrap(true);
    m_text->setFont(textFont(Design::TextStyle::Caption, font()));
    m_text->setTextFormat(Qt::PlainText);
    m_text->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    auto *row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(Design::kGapButtons);                  // icon to words, as in buttons
    row->addWidget(m_icon, 0, Qt::AlignTop);
    row->addWidget(m_text, 1);
    if (auto *t = ThemeManager::instance())
        connect(t, &ThemeManager::themeChanged, this, &FieldError::restyle);
    restyle();
    hide();
}

void FieldError::restyle()
{
    const QColor c = ThemeManager::instance() ? ThemeManager::instance()->colors().error
                                              : QColor("#b3261e");
    m_text->setStyleSheet(QString("color: %1;").arg(c.name()));
    m_icon->setPixmap(Icons::pixmap("warning", Design::kIconInText, c, true, devicePixelRatioF()));
}

void FieldError::setMessage(const QString &message)
{
    m_text->setText(message);
    if (m_left)
        place();
    setVisible(!message.isEmpty());
    if (m_left && !message.isEmpty())
        raise();
}

void FieldError::anchorBelow(QWidget *left, QWidget *right, QWidget *host)
{
    m_left = left;
    m_right = right;
    m_host = host;
    setParent(host);
    hide();
    place();
}

bool FieldError::eventFilter(QObject *watched, QEvent *event)
{
    switch (event->type()) {
    case QEvent::Move:
    case QEvent::Resize:
    case QEvent::Show:
    case QEvent::LayoutRequest:
    case QEvent::ParentChange:
        place();
        break;
    default:
        break;
    }
    return QWidget::eventFilter(watched, event);
}

void FieldError::place()
{
    if (!m_left || !m_right || !m_host)
        return;
    // Anything between the fields and the host can move them; the blocks are only put into
    // the page later, so this is checked every time.
    for (QWidget *w : {m_left, m_right})
        for (QWidget *a = w; a && a != m_host; a = a->parentWidget())
            if (!m_watched.contains(a)) {
                m_watched.insert(a);
                a->installEventFilter(this);
                connect(a, &QObject::destroyed, this, [this, a] { m_watched.remove(a); });
            }
    if (!m_host->isAncestorOf(m_left) || !m_host->isAncestorOf(m_right))
        return;
    const QPoint topLeft = m_left->mapTo(m_host, QPoint(0, 0));
    const int right = m_right->mapTo(m_host, QPoint(m_right->width(), 0)).x();
    const int w = std::max(0, right - topLeft.x());
    const int h = layout() ? layout()->heightForWidth(w) : sizeHint().height();
    setGeometry(topLeft.x(), topLeft.y() + m_left->height() + Design::kGapButtons / 2, w,
                std::max(h, Design::type(Design::TextStyle::Caption).lineHeight));
}

QString FieldError::message() const { return m_text->text(); }

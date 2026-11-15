#pragma once

#include <QApplication>
#include <QDialog>
#include <QEvent>
#include <QHash>
#include <QPainter>
#include <QPointer>
#include <QWidget>

#include "Theme.h"

// DLG7: while a dialog that needs an answer is open, the window behind it is dimmed with the
// smoke role (30% black), so it's clear the window waits for the answer. Floating panels
// (Search, Go to date, Ctrl+K) are not dialogs and dim nothing. Installed once on the app.
class DialogSmoke : public QObject
{
public:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        auto *dialog = qobject_cast<QDialog *>(watched);
        if (!dialog || !dialog->isWindow())
            return false;
        if (event->type() == QEvent::Show && dialog->isModal() && !dialog->property("wtNoSmoke").toBool())
            cover(dialog);
        else if (event->type() == QEvent::Hide || event->type() == QEvent::Destroy)
            uncover(dialog);
        return false;
    }

private:
    class Smoke : public QWidget
    {
    public:
        explicit Smoke(QWidget *window) : QWidget(window)
        {
            setAttribute(Qt::WA_TransparentForMouseEvents);   // the dialog blocks input anyway
            setFocusPolicy(Qt::NoFocus);
            setProperty("wtFloats", true);
            setGeometry(window->rect());
            window->installEventFilter(this);
        }
        bool eventFilter(QObject *watched, QEvent *event) override
        {
            if (watched == parentWidget() && event->type() == QEvent::Resize)
                setGeometry(parentWidget()->rect());
            return false;
        }

    protected:
        void paintEvent(QPaintEvent *) override
        {
            QPainter(this).fillRect(rect(), Theme::smoke());
        }
    };

    void cover(QDialog *dialog)
    {
        QWidget *owner = dialog->parentWidget() ? dialog->parentWidget()->window()
                                                : QApplication::activeWindow();
        if (!owner || owner == dialog || m_smokes.contains(dialog))
            return;
        auto *smoke = new Smoke(owner);
        smoke->show();
        smoke->raise();
        m_smokes.insert(dialog, smoke);
    }

    void uncover(QDialog *dialog)
    {
        if (QPointer<QWidget> smoke = m_smokes.take(dialog))
            smoke->deleteLater();
    }

    QHash<QObject *, QPointer<QWidget>> m_smokes;
};

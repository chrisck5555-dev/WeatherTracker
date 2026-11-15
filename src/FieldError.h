#pragma once

#include <QSet>
#include <QWidget>

class QLabel;

// A field's error, shown right beside it (FM3): a warning icon and plain words in Caption,
// in the error colour (C1: 4.5:1). Hidden while there is no message; the colours follow the
// look. It never pushes anything (Chris, 2026-11-14): either it sits in room its row already
// has (beside the unit), or anchorBelow() floats it in the gap under a field, taking no room
// in the layout.
class FieldError : public QWidget
{
    Q_OBJECT

public:
    explicit FieldError(QWidget *parent = nullptr);

    void setMessage(const QString &message);   // empty hides it
    QString message() const;

    // Float 4 px under `left`, from left's left edge to right's right edge, in the gap that
    // is already there (S3's 32 between groups). It is drawn on `host`, an ancestor of both
    // that reaches past the gap, so the field's own block doesn't clip it.
    void anchorBelow(QWidget *left, QWidget *right, QWidget *host);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void restyle();
    void place();

    QLabel *m_icon = nullptr;
    QLabel *m_text = nullptr;
    QWidget *m_left = nullptr;
    QWidget *m_right = nullptr;
    QWidget *m_host = nullptr;
    QSet<QObject *> m_watched;
};

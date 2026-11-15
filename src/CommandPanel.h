#pragma once

#include <QList>
#include <QWidget>
#include <functional>

class QLabel;
class QLineEdit;
class QVBoxLayout;
class PanelRow;

// One thing the command menu can do.
struct Command {
    QString label;                  // "Search notes and events"
    QString keys;                   // "Ctrl+F", or "" when it has no key
    QString words;                  // other words to find it by: "find look" (CMD2)
    std::function<void()> run;
    QString icon;                   // its Fluent icon (CMD4)
    bool common = false;            // shown before she types (CMD3)
};

// The command menu (Ctrl+K, CMD1–CMD5): type a few letters, press Enter. Before she types,
// the most useful commands show; typing finds any of them, ignoring capitals and small typos.
// Each row has the command's icon, name and key, so the keys are easy to learn. Up and Down
// move the highlighted row while the typing stays in the box; Ctrl+K or Esc closes it.
class CommandPanel : public QWidget
{
    Q_OBJECT

public:
    explicit CommandPanel(QList<Command> commands, QWidget *parent = nullptr);

    QWidget *footer() const { return m_footer; }

    // CMD2: every typed word is in the command's words, or one typo away from one of them.
    static bool matches(const Command &command, const QString &typed);

signals:
    void chosen(const Command &command);
    void closeRequested();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void filter(const QString &text);
    void setCurrent(int row);
    void runCurrent();

    QList<Command> m_commands;
    QList<PanelRow *> m_rows;
    QLineEdit *m_input = nullptr;
    QLabel *m_none = nullptr;
    QWidget *m_footer = nullptr;
    int m_current = -1;
};

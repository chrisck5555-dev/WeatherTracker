#include "RestoreDialog.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QLocale>
#include <QPushButton>
#include <QVBoxLayout>

#include "Backups.h"
#include "Design.h"
#include "Icons.h"
#include "Typography.h"

RestoreDialog::RestoreDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Restore from backup");
    resize(720, 520);

    QFont f = font();
    f = textFont(Design::TextStyle::Body, f);
    setFont(f);

    const auto backups = Backups::list();

    auto *prompt = new QLabel(backups.isEmpty()
        ? "There are no backups yet. We make one every day."
        : "Choose a backup to go back to. The newest is first.");
    prompt->setWordWrap(true);

    m_list = new QListWidget;
    for (const Backups::Entry &e : backups) {
        const auto &c = e.counts;
        QString text = QLocale().toString(e.day, "dddd, MMMM d, yyyy")        // CF1
            + QString("\n%1 days of weather, %2 notes. Saved %3")
                  .arg(c.weatherDays).arg(c.noteDays)
                  .arg(QLocale().toString(e.saved, "MMM d, h:mm AP"));
        auto *item = new QListWidgetItem(text);
        item->setData(Qt::UserRole, e.path);
        item->setData(Qt::UserRole + 1, "the backup from " + QLocale().toString(e.day, "MMMM d, yyyy")
                                        + " (" + QString::number(c.weatherDays) + " days of weather)");
        item->setSizeHint(QSize(0, 2 * Design::type(Design::TextStyle::Body).lineHeight
                                       + 2 * Design::kGapButtons));            // Z1
        m_list->addItem(item);
    }

    // DLG3: the action on the left, the safe answer on the right; each as wide as its words.
    // Restoring asks again before anything is replaced, and that question has the safe
    // answer as its default (DLG4).
    m_restore = new QPushButton("Restore this backup");
    m_restore->setIcon(Icons::icon("archive_arrow_back"));
    m_restore->setProperty("wtKind", "primary");
    auto *cancel = new QPushButton("Cancel");
    cancel->setIcon(Icons::icon("dismiss"));
    for (auto *b : {m_restore, cancel})
        b->setAutoDefault(false);
    m_restore->setEnabled(false);
    m_restore->setToolTip("Go back to the chosen backup. We ask once more first.");
    cancel->setToolTip("Close without changing anything (Esc)");
    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(Design::kGapButtons);
    buttons->addStretch(1);
    buttons->addWidget(m_restore);
    buttons->addWidget(cancel);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);            // as the other dialogs (Confirm)
    layout->setSpacing(Design::kPadCard);
    layout->addWidget(prompt);
    layout->addWidget(m_list, 1);
    layout->addLayout(buttons);

    connect(m_list, &QListWidget::currentItemChanged, this, [this](QListWidgetItem *item) {
        m_restore->setEnabled(item != nullptr);
    });
    connect(m_restore, &QPushButton::clicked, this, [this] {
        if (auto *item = m_list->currentItem()) {
            m_selected = item->data(Qt::UserRole).toString();
            m_description = item->data(Qt::UserRole + 1).toString();
            accept();
        }
    });
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
}

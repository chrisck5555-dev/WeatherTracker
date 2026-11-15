#pragma once

#include <QDate>
#include <QWidget>

class QLabel;
class QLineEdit;
class QVBoxLayout;
class QTimer;
class Repository;

// Finds days by what is written in their notes or by their events. Each result is a row
// 44+ high that opens its day (DLG6, TB6). Shown by PanelHost, with [Close] pinned at the
// card's bottom (footer()).
class SearchPanel : public QWidget
{
    Q_OBJECT

public:
    explicit SearchPanel(Repository &repo, QWidget *parent = nullptr);

    QWidget *footer() const { return m_footer; }

signals:
    void dayChosen(const QDate &date);
    void closeRequested();

private:
    void runSearch();

    Repository &m_repo;
    QLineEdit *m_input = nullptr;
    QLabel *m_status = nullptr;
    QVBoxLayout *m_list = nullptr;
    QWidget *m_footer = nullptr;
    QTimer *m_delay = nullptr;
    bool m_done = false;
};

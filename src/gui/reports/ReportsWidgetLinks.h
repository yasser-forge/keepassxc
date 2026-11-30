/*
 *  Copyright (C) 2026 KeePassXC Team <team@keepassxc.org>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 2 or (at your option)
 *  version 3 of the License.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef KEEPASSXC_REPORTSWIDGETLINKS_H
#define KEEPASSXC_REPORTSWIDGETLINKS_H

#include <QSharedPointer>
#include <QWidget>

#include "core/EntryLinks.h"

class Database;
class Entry;
class QComboBox;
class QLabel;
class QLineEdit;
class QTreeWidget;
class QTreeWidgetItem;

class ReportsWidgetLinks : public QWidget
{
    Q_OBJECT

public:
    explicit ReportsWidgetLinks(QWidget* parent = nullptr);
    ~ReportsWidgetLinks() override;

    void loadSettings(QSharedPointer<Database> db);
    void saveSettings();

public slots:
    void refreshReport();

signals:
    void entryActivated(Entry* entry);

private slots:
    void applyFilter();
    void handleItemActivated(QTreeWidgetItem* item, int column);

private:
    QSharedPointer<Database> m_db;
    QList<EntryLinkSummary> m_summaries;

    QLabel* m_summaryLabel;
    QComboBox* m_modeCombo;
    QLineEdit* m_filterEdit;
    QTreeWidget* m_treeWidget;
};

#endif // KEEPASSXC_REPORTSWIDGETLINKS_H

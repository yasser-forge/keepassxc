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

#ifndef KEEPASSXC_ENTRYLINKSWIDGET_H
#define KEEPASSXC_ENTRYLINKSWIDGET_H

#include <QHash>
#include <QList>
#include <QPointer>
#include <QSharedPointer>
#include <QUuid>
#include <QWidget>

#include "core/EntryLinks.h"

class CustomData;
class Database;
class Entry;
class QCompleter;
class QLineEdit;
class QPushButton;
class QStringListModel;
class QTableWidget;
class QToolButton;

class EntryLinksWidget : public QWidget
{
    Q_OBJECT

public:
    explicit EntryLinksWidget(QWidget* parent = nullptr);
    ~EntryLinksWidget() override;

    void setEntry(Entry* entry, QSharedPointer<Database> db, CustomData* customData);
    void setCurrentUsernameHint(const QString& username);
    void setReadOnly(bool readOnly);
    void clear();

signals:
    void linksModified();
    void entryLinked(Entry* targetEntry);
    void useReferenceUsernameRequested(const QString& referenceString);

private slots:
    void quickAddLink();
    void browseEntry();
    void editSelectedLink();
    void convertSelectedTextToEntry();
    void useSelectedLinkAsUsername();
    void removeSelectedLink();
    void showTableContextMenu(const QPoint& pos);
    void updateButtons();

private:
    void refreshTable();
    void refreshCompleters();
    void syncToCustomData();

    QPointer<Entry> m_entry;
    QSharedPointer<Database> m_db;
    QPointer<CustomData> m_customData;
    QList<EntryLink> m_links;
    QString m_currentUsernameHint;
    bool m_readOnly = false;

    QHash<QString, QUuid> m_entryLookup;
    QUuid m_pickedEntryUuid;
    QString m_pickedEntryTitle;

    QLineEdit* m_targetEdit;
    QToolButton* m_browseButton;
    QLineEdit* m_relationEdit;
    QPushButton* m_addButton;
    QPushButton* m_createEntryButton;
    QPushButton* m_removeButton;

    QStringListModel* m_targetCompleterModel;
    QCompleter* m_targetCompleter;
    QStringListModel* m_relationCompleterModel;
    QCompleter* m_relationCompleter;

    QTableWidget* m_linksTable;
};

#endif // KEEPASSXC_ENTRYLINKSWIDGET_H

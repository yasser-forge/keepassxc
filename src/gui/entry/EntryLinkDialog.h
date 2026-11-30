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

#ifndef KEEPASSXC_ENTRYLINKDIALOG_H
#define KEEPASSXC_ENTRYLINKDIALOG_H

#include <QDialog>
#include <QUuid>

#include "core/EntryLinks.h"

class Database;
class Entry;
class QCompleter;
class QDialogButtonBox;
class QLineEdit;
class QRadioButton;
class QStackedWidget;
class QTreeWidget;
class QTreeWidgetItem;

class EntryLinkDialog : public QDialog
{
    Q_OBJECT

public:
    explicit EntryLinkDialog(const Database* db,
                             const Entry* currentEntry,
                             const EntryLink& initialLink = {},
                             QWidget* parent = nullptr);
    ~EntryLinkDialog() override;

    EntryLink entryLink() const;

private slots:
    void updateMode();
    void filterEntries(const QString& text);
    void updateAcceptState();

private:
    void populateEntries(const QUuid& preselectUuid);

    const Database* m_db;
    const Entry* m_currentEntry;

    QRadioButton* m_entryModeRadio;
    QRadioButton* m_textModeRadio;
    QStackedWidget* m_stackedWidget;

    QLineEdit* m_searchEdit;
    QTreeWidget* m_entryTree;

    QLineEdit* m_textLabelEdit;
    QLineEdit* m_relationEdit;
    QCompleter* m_relationCompleter;
    QDialogButtonBox* m_buttonBox;
};

#endif // KEEPASSXC_ENTRYLINKDIALOG_H

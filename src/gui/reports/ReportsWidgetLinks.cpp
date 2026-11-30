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

#include "ReportsWidgetLinks.h"

#include <algorithm>

#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "core/Database.h"
#include "core/Entry.h"
#include "core/Group.h"
#include "gui/Icons.h"

namespace
{
    enum FilterMode
    {
        ImpactLinkedOnly = 0,
        UnlinkedOnly = 1,
        AllActive = 2
    };
} // namespace

ReportsWidgetLinks::ReportsWidgetLinks(QWidget* parent)
    : QWidget(parent)
    , m_summaryLabel(new QLabel(this))
    , m_modeCombo(new QComboBox(this))
    , m_filterEdit(new QLineEdit(this))
    , m_treeWidget(new QTreeWidget(this))
{
    auto* layout = new QVBoxLayout(this);

    m_summaryLabel->setWordWrap(true);
    layout->addWidget(m_summaryLabel);

    auto* controlsLayout = new QHBoxLayout();
    m_modeCombo->addItem(tr("Linked Entries (Dependency Impact)"), ImpactLinkedOnly);
    m_modeCombo->addItem(tr("Entries Without Links"), UnlinkedOnly);
    m_modeCombo->addItem(tr("All Active Entries"), AllActive);

    m_filterEdit->setPlaceholderText(tr("Filter by title, username, group, or role..."));
    m_filterEdit->setClearButtonEnabled(true);

    controlsLayout->addWidget(m_modeCombo);
    controlsLayout->addWidget(m_filterEdit, 1);
    layout->addLayout(controlsLayout);

    m_treeWidget->setColumnCount(5);
    m_treeWidget->setHeaderLabels({tr("Title"), tr("Group"), tr("Username"), tr("Linked"), tr("Roles")});
    m_treeWidget->setRootIsDecorated(false);
    m_treeWidget->setAlternatingRowColors(true);
    m_treeWidget->setSortingEnabled(false);
    m_treeWidget->header()->setSectionResizeMode(0, QHeaderView::Interactive);
    m_treeWidget->header()->setSectionResizeMode(1, QHeaderView::Interactive);
    m_treeWidget->header()->setSectionResizeMode(2, QHeaderView::Interactive);
    m_treeWidget->header()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_treeWidget->header()->setStretchLastSection(true);
    m_treeWidget->setColumnWidth(0, 170);
    m_treeWidget->setColumnWidth(1, 140);
    m_treeWidget->setColumnWidth(2, 160);
    layout->addWidget(m_treeWidget, 1);

    connect(m_modeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ReportsWidgetLinks::applyFilter);
    connect(m_filterEdit, &QLineEdit::textChanged, this, &ReportsWidgetLinks::applyFilter);
    connect(m_treeWidget, &QTreeWidget::itemDoubleClicked, this, &ReportsWidgetLinks::handleItemActivated);
}

ReportsWidgetLinks::~ReportsWidgetLinks() = default;

void ReportsWidgetLinks::loadSettings(QSharedPointer<Database> db)
{
    m_db = std::move(db);
    refreshReport();
}

void ReportsWidgetLinks::saveSettings()
{
}

void ReportsWidgetLinks::refreshReport()
{
    m_summaries = EntryLinks::databaseSummary(m_db.data());

    std::sort(m_summaries.begin(), m_summaries.end(), [](const EntryLinkSummary& a, const EntryLinkSummary& b) {
        if (a.totalCount != b.totalCount) {
            return a.totalCount > b.totalCount;
        }
        return a.title.compare(b.title, Qt::CaseInsensitive) < 0;
    });

    int linkedEntriesCount = 0;
    int unlinkedEntriesCount = 0;
    const EntryLinkSummary* topEntry = nullptr;
    for (const auto& item : m_summaries) {
        if (item.totalCount > 0) {
            ++linkedEntriesCount;
            if (!topEntry || item.totalCount > topEntry->totalCount) {
                topEntry = &item;
            }
        } else {
            ++unlinkedEntriesCount;
        }
    }

    QString summaryText =
        tr("Linked entries: %1  |  Without links: %2").arg(linkedEntriesCount).arg(unlinkedEntriesCount);
    if (topEntry) {
        summaryText += QStringLiteral("  |  ")
                       + tr("Highest dependency: %1 (%2)").arg(topEntry->title).arg(topEntry->totalCount);
    }
    m_summaryLabel->setText(summaryText);

    applyFilter();
}

void ReportsWidgetLinks::applyFilter()
{
    m_treeWidget->clear();

    const int mode = m_modeCombo->currentData().toInt();
    const QString needle = m_filterEdit->text().trimmed();

    QList<QTreeWidgetItem*> items;
    for (const auto& summary : m_summaries) {
        if (!summary.entry) {
            continue;
        }
        if (mode == ImpactLinkedOnly && summary.totalCount == 0) {
            continue;
        }
        if (mode == UnlinkedOnly && summary.totalCount > 0) {
            continue;
        }

        const QString rolesJoined = summary.roles.join(QStringLiteral(", "));
        if (!needle.isEmpty()) {
            const bool match = summary.title.contains(needle, Qt::CaseInsensitive)
                               || summary.groupPath.contains(needle, Qt::CaseInsensitive)
                               || summary.username.contains(needle, Qt::CaseInsensitive)
                               || rolesJoined.contains(needle, Qt::CaseInsensitive);
            if (!match) {
                continue;
            }
        }

        auto* item = new QTreeWidgetItem(
            {summary.title, summary.groupPath, summary.username, QString::number(summary.totalCount), rolesJoined});
        item->setIcon(0, QIcon(Icons::entryIconPixmap(summary.entry, IconSize::Default)));
        item->setData(0, Qt::UserRole, summary.entry->uuid());
        item->setToolTip(0, tr("Double-click to edit this entry"));
        items.append(item);
    }

    m_treeWidget->addTopLevelItems(items);
}

void ReportsWidgetLinks::handleItemActivated(QTreeWidgetItem* item, int)
{
    if (!item || !m_db || !m_db->rootGroup()) {
        return;
    }
    const QUuid uuid = item->data(0, Qt::UserRole).toUuid();
    if (uuid.isNull()) {
        return;
    }
    if (Entry* entry = m_db->rootGroup()->findEntryByUuid(uuid, true)) {
        emit entryActivated(entry);
    }
}

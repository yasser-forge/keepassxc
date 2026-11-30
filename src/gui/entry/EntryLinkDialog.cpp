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

#include "EntryLinkDialog.h"

#include <QCompleter>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QStackedWidget>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "core/Database.h"
#include "core/Entry.h"
#include "core/Group.h"
#include "gui/Icons.h"

EntryLinkDialog::EntryLinkDialog(const Database* db,
                                 const Entry* currentEntry,
                                 const EntryLink& initialLink,
                                 QWidget* parent)
    : QDialog(parent)
    , m_db(db)
    , m_currentEntry(currentEntry)
    , m_entryModeRadio(new QRadioButton(tr("Choose an entry"), this))
    , m_textModeRadio(new QRadioButton(tr("Type a service name"), this))
    , m_stackedWidget(new QStackedWidget(this))
    , m_searchEdit(new QLineEdit(this))
    , m_entryTree(new QTreeWidget(this))
    , m_textLabelEdit(new QLineEdit(this))
    , m_relationEdit(new QLineEdit(this))
    , m_relationCompleter(new QCompleter(EntryLinks::relationSuggestions(db), this))
    , m_buttonBox(new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this))
{
    setWindowTitle(initialLink.isValid() ? tr("Edit Link") : tr("Add Link"));
    resize(560, 420);

    auto* mainLayout = new QVBoxLayout(this);

    // Link type selector
    auto* modeLayout = new QHBoxLayout();
    modeLayout->addWidget(new QLabel(tr("Link type:"), this));
    modeLayout->addWidget(m_entryModeRadio);
    modeLayout->addWidget(m_textModeRadio);
    modeLayout->addStretch();
    mainLayout->addLayout(modeLayout);

    // Page 0: Existing entry picker
    auto* entryPage = new QWidget(this);
    auto* entryPageLayout = new QVBoxLayout(entryPage);
    entryPageLayout->setContentsMargins(0, 0, 0, 0);

    m_searchEdit->setPlaceholderText(tr("Filter by title, username, or group..."));
    m_searchEdit->setClearButtonEnabled(true);
    entryPageLayout->addWidget(m_searchEdit);

    m_entryTree->setColumnCount(3);
    m_entryTree->setHeaderLabels({tr("Title"), tr("Username"), tr("Group")});
    m_entryTree->setRootIsDecorated(false);
    m_entryTree->setAlternatingRowColors(true);
    m_entryTree->setSelectionMode(QAbstractItemView::SingleSelection);
    m_entryTree->setSortingEnabled(true);
    m_entryTree->sortByColumn(0, Qt::AscendingOrder);
    m_entryTree->header()->setSectionResizeMode(0, QHeaderView::Interactive);
    m_entryTree->header()->setSectionResizeMode(1, QHeaderView::Interactive);
    m_entryTree->header()->setStretchLastSection(true);
    m_entryTree->setColumnWidth(0, 180);
    m_entryTree->setColumnWidth(1, 180);
    entryPageLayout->addWidget(m_entryTree);
    m_stackedWidget->addWidget(entryPage);

    // Page 1: Free-text service input
    auto* textPage = new QWidget(this);
    auto* textPageLayout = new QFormLayout(textPage);
    textPageLayout->setContentsMargins(0, 6, 0, 6);
    m_textLabelEdit->setPlaceholderText(tr("e.g., Bank account, Instagram, Recovery phone..."));
    textPageLayout->addRow(tr("Service name:"), m_textLabelEdit);
    m_stackedWidget->addWidget(textPage);

    mainLayout->addWidget(m_stackedWidget, 1);

    // Relation field (free-text with autocomplete from existing database relations)
    auto* relationLayout = new QFormLayout();
    m_relationEdit->setPlaceholderText(tr("e.g., Login email, Recovery email, 2FA, Bank..."));
    m_relationEdit->setClearButtonEnabled(true);
    m_relationCompleter->setCaseSensitivity(Qt::CaseInsensitive);
    m_relationCompleter->setFilterMode(Qt::MatchContains);
    m_relationCompleter->setCompletionMode(QCompleter::PopupCompletion);
    m_relationEdit->setCompleter(m_relationCompleter);
    relationLayout->addRow(tr("Role / Note:"), m_relationEdit);
    mainLayout->addLayout(relationLayout);

    mainLayout->addWidget(m_buttonBox);

    // Populate initial state
    const bool startTextMode = (initialLink.type == EntryLink::Type::Text);
    m_textModeRadio->setChecked(startTextMode);
    m_entryModeRadio->setChecked(!startTextMode);
    if (startTextMode) {
        m_textLabelEdit->setText(initialLink.label);
    }
    m_relationEdit->setText(initialLink.relation);

    populateEntries(initialLink.type == EntryLink::Type::Entry ? initialLink.targetUuid : QUuid());

    connect(m_entryModeRadio, &QRadioButton::toggled, this, &EntryLinkDialog::updateMode);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &EntryLinkDialog::filterEntries);
    connect(m_entryTree, &QTreeWidget::itemSelectionChanged, this, &EntryLinkDialog::updateAcceptState);
    connect(m_entryTree, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem*) {
        if (m_buttonBox->button(QDialogButtonBox::Ok)->isEnabled()) {
            accept();
        }
    });
    connect(m_textLabelEdit, &QLineEdit::textChanged, this, &EntryLinkDialog::updateAcceptState);
    connect(m_buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(m_buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

    updateMode();
    updateAcceptState();
}

EntryLinkDialog::~EntryLinkDialog() = default;

void EntryLinkDialog::populateEntries(const QUuid& preselectUuid)
{
    m_entryTree->clear();
    if (!m_db || !m_db->rootGroup()) {
        return;
    }

    const QList<Entry*> entries = m_db->rootGroup()->entriesRecursive(false);
    for (const Entry* entry : entries) {
        if (!entry || entry == m_currentEntry) {
            continue;
        }
        const bool isPreselected = !preselectUuid.isNull() && entry->uuid() == preselectUuid;
        if (entry->isRecycled() && !isPreselected) {
            continue;
        }

        const QString title = entry->resolveMultiplePlaceholders(entry->title());
        const QString username = entry->resolveMultiplePlaceholders(entry->username());
        const QString groupPath = entry->group() ? entry->group()->hierarchy().join(QStringLiteral(" / ")) : QString();

        auto* item = new QTreeWidgetItem(m_entryTree);
        item->setIcon(0, QIcon(Icons::entryIconPixmap(entry, IconSize::Default)));
        item->setText(0, title);
        item->setText(1, username);
        item->setText(2, groupPath);
        item->setData(0, Qt::UserRole, entry->uuid());
        item->setData(0, Qt::UserRole + 1, title);

        if (isPreselected) {
            m_entryTree->setCurrentItem(item);
            m_entryTree->scrollToItem(item);
        }
    }
}

void EntryLinkDialog::updateMode()
{
    const bool entryMode = m_entryModeRadio->isChecked();
    m_stackedWidget->setCurrentIndex(entryMode ? 0 : 1);
    if (entryMode) {
        m_searchEdit->setFocus();
    } else {
        m_textLabelEdit->setFocus();
    }
    updateAcceptState();
}

void EntryLinkDialog::filterEntries(const QString& text)
{
    const QString needle = text.trimmed();
    const int count = m_entryTree->topLevelItemCount();
    for (int i = 0; i < count; ++i) {
        QTreeWidgetItem* item = m_entryTree->topLevelItem(i);
        if (needle.isEmpty()) {
            item->setHidden(false);
            continue;
        }
        const bool match = item->text(0).contains(needle, Qt::CaseInsensitive)
                           || item->text(1).contains(needle, Qt::CaseInsensitive)
                           || item->text(2).contains(needle, Qt::CaseInsensitive);
        item->setHidden(!match);
    }
}

void EntryLinkDialog::updateAcceptState()
{
    bool valid = false;
    if (m_entryModeRadio->isChecked()) {
        const auto selected = m_entryTree->selectedItems();
        valid = !selected.isEmpty() && !selected.first()->data(0, Qt::UserRole).toUuid().isNull();
    } else {
        valid = !m_textLabelEdit->text().trimmed().isEmpty();
    }
    m_buttonBox->button(QDialogButtonBox::Ok)->setEnabled(valid);
}

EntryLink EntryLinkDialog::entryLink() const
{
    EntryLink link;
    link.relation = m_relationEdit->text().trimmed();

    if (m_entryModeRadio->isChecked()) {
        link.type = EntryLink::Type::Entry;
        const auto selected = m_entryTree->selectedItems();
        if (!selected.isEmpty()) {
            link.targetUuid = selected.first()->data(0, Qt::UserRole).toUuid();
            link.label = selected.first()->data(0, Qt::UserRole + 1).toString();
        }
    } else {
        link.type = EntryLink::Type::Text;
        link.label = m_textLabelEdit->text().trimmed();
    }

    return link;
}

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

#include "EntryLinksWidget.h"

#include <QCheckBox>
#include <QComboBox>
#include <QCompleter>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QStringListModel>
#include <QTableWidget>
#include <QToolButton>
#include <QVBoxLayout>

#include "core/Config.h"
#include "core/CustomData.h"
#include "core/Database.h"
#include "core/Entry.h"
#include "core/Group.h"
#include "gui/Icons.h"
#include "gui/PasswordWidget.h"
#include "gui/entry/EntryLinkDialog.h"

namespace
{
    QIcon iconForResolvedLink(const ResolvedEntryLink& item)
    {
        if (item.type == EntryLink::Type::Text) {
            return icons()->icon(QStringLiteral("tag"));
        }
        if (item.entry) {
            return QIcon(Icons::entryIconPixmap(item.entry, IconSize::Default));
        }
        return icons()->icon(QStringLiteral("dialog-warning"));
    }

    QString displayTitle(const ResolvedEntryLink& item)
    {
        if (item.isMissing) {
            return QStringLiteral("%1 (%2)").arg(item.title, EntryLinksWidget::tr("Missing"));
        }
        if (item.isRecycled) {
            return QStringLiteral("%1 (%2)").arg(item.title, EntryLinksWidget::tr("Recycle Bin"));
        }
        return item.title;
    }

    QString entryDisplayKey(const Entry* entry)
    {
        const QString title = entry->resolveMultiplePlaceholders(entry->title());
        const QString username = entry->resolveMultiplePlaceholders(entry->username()).trimmed();
        if (!username.isEmpty()) {
            return QStringLiteral("%1 (%2)").arg(title, username);
        }
        return title;
    }

    class CreateLinkedEntryDialog : public QDialog
    {
    public:
        CreateLinkedEntryDialog(Database* db,
                                const Entry* sourceEntry,
                                const QString& initialTitle,
                                const QString& usernameHint,
                                QWidget* parent = nullptr)
            : QDialog(parent)
            , m_sourceEntry(sourceEntry)
            , m_titleEdit(new QLineEdit(initialTitle, this))
            , m_groupCombo(new QComboBox(this))
            , m_usernameEdit(new QLineEdit(this))
            , m_shareUsernameRefCheck(new QCheckBox(EntryLinksWidget::tr("Share source username dynamically ({REF})"), this))
            , m_passwordEdit(new PasswordWidget(this))
            , m_urlEdit(new QLineEdit(this))
            , m_buttonBox(new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this))
        {
            setWindowTitle(EntryLinksWidget::tr("Create Entry from Service"));
            resize(440, 260);

            auto* layout = new QVBoxLayout(this);
            auto* form = new QFormLayout();

            form->addRow(EntryLinksWidget::tr("Title:"), m_titleEdit);

            // Populate non-recycled groups
            const Group* preferredGroup = sourceEntry && sourceEntry->group() ? sourceEntry->group() : db->rootGroup();
            const QList<Group*> groups = db && db->rootGroup() ? db->rootGroup()->groupsRecursive(true) : QList<Group*>();
            int selectedIndex = 0;
            for (Group* group : groups) {
                if (!group || group->isRecycled()) {
                    continue;
                }
                const QString path = group->hierarchy().join(QStringLiteral(" / "));
                m_groupCombo->addItem(path, group->uuid());
                if (group == preferredGroup) {
                    selectedIndex = m_groupCombo->count() - 1;
                }
            }
            if (m_groupCombo->count() > 0) {
                m_groupCombo->setCurrentIndex(selectedIndex);
            }
            form->addRow(EntryLinksWidget::tr("Group:"), m_groupCombo);

            const QString refStr = EntryLinks::usernameReference(sourceEntry);
            const QString effectiveUsername =
                !usernameHint.trimmed().isEmpty()
                    ? usernameHint.trimmed()
                    : (sourceEntry ? sourceEntry->resolveMultiplePlaceholders(sourceEntry->username()).trimmed()
                                   : QString());
            const bool canShareRef = !refStr.isEmpty() && !effectiveUsername.isEmpty();

            m_shareUsernameRefCheck->setEnabled(canShareRef);
            m_shareUsernameRefCheck->setChecked(canShareRef);
            if (canShareRef) {
                m_usernameEdit->setText(refStr);
                m_usernameEdit->setReadOnly(true);
            } else {
                m_usernameEdit->setText(effectiveUsername);
            }
            form->addRow(EntryLinksWidget::tr("Username:"), m_usernameEdit);
            form->addRow(QString(), m_shareUsernameRefCheck);

            m_passwordEdit->enablePasswordGenerator();
            m_passwordEdit->setQualityVisible(true);
            m_passwordEdit->setShowPassword(!config()->get(Config::Security_PasswordsHidden).toBool());
            form->addRow(EntryLinksWidget::tr("Password:"), m_passwordEdit);

            m_urlEdit->setPlaceholderText(QStringLiteral("https://example.com"));
            form->addRow(EntryLinksWidget::tr("URL:"), m_urlEdit);

            layout->addLayout(form);
            layout->addWidget(m_buttonBox);

            connect(m_shareUsernameRefCheck, &QCheckBox::toggled, this, [this, refStr, effectiveUsername](bool checked) {
                m_usernameEdit->setReadOnly(checked);
                m_usernameEdit->setText(checked ? refStr : effectiveUsername);
            });
            connect(m_titleEdit, &QLineEdit::textChanged, this, [this](const QString& text) {
                m_buttonBox->button(QDialogButtonBox::Ok)->setEnabled(!text.trimmed().isEmpty());
            });
            connect(m_buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
            connect(m_buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

            m_buttonBox->button(QDialogButtonBox::Ok)->setEnabled(!m_titleEdit->text().trimmed().isEmpty());
            m_passwordEdit->setFocus();
        }

        QString title() const
        {
            return m_titleEdit->text().trimmed();
        }

        QUuid groupUuid() const
        {
            return m_groupCombo->currentData().toUuid();
        }

        QString username() const
        {
            return m_usernameEdit->text().trimmed();
        }

        QString password() const
        {
            return m_passwordEdit->text();
        }

        QString url() const
        {
            return m_urlEdit->text().trimmed();
        }

    private:
        const Entry* m_sourceEntry;
        QLineEdit* m_titleEdit;
        QComboBox* m_groupCombo;
        QLineEdit* m_usernameEdit;
        QCheckBox* m_shareUsernameRefCheck;
        PasswordWidget* m_passwordEdit;
        QLineEdit* m_urlEdit;
        QDialogButtonBox* m_buttonBox;
    };
} // namespace

EntryLinksWidget::EntryLinksWidget(QWidget* parent)
    : QWidget(parent)
    , m_targetEdit(new QLineEdit(this))
    , m_browseButton(new QToolButton(this))
    , m_relationEdit(new QLineEdit(this))
    , m_addButton(new QPushButton(tr("Add"), this))
    , m_createEntryButton(new QPushButton(tr("Create Entry..."), this))
    , m_removeButton(new QPushButton(tr("Remove"), this))
    , m_targetCompleterModel(new QStringListModel(this))
    , m_targetCompleter(new QCompleter(m_targetCompleterModel, this))
    , m_relationCompleterModel(new QStringListModel(this))
    , m_relationCompleter(new QCompleter(m_relationCompleterModel, this))
    , m_linksTable(new QTableWidget(this))
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(6);

    // Quick inline add row
    auto* inputLayout = new QHBoxLayout();
    inputLayout->setSpacing(6);

    m_targetEdit->setPlaceholderText(tr("Service name or search an entry..."));
    m_targetEdit->setClearButtonEnabled(true);
    m_targetCompleter->setCaseSensitivity(Qt::CaseInsensitive);
    m_targetCompleter->setFilterMode(Qt::MatchContains);
    m_targetCompleter->setCompletionMode(QCompleter::PopupCompletion);
    m_targetEdit->setCompleter(m_targetCompleter);

    m_browseButton->setText(QStringLiteral("..."));
    m_browseButton->setToolTip(tr("Pick an entry from the database..."));

    m_relationEdit->setPlaceholderText(tr("Role (e.g. Login, Recovery, Bank...)"));
    m_relationEdit->setClearButtonEnabled(true);
    m_relationCompleter->setCaseSensitivity(Qt::CaseInsensitive);
    m_relationCompleter->setFilterMode(Qt::MatchContains);
    m_relationCompleter->setCompletionMode(QCompleter::PopupCompletion);
    m_relationEdit->setCompleter(m_relationCompleter);

    m_createEntryButton->setToolTip(tr("Convert the selected text service into a real database entry"));

    inputLayout->addWidget(m_targetEdit, 3);
    inputLayout->addWidget(m_browseButton, 0);
    inputLayout->addWidget(m_relationEdit, 2);
    inputLayout->addWidget(m_addButton, 0);
    inputLayout->addWidget(m_createEntryButton, 0);
    inputLayout->addWidget(m_removeButton, 0);
    mainLayout->addLayout(inputLayout);

    // Unified compact table
    m_linksTable->setColumnCount(3);
    m_linksTable->setHorizontalHeaderLabels({tr("Account / Service"), tr("Details"), tr("Role")});
    m_linksTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_linksTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_linksTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_linksTable->setAlternatingRowColors(true);
    m_linksTable->setContextMenuPolicy(Qt::CustomContextMenu);
    m_linksTable->verticalHeader()->setVisible(false);
    m_linksTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Interactive);
    m_linksTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Interactive);
    m_linksTable->horizontalHeader()->setStretchLastSection(true);
    m_linksTable->setColumnWidth(0, 170);
    m_linksTable->setColumnWidth(1, 150);
    m_linksTable->setMinimumHeight(80);
    m_linksTable->setMaximumHeight(150);
    mainLayout->addWidget(m_linksTable);

    connect(m_targetCompleter, QOverload<const QString&>::of(&QCompleter::activated), this, [this](const QString& text) {
        m_pickedEntryUuid = m_entryLookup.value(text);
        m_pickedEntryTitle = text;
    });
    connect(m_targetEdit, &QLineEdit::textEdited, this, [this](const QString& text) {
        if (text != m_pickedEntryTitle) {
            m_pickedEntryUuid = QUuid();
            m_pickedEntryTitle.clear();
        }
        updateButtons();
    });
    connect(m_targetEdit, &QLineEdit::textChanged, this, &EntryLinksWidget::updateButtons);
    connect(m_targetEdit, &QLineEdit::returnPressed, this, &EntryLinksWidget::quickAddLink);
    connect(m_relationEdit, &QLineEdit::returnPressed, this, &EntryLinksWidget::quickAddLink);
    connect(m_browseButton, &QToolButton::clicked, this, &EntryLinksWidget::browseEntry);
    connect(m_addButton, &QPushButton::clicked, this, &EntryLinksWidget::quickAddLink);
    connect(m_createEntryButton, &QPushButton::clicked, this, &EntryLinksWidget::convertSelectedTextToEntry);
    connect(m_removeButton, &QPushButton::clicked, this, &EntryLinksWidget::removeSelectedLink);
    connect(m_linksTable, &QTableWidget::itemSelectionChanged, this, &EntryLinksWidget::updateButtons);
    connect(m_linksTable, &QTableWidget::customContextMenuRequested, this, &EntryLinksWidget::showTableContextMenu);
    connect(m_linksTable, &QTableWidget::itemDoubleClicked, this, [this](QTableWidgetItem*) {
        if (!m_readOnly) {
            editSelectedLink();
        }
    });

    updateButtons();
}

EntryLinksWidget::~EntryLinksWidget() = default;

void EntryLinksWidget::setEntry(Entry* entry, QSharedPointer<Database> db, CustomData* customData)
{
    m_entry = entry;
    m_db = std::move(db);
    m_customData = customData;
    m_links = EntryLinks::fromCustomData(m_customData);
    m_currentUsernameHint = entry ? entry->username() : QString();

    m_targetEdit->clear();
    m_relationEdit->clear();
    m_pickedEntryUuid = QUuid();
    m_pickedEntryTitle.clear();

    refreshCompleters();
    refreshTable();
    updateButtons();
}

void EntryLinksWidget::setCurrentUsernameHint(const QString& username)
{
    m_currentUsernameHint = username;
}

void EntryLinksWidget::setReadOnly(bool readOnly)
{
    m_readOnly = readOnly;
    m_targetEdit->setEnabled(!readOnly);
    m_relationEdit->setEnabled(!readOnly);
    updateButtons();
}

void EntryLinksWidget::clear()
{
    m_entry.clear();
    m_db.reset();
    m_customData.clear();
    m_links.clear();
    m_currentUsernameHint.clear();
    m_entryLookup.clear();
    m_pickedEntryUuid = QUuid();
    m_pickedEntryTitle.clear();
    m_targetEdit->clear();
    m_relationEdit->clear();
    m_linksTable->setRowCount(0);
    m_linksTable->setVisible(false);
    updateButtons();
}

void EntryLinksWidget::quickAddLink()
{
    if (m_readOnly || !m_db) {
        return;
    }

    const QString targetText = m_targetEdit->text().trimmed();
    if (targetText.isEmpty()) {
        return;
    }

    EntryLink newLink;
    newLink.relation = m_relationEdit->text().trimmed();

    Entry* linkedTargetEntry = nullptr;
    QUuid matchedUuid = m_pickedEntryUuid;
    if (matchedUuid.isNull() && m_entryLookup.contains(targetText)) {
        matchedUuid = m_entryLookup.value(targetText);
    }

    if (!matchedUuid.isNull() && m_db->rootGroup()) {
        if (Entry* target = m_db->rootGroup()->findEntryByUuid(matchedUuid, true)) {
            linkedTargetEntry = target;
            newLink.type = EntryLink::Type::Entry;
            newLink.targetUuid = target->uuid();
            newLink.label = target->resolveMultiplePlaceholders(target->title());
        }
    }

    if (newLink.targetUuid.isNull()) {
        newLink.type = EntryLink::Type::Text;
        newLink.label = targetText;
    }

    if (!newLink.isValid()) {
        return;
    }

    m_links.append(newLink);
    syncToCustomData();
    m_targetEdit->clear();
    m_relationEdit->clear();
    m_pickedEntryUuid = QUuid();
    m_pickedEntryTitle.clear();

    refreshTable();
    refreshCompleters();
    m_linksTable->selectRow(m_links.size() - 1);
    updateButtons();
    emit linksModified();
    if (linkedTargetEntry) {
        emit entryLinked(linkedTargetEntry);
    }
}

void EntryLinksWidget::browseEntry()
{
    if (m_readOnly || !m_db) {
        return;
    }

    EntryLink initial;
    initial.type = EntryLink::Type::Entry;
    initial.relation = m_relationEdit->text().trimmed();

    EntryLinkDialog dialog(m_db.data(), m_entry, initial, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    const EntryLink newLink = dialog.entryLink();
    if (!newLink.isValid()) {
        return;
    }

    m_links.append(newLink);
    syncToCustomData();
    m_targetEdit->clear();
    m_relationEdit->clear();
    m_pickedEntryUuid = QUuid();
    m_pickedEntryTitle.clear();

    refreshTable();
    refreshCompleters();
    m_linksTable->selectRow(m_links.size() - 1);
    updateButtons();
    emit linksModified();

    if (newLink.type == EntryLink::Type::Entry && m_db->rootGroup()) {
        if (Entry* target = m_db->rootGroup()->findEntryByUuid(newLink.targetUuid, true)) {
            emit entryLinked(target);
        }
    }
}

void EntryLinksWidget::editSelectedLink()
{
    if (m_readOnly || !m_db) {
        return;
    }

    const int row = m_linksTable->currentRow();
    if (row < 0 || row >= m_links.size()) {
        return;
    }

    EntryLinkDialog dialog(m_db.data(), m_entry, m_links.at(row), this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    const EntryLink updated = dialog.entryLink();
    if (!updated.isValid() || updated == m_links.at(row)) {
        return;
    }

    m_links[row] = updated;
    syncToCustomData();
    refreshTable();
    refreshCompleters();
    m_linksTable->selectRow(row);
    updateButtons();
    emit linksModified();
}

void EntryLinksWidget::convertSelectedTextToEntry()
{
    if (m_readOnly || !m_db || !m_db->rootGroup()) {
        return;
    }

    const int row = m_linksTable->currentRow();
    if (row < 0 || row >= m_links.size() || m_links.at(row).type != EntryLink::Type::Text) {
        return;
    }

    const EntryLink textLink = m_links.at(row);
    CreateLinkedEntryDialog dialog(m_db.data(), m_entry, textLink.label, m_currentUsernameHint, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    Group* targetGroup = m_db->rootGroup()->findGroupByUuid(dialog.groupUuid());
    if (!targetGroup) {
        targetGroup = m_entry && m_entry->group() ? m_entry->group() : m_db->rootGroup();
    }

    auto* newEntry = new Entry();
    newEntry->setUuid(QUuid::createUuid());
    newEntry->setTitle(dialog.title());
    newEntry->setUsername(dialog.username());
    newEntry->setPassword(dialog.password());
    newEntry->setUrl(dialog.url());
    newEntry->setGroup(targetGroup);

    EntryLink converted;
    converted.type = EntryLink::Type::Entry;
    converted.targetUuid = newEntry->uuid();
    converted.label = newEntry->title();
    converted.relation = textLink.relation;

    m_links[row] = converted;
    syncToCustomData();
    refreshTable();
    refreshCompleters();
    m_linksTable->selectRow(row);
    updateButtons();
    emit linksModified();
}

void EntryLinksWidget::useSelectedLinkAsUsername()
{
    if (m_readOnly || !m_db || !m_db->rootGroup()) {
        return;
    }

    const int row = m_linksTable->currentRow();
    if (row < 0 || row >= m_links.size() || m_links.at(row).type != EntryLink::Type::Entry) {
        return;
    }

    if (const Entry* target = m_db->rootGroup()->findEntryByUuid(m_links.at(row).targetUuid, true)) {
        const QString ref = EntryLinks::usernameReference(target);
        if (!ref.isEmpty()) {
            emit useReferenceUsernameRequested(ref);
        }
    }
}

void EntryLinksWidget::removeSelectedLink()
{
    if (m_readOnly) {
        return;
    }

    const int row = m_linksTable->currentRow();
    if (row < 0 || row >= m_links.size()) {
        return;
    }

    m_links.removeAt(row);
    syncToCustomData();
    refreshTable();
    if (!m_links.isEmpty()) {
        m_linksTable->selectRow(qMin(row, m_links.size() - 1));
    }
    updateButtons();
    emit linksModified();
}

void EntryLinksWidget::showTableContextMenu(const QPoint& pos)
{
    if (m_readOnly || !m_db) {
        return;
    }

    const int row = m_linksTable->currentRow();
    if (row < 0 || row >= m_links.size()) {
        return;
    }

    QMenu menu(this);
    menu.addAction(tr("Edit..."), this, &EntryLinksWidget::editSelectedLink);
    if (m_links.at(row).type == EntryLink::Type::Text) {
        menu.addAction(tr("Create Entry..."), this, &EntryLinksWidget::convertSelectedTextToEntry);
    } else if (m_db->rootGroup()) {
        if (const Entry* target = m_db->rootGroup()->findEntryByUuid(m_links.at(row).targetUuid, true)) {
            if (!target->username().trimmed().isEmpty()) {
                menu.addAction(tr("Use as Username ({REF})"), this, &EntryLinksWidget::useSelectedLinkAsUsername);
            }
        }
    }
    menu.addSeparator();
    menu.addAction(tr("Remove"), this, &EntryLinksWidget::removeSelectedLink);
    menu.exec(m_linksTable->viewport()->mapToGlobal(pos));
}

void EntryLinksWidget::updateButtons()
{
    const bool hasInput = !m_targetEdit->text().trimmed().isEmpty();
    const int row = m_linksTable->currentRow();
    const bool isOwnRow = row >= 0 && row < m_links.size();
    const bool isTextRow = isOwnRow && m_links.at(row).type == EntryLink::Type::Text;

    m_browseButton->setEnabled(!m_readOnly && !m_db.isNull());
    m_addButton->setEnabled(!m_readOnly && !m_db.isNull() && hasInput);
    m_createEntryButton->setEnabled(!m_readOnly && !m_db.isNull() && isTextRow);
    m_removeButton->setEnabled(!m_readOnly && isOwnRow);
}

void EntryLinksWidget::refreshCompleters()
{
    m_entryLookup.clear();
    QStringList entryKeys;

    if (m_db && m_db->rootGroup()) {
        const QList<Entry*> entries = m_db->rootGroup()->entriesRecursive(false);
        for (const Entry* entry : entries) {
            if (!entry || entry == m_entry || entry->isRecycled()) {
                continue;
            }
            const QString key = entryDisplayKey(entry);
            if (!key.isEmpty() && !m_entryLookup.contains(key)) {
                m_entryLookup.insert(key, entry->uuid());
                entryKeys.append(key);
            }
        }
    }
    entryKeys.sort(Qt::CaseInsensitive);
    m_targetCompleterModel->setStringList(entryKeys);

    QStringList relations = EntryLinks::relationSuggestions(m_db.data());
    for (const auto& link : m_links) {
        const QString rel = link.relation.trimmed();
        if (!rel.isEmpty() && !relations.contains(rel, Qt::CaseInsensitive)) {
            relations.append(rel);
        }
    }
    relations.sort(Qt::CaseInsensitive);
    m_relationCompleterModel->setStringList(relations);
}

void EntryLinksWidget::refreshTable()
{
    m_linksTable->setRowCount(0);

    const QList<ResolvedEntryLink> ownLinks = EntryLinks::outgoingLinks(m_entry, m_links);
    const QList<ResolvedEntryLink> otherLinks = EntryLinks::incomingLinks(m_entry);
    const int totalRows = ownLinks.size() + otherLinks.size();

    m_linksTable->setVisible(totalRows > 0);
    if (totalRows == 0) {
        return;
    }

    m_linksTable->setRowCount(totalRows);

    for (int i = 0; i < ownLinks.size(); ++i) {
        const auto& item = ownLinks.at(i);
        auto* titleItem = new QTableWidgetItem(iconForResolvedLink(item), displayTitle(item));
        auto* detailItem = new QTableWidgetItem(item.type == EntryLink::Type::Text ? tr("Text service") : item.detail);
        auto* relationItem = new QTableWidgetItem(item.relation);

        if (item.isMissing || item.isRecycled) {
            const QColor mutedColor = palette().color(QPalette::Disabled, QPalette::Text);
            titleItem->setForeground(mutedColor);
        }

        m_linksTable->setItem(i, 0, titleItem);
        m_linksTable->setItem(i, 1, detailItem);
        m_linksTable->setItem(i, 2, relationItem);
    }

    const QColor mutedColor = palette().color(QPalette::Disabled, QPalette::Text);
    for (int j = 0; j < otherLinks.size(); ++j) {
        const int row = ownLinks.size() + j;
        const auto& item = otherLinks.at(j);
        const QString title = displayTitle(item);
        const QString roleText = item.relation.isEmpty()
                                     ? tr("Linked from %1").arg(title)
                                     : QStringLiteral("%1 (%2)").arg(item.relation, tr("from %1").arg(title));

        auto* titleItem = new QTableWidgetItem(iconForResolvedLink(item), title);
        auto* detailItem = new QTableWidgetItem(item.detail);
        auto* relationItem = new QTableWidgetItem(roleText);

        titleItem->setForeground(mutedColor);
        detailItem->setForeground(mutedColor);
        relationItem->setForeground(mutedColor);

        const QString tooltip = tr("Added inside \"%1\". Edit that entry to change or remove this link.").arg(title);
        titleItem->setToolTip(tooltip);
        detailItem->setToolTip(tooltip);
        relationItem->setToolTip(tooltip);

        m_linksTable->setItem(row, 0, titleItem);
        m_linksTable->setItem(row, 1, detailItem);
        m_linksTable->setItem(row, 2, relationItem);
    }
}

void EntryLinksWidget::syncToCustomData()
{
    EntryLinks::saveToCustomData(m_customData, m_links);
}

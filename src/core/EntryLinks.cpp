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

#include "EntryLinks.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

#include "core/CustomData.h"
#include "core/Database.h"
#include "core/Entry.h"
#include "core/Group.h"

namespace
{
    const QString TypeEntryValue = QStringLiteral("entry");
    const QString TypeTextValue = QStringLiteral("text");
    const QString KeyType = QStringLiteral("type");
    const QString KeyUuid = QStringLiteral("uuid");
    const QString KeyLabel = QStringLiteral("label");
    const QString KeyRelation = QStringLiteral("relation");

    QString entryDetail(const Entry* entry)
    {
        if (!entry) {
            return {};
        }
        const QString username = entry->resolveMultiplePlaceholders(entry->username()).trimmed();
        if (!username.isEmpty()) {
            return username;
        }
        if (entry->group()) {
            return entry->group()->hierarchy().join(QStringLiteral(" / "));
        }
        return {};
    }
} // namespace

bool EntryLink::isValid() const
{
    if (type == Type::Entry) {
        return !targetUuid.isNull();
    }
    return !label.trimmed().isEmpty();
}

namespace EntryLinks
{
    QString serialize(const QList<EntryLink>& links)
    {
        QJsonArray array;
        for (const auto& link : links) {
            if (!link.isValid()) {
                continue;
            }
            QJsonObject obj;
            obj.insert(KeyType, link.type == EntryLink::Type::Entry ? TypeEntryValue : TypeTextValue);
            if (link.type == EntryLink::Type::Entry) {
                obj.insert(KeyUuid, link.targetUuid.toString(QUuid::WithoutBraces));
                if (!link.label.trimmed().isEmpty()) {
                    obj.insert(KeyLabel, link.label.trimmed());
                }
            } else {
                obj.insert(KeyLabel, link.label.trimmed());
            }
            if (!link.relation.trimmed().isEmpty()) {
                obj.insert(KeyRelation, link.relation.trimmed());
            }
            array.append(obj);
        }
        if (array.isEmpty()) {
            return {};
        }
        return QString::fromUtf8(QJsonDocument(array).toJson(QJsonDocument::Compact));
    }

    QList<EntryLink> deserialize(const QString& json)
    {
        QList<EntryLink> result;
        if (json.trimmed().isEmpty()) {
            return result;
        }

        QJsonParseError parseError;
        const QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8(), &parseError);
        if (parseError.error != QJsonParseError::NoError || !doc.isArray()) {
            return result;
        }

        const QJsonArray array = doc.array();
        result.reserve(array.size());
        for (const QJsonValue& value : array) {
            if (!value.isObject()) {
                continue;
            }
            const QJsonObject obj = value.toObject();
            EntryLink link;
            const QString typeStr = obj.value(KeyType).toString();
            if (typeStr == TypeTextValue) {
                link.type = EntryLink::Type::Text;
            } else if (typeStr == TypeEntryValue) {
                link.type = EntryLink::Type::Entry;
                link.targetUuid = QUuid::fromString(obj.value(KeyUuid).toString());
            } else {
                continue;
            }
            link.label = obj.value(KeyLabel).toString().trimmed();
            link.relation = obj.value(KeyRelation).toString().trimmed();
            if (link.isValid()) {
                result.append(link);
            }
        }
        return result;
    }

    QList<EntryLink> fromCustomData(const CustomData* customData)
    {
        if (!customData || !customData->hasKey(CustomData::EntryLinks)) {
            return {};
        }
        return deserialize(customData->value(CustomData::EntryLinks));
    }

    void saveToCustomData(CustomData* customData, const QList<EntryLink>& links)
    {
        if (!customData) {
            return;
        }
        const QString serialized = serialize(links);
        if (serialized.isEmpty()) {
            customData->remove(CustomData::EntryLinks);
        } else {
            customData->set(CustomData::EntryLinks, serialized);
        }
    }

    QList<EntryLink> fromEntry(const Entry* entry)
    {
        if (!entry) {
            return {};
        }
        return fromCustomData(entry->customData());
    }

    QList<ResolvedEntryLink> outgoingLinks(const Entry* entry, const QList<EntryLink>& links)
    {
        QList<ResolvedEntryLink> resolved;
        resolved.reserve(links.size());

        const Database* db = entry ? entry->database() : nullptr;
        const Group* rootGroup = db ? db->rootGroup() : nullptr;

        for (const auto& link : links) {
            if (!link.isValid()) {
                continue;
            }
            ResolvedEntryLink item;
            item.direction = ResolvedEntryLink::Direction::Outgoing;
            item.type = link.type;
            item.relation = link.relation;

            if (link.type == EntryLink::Type::Text) {
                item.title = link.label;
                resolved.append(item);
                continue;
            }

            item.entryUuid = link.targetUuid;
            Entry* target = rootGroup ? rootGroup->findEntryByUuid(link.targetUuid, true) : nullptr;
            if (target) {
                item.entry = target;
                item.title = target->resolveMultiplePlaceholders(target->title());
                if (item.title.isEmpty()) {
                    item.title = link.label;
                }
                item.detail = entryDetail(target);
                item.isRecycled = target->isRecycled();
            } else {
                item.isMissing = true;
                item.title = !link.label.isEmpty() ? link.label : link.targetUuid.toString(QUuid::WithoutBraces);
            }
            resolved.append(item);
        }
        return resolved;
    }

    QList<ResolvedEntryLink> outgoingLinks(const Entry* entry)
    {
        return outgoingLinks(entry, fromEntry(entry));
    }

    QList<ResolvedEntryLink> incomingLinks(const Entry* targetEntry)
    {
        QList<ResolvedEntryLink> resolved;
        if (!targetEntry || targetEntry->uuid().isNull()) {
            return resolved;
        }
        const Database* db = targetEntry->database();
        const Group* rootGroup = db ? db->rootGroup() : nullptr;
        if (!rootGroup) {
            return resolved;
        }

        const QUuid targetUuid = targetEntry->uuid();
        const QList<Entry*> entries = rootGroup->entriesRecursive(false);
        for (Entry* source : entries) {
            if (!source || source == targetEntry) {
                continue;
            }
            const QList<EntryLink> links = fromEntry(source);
            for (const auto& link : links) {
                if (link.type == EntryLink::Type::Entry && link.targetUuid == targetUuid) {
                    ResolvedEntryLink item;
                    item.direction = ResolvedEntryLink::Direction::Incoming;
                    item.type = EntryLink::Type::Entry;
                    item.entry = source;
                    item.entryUuid = source->uuid();
                    item.title = source->resolveMultiplePlaceholders(source->title());
                    item.detail = entryDetail(source);
                    item.relation = link.relation;
                    item.isRecycled = source->isRecycled();
                    resolved.append(item);
                }
            }
        }
        return resolved;
    }

    QList<ResolvedEntryLink> allLinks(const Entry* entry)
    {
        QList<ResolvedEntryLink> result = outgoingLinks(entry);
        result.append(incomingLinks(entry));
        return result;
    }

    QStringList relationSuggestions(const Database* db)
    {
        if (!db || !db->rootGroup()) {
            return {};
        }

        QSet<QString> uniqueRelations;
        const QList<Entry*> entries = db->rootGroup()->entriesRecursive(false);
        for (const Entry* entry : entries) {
            const QList<EntryLink> links = fromEntry(entry);
            for (const auto& link : links) {
                const QString trimmed = link.relation.trimmed();
                if (!trimmed.isEmpty()) {
                    uniqueRelations.insert(trimmed);
                }
            }
        }

        QStringList sorted = uniqueRelations.values();
        sorted.sort(Qt::CaseInsensitive);
        return sorted;
    }

    QString usernameReference(const Entry* entry)
    {
        if (!entry || entry->uuid().isNull()) {
            return {};
        }
        return QStringLiteral("{REF:U@I:%1}").arg(entry->uuidToHex());
    }

    QList<EntryLinkSummary> databaseSummary(const Database* db)
    {
        if (!db || !db->rootGroup()) {
            return {};
        }

        const QList<Entry*> allEntries = db->rootGroup()->entriesRecursive(false);
        QList<Entry*> activeEntries;
        activeEntries.reserve(allEntries.size());

        QHash<QUuid, int> outgoingCounts;
        QHash<QUuid, int> incomingCounts;
        QHash<QUuid, QSet<QString>> rolesByEntry;

        for (Entry* entry : allEntries) {
            if (!entry || entry->isRecycled()) {
                continue;
            }
            activeEntries.append(entry);

            const QList<EntryLink> links = fromEntry(entry);
            if (links.isEmpty()) {
                continue;
            }

            outgoingCounts[entry->uuid()] += links.size();
            for (const auto& link : links) {
                const QString role = link.relation.trimmed();
                if (!role.isEmpty()) {
                    rolesByEntry[entry->uuid()].insert(role);
                }
                if (link.type == EntryLink::Type::Entry && !link.targetUuid.isNull()
                    && link.targetUuid != entry->uuid()) {
                    incomingCounts[link.targetUuid] += 1;
                    if (!role.isEmpty()) {
                        rolesByEntry[link.targetUuid].insert(role);
                    }
                }
            }
        }

        QList<EntryLinkSummary> summaries;
        summaries.reserve(activeEntries.size());
        for (Entry* entry : activeEntries) {
            EntryLinkSummary summary;
            summary.entry = entry;
            summary.title = entry->resolveMultiplePlaceholders(entry->title());
            summary.username = entry->resolveMultiplePlaceholders(entry->username());
            summary.groupPath = entry->group() ? entry->group()->hierarchy().join(QStringLiteral(" / ")) : QString();
            summary.outgoingCount = outgoingCounts.value(entry->uuid(), 0);
            summary.incomingCount = incomingCounts.value(entry->uuid(), 0);
            summary.totalCount = summary.outgoingCount + summary.incomingCount;

            QStringList roles = rolesByEntry.value(entry->uuid()).values();
            roles.sort(Qt::CaseInsensitive);
            summary.roles = roles;
            summaries.append(summary);
        }

        return summaries;
    }
} // namespace EntryLinks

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

#ifndef KEEPASSXC_ENTRYLINKS_H
#define KEEPASSXC_ENTRYLINKS_H

#include <QList>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QUuid>

class CustomData;
class Database;
class Entry;

/**
 * Stored outgoing link record attached to an entry via CustomData::EntryLinks.
 */
struct EntryLink
{
    enum class Type
    {
        Entry,
        Text
    };

    Type type = Type::Entry;
    QUuid targetUuid;
    QString label;
    QString relation;

    bool isValid() const;
    bool operator==(const EntryLink& other) const = default;
};

/**
 * Resolved outgoing or incoming link prepared for UI display and navigation.
 */
struct ResolvedEntryLink
{
    enum class Direction
    {
        Outgoing,
        Incoming
    };

    Direction direction = Direction::Outgoing;
    EntryLink::Type type = EntryLink::Type::Entry;
    QPointer<Entry> entry;
    QUuid entryUuid;
    QString title;
    QString detail;
    QString relation;
    bool isRecycled = false;
    bool isMissing = false;
};

/**
 * Aggregated link summary for a database entry (used by Dependency & Recovery reports).
 */
struct EntryLinkSummary
{
    QPointer<Entry> entry;
    QString title;
    QString username;
    QString groupPath;
    int outgoingCount = 0;
    int incomingCount = 0;
    int totalCount = 0;
    QStringList roles;
};

namespace EntryLinks
{
    QString serialize(const QList<EntryLink>& links);
    QList<EntryLink> deserialize(const QString& json);

    QList<EntryLink> fromCustomData(const CustomData* customData);
    void saveToCustomData(CustomData* customData, const QList<EntryLink>& links);

    QList<EntryLink> fromEntry(const Entry* entry);

    QList<ResolvedEntryLink> outgoingLinks(const Entry* entry, const QList<EntryLink>& links);
    QList<ResolvedEntryLink> outgoingLinks(const Entry* entry);
    QList<ResolvedEntryLink> incomingLinks(const Entry* targetEntry);
    QList<ResolvedEntryLink> allLinks(const Entry* entry);

    QStringList relationSuggestions(const Database* db);
    QString usernameReference(const Entry* entry);
    QList<EntryLinkSummary> databaseSummary(const Database* db);
} // namespace EntryLinks

#endif // KEEPASSXC_ENTRYLINKS_H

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

#ifndef KEEPASSXC_ENTRYTEMPLATES_H
#define KEEPASSXC_ENTRYTEMPLATES_H

#include <QDateTime>
#include <QList>
#include <QString>

class CustomData;
class Entry;
class EntryAttributes;

enum class EntryTemplateId
{
    Standard,
    CreditCard,
    BankAccount,
    Identity,
    SecureNote,
    WifiRouter,
    ApiCredential,
    ServerDatabase,
    SoftwareLicense,
    Membership,
    MedicalRecord
};

enum class EntryTemplateCategory
{
    Primary,
    DeveloperIT,
    Personal
};

struct EntryTemplateField
{
    QString key;
    QString label;
    QString placeholder;
    bool isProtected = false;
    bool isMultiline = false;
};

struct EntryTemplateDefinition
{
    EntryTemplateId id = EntryTemplateId::Standard;
    EntryTemplateCategory category = EntryTemplateCategory::Primary;
    QString idString;
    QString name;
    int iconNumber = 0;
    QList<EntryTemplateField> fields;
};

namespace EntryTemplates
{
    QList<EntryTemplateDefinition> allTemplates();
    EntryTemplateDefinition definition(EntryTemplateId id);

    EntryTemplateId idFromString(const QString& idString);
    QString idToString(EntryTemplateId id);

    EntryTemplateId fromCustomData(const CustomData* customData);
    void saveToCustomData(CustomData* customData, EntryTemplateId id);

    EntryTemplateId detectFromEntry(const Entry* entry);
    EntryTemplateId detectFromAttributes(const EntryAttributes* attributes);

    void applyTemplateToEntry(Entry* entry, EntryTemplateId id);

    bool isExpiryFieldKey(const QString& fieldKey);
    QDateTime parseExpiryDate(const QString& text);
    QString detectCardBrand(const QString& cardNumber);
    QString formatCardNumber(const QString& cardNumber);
    QString maskCardNumberLast4(const QString& cardNumber);
} // namespace EntryTemplates

#endif // KEEPASSXC_ENTRYTEMPLATES_H

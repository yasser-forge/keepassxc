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

#include "EntryTemplates.h"

#include <QDate>
#include <QObject>
#include <QRegularExpression>
#include <QTime>

#include "core/CustomData.h"
#include "core/Entry.h"
#include "core/EntryAttributes.h"

namespace
{
    const QString IdStandard = QStringLiteral("standard");
    const QString IdCreditCard = QStringLiteral("credit_card");
    const QString IdBankAccount = QStringLiteral("bank_account");
    const QString IdIdentity = QStringLiteral("identity");
    const QString IdSecureNote = QStringLiteral("secure_note");
    const QString IdWifiRouter = QStringLiteral("wifi_router");
    const QString IdApiCredential = QStringLiteral("api_credential");
    const QString IdServerDatabase = QStringLiteral("server_database");
    const QString IdSoftwareLicense = QStringLiteral("software_license");
    const QString IdMembership = QStringLiteral("membership");
    const QString IdMedicalRecord = QStringLiteral("medical_record");

    constexpr int IconWifi = 1;
    constexpr int IconServer = 3;
    constexpr int IconIdentity = 9;
    constexpr int IconApiKey = 13;
    constexpr int IconMedical = 21;
    constexpr int IconSecureNote = 44;
    constexpr int IconMembership = 56;
    constexpr int IconMoney = 66;
    constexpr int IconLicense = 67;
} // namespace

namespace EntryTemplates
{
    QList<EntryTemplateDefinition> allTemplates()
    {
        return {
            definition(EntryTemplateId::Standard),
            // Primary daily templates (5)
            definition(EntryTemplateId::CreditCard),
            definition(EntryTemplateId::BankAccount),
            definition(EntryTemplateId::Identity),
            definition(EntryTemplateId::SecureNote),
            definition(EntryTemplateId::WifiRouter),
            // Developer & IT templates (3)
            definition(EntryTemplateId::ApiCredential),
            definition(EntryTemplateId::ServerDatabase),
            definition(EntryTemplateId::SoftwareLicense),
            // Personal & Records templates (2)
            definition(EntryTemplateId::Membership),
            definition(EntryTemplateId::MedicalRecord),
        };
    }

    EntryTemplateDefinition definition(EntryTemplateId id)
    {
        switch (id) {
        case EntryTemplateId::CreditCard:
            return {
                EntryTemplateId::CreditCard,
                EntryTemplateCategory::Primary,
                IdCreditCard,
                QObject::tr("Credit / Debit Card"),
                IconMoney,
                {
                    {QStringLiteral("Cardholder Name"), QObject::tr("Cardholder Name"), QObject::tr("Full name on card"), false, false},
                    {QStringLiteral("Card Number"), QObject::tr("Card Number"), QStringLiteral("4111 2222 3333 4444"), true, false},
                    {QStringLiteral("Brand"), QObject::tr("Brand / Network"), QObject::tr("Visa, Mastercard, ..."), false, false},
                    {QStringLiteral("Expiration"), QObject::tr("Expiration (MM/YY)"), QStringLiteral("MM/YY"), false, false},
                    {QStringLiteral("CVV"), QObject::tr("CVV / Security Code"), QStringLiteral("123"), true, false},
                    {QStringLiteral("PIN"), QObject::tr("PIN"), QStringLiteral("1234"), true, false},
                },
            };

        case EntryTemplateId::BankAccount:
            return {
                EntryTemplateId::BankAccount,
                EntryTemplateCategory::Primary,
                IdBankAccount,
                QObject::tr("Bank Account"),
                IconMoney,
                {
                    {QStringLiteral("Bank Name"), QObject::tr("Bank Name"), QObject::tr("Name of bank"), false, false},
                    {QStringLiteral("Account Holder"), QObject::tr("Account Holder"), QObject::tr("Full name on account"), false, false},
                    {QStringLiteral("Account Type"), QObject::tr("Account Type"), QObject::tr("Checking, Savings, ..."), false, false},
                    {QStringLiteral("Account Number"), QObject::tr("Account Number"), QString(), true, false},
                    {QStringLiteral("IBAN"), QObject::tr("IBAN"), QString(), true, false},
                    {QStringLiteral("SWIFT / BIC"), QObject::tr("SWIFT / BIC"), QString(), false, false},
                    {QStringLiteral("Routing / Branch"), QObject::tr("Routing / Branch Code"), QString(), false, false},
                    {QStringLiteral("PIN"), QObject::tr("PIN / Phone Banking"), QString(), true, false},
                },
            };

        case EntryTemplateId::Identity:
            return {
                EntryTemplateId::Identity,
                EntryTemplateCategory::Primary,
                IdIdentity,
                QObject::tr("Identity / Document"),
                IconIdentity,
                {
                    {QStringLiteral("Full Name"), QObject::tr("Full Name"), QString(), false, false},
                    {QStringLiteral("Document Type"), QObject::tr("Document Type"), QObject::tr("Passport, National ID, Driver's License..."), false, false},
                    {QStringLiteral("Document Number"), QObject::tr("Document Number"), QString(), true, false},
                    {QStringLiteral("Issue Date"), QObject::tr("Issue Date"), QStringLiteral("YYYY-MM-DD"), false, false},
                    {QStringLiteral("Expiry Date"), QObject::tr("Expiry Date"), QStringLiteral("YYYY-MM-DD"), false, false},
                    {QStringLiteral("Issuing Country"), QObject::tr("Nationality / Issuer"), QString(), false, false},
                    {QStringLiteral("Phone"), QObject::tr("Phone"), QString(), false, false},
                    {QStringLiteral("Email"), QObject::tr("Email"), QString(), false, false},
                    {QStringLiteral("Company"), QObject::tr("Company / Organization"), QString(), false, false},
                    {QStringLiteral("Address"), QObject::tr("Address"), QObject::tr("Street, City, Country..."), false, true},
                },
            };

        case EntryTemplateId::SecureNote:
            return {
                EntryTemplateId::SecureNote,
                EntryTemplateCategory::Primary,
                IdSecureNote,
                QObject::tr("Secure Note / Recovery Codes"),
                IconSecureNote,
                {
                    {QStringLiteral("Category"), QObject::tr("Category"), QObject::tr("2FA Backup, Seed Phrase, Secret..."), false, false},
                    {QStringLiteral("Recovery Codes"), QObject::tr("Recovery Codes / Secret"), QObject::tr("Paste sensitive codes or text here..."), true, true},
                },
            };

        case EntryTemplateId::WifiRouter:
            return {
                EntryTemplateId::WifiRouter,
                EntryTemplateCategory::Primary,
                IdWifiRouter,
                QObject::tr("Wi-Fi / Router"),
                IconWifi,
                {
                    {QStringLiteral("Network Name (SSID)"), QObject::tr("Network Name (SSID)"), QString(), false, false},
                    {QStringLiteral("Wi-Fi Password"), QObject::tr("Wi-Fi Password"), QString(), true, false},
                    {QStringLiteral("Security Type"), QObject::tr("Security Type"), QObject::tr("WPA3, WPA2..."), false, false},
                    {QStringLiteral("Router IP"), QObject::tr("Router IP / Admin URL"), QStringLiteral("http://192.168.1.1"), false, false},
                    {QStringLiteral("Router Admin Password"), QObject::tr("Router Admin Password"), QString(), true, false},
                },
            };

        case EntryTemplateId::ApiCredential:
            return {
                EntryTemplateId::ApiCredential,
                EntryTemplateCategory::DeveloperIT,
                IdApiCredential,
                QObject::tr("API Credential"),
                IconApiKey,
                {
                    {QStringLiteral("Provider"), QObject::tr("Provider / Service"), QObject::tr("OpenAI, AWS, GitHub..."), false, false},
                    {QStringLiteral("API Key"), QObject::tr("API Key / Client ID"), QString(), true, false},
                    {QStringLiteral("API Secret"), QObject::tr("API Secret / Token"), QString(), true, false},
                    {QStringLiteral("Endpoint"), QObject::tr("Endpoint / Scope"), QString(), false, false},
                    {QStringLiteral("Expires"), QObject::tr("Token Expiry"), QStringLiteral("YYYY-MM-DD"), false, false},
                },
            };

        case EntryTemplateId::ServerDatabase:
            return {
                EntryTemplateId::ServerDatabase,
                EntryTemplateCategory::DeveloperIT,
                IdServerDatabase,
                QObject::tr("Server / Database"),
                IconServer,
                {
                    {QStringLiteral("Host / IP"), QObject::tr("Host / IP"), QString(), false, false},
                    {QStringLiteral("Port"), QObject::tr("Port"), QStringLiteral("22, 5432, 3306..."), false, false},
                    {QStringLiteral("Database Name"), QObject::tr("Database / Service"), QString(), false, false},
                    {QStringLiteral("Server Username"), QObject::tr("Username"), QString(), false, false},
                    {QStringLiteral("Server Password"), QObject::tr("Password"), QString(), true, false},
                },
            };

        case EntryTemplateId::SoftwareLicense:
            return {
                EntryTemplateId::SoftwareLicense,
                EntryTemplateCategory::DeveloperIT,
                IdSoftwareLicense,
                QObject::tr("Software License"),
                IconLicense,
                {
                    {QStringLiteral("Software Name"), QObject::tr("Software Name"), QString(), false, false},
                    {QStringLiteral("Version"), QObject::tr("Version"), QString(), false, false},
                    {QStringLiteral("License Key"), QObject::tr("License Key"), QString(), true, true},
                    {QStringLiteral("Registered Email"), QObject::tr("Registered Email"), QString(), false, false},
                    {QStringLiteral("Purchase Date"), QObject::tr("Purchase / Renewal Date"), QStringLiteral("YYYY-MM-DD"), false, false},
                },
            };

        case EntryTemplateId::Membership:
            return {
                EntryTemplateId::Membership,
                EntryTemplateCategory::Personal,
                IdMembership,
                QObject::tr("Membership / Subscription"),
                IconMembership,
                {
                    {QStringLiteral("Organization"), QObject::tr("Organization / Club"), QString(), false, false},
                    {QStringLiteral("Member ID"), QObject::tr("Member ID"), QString(), true, false},
                    {QStringLiteral("Member PIN"), QObject::tr("PIN"), QString(), true, false},
                    {QStringLiteral("Renewal Date"), QObject::tr("Renewal / Expiry Date"), QStringLiteral("YYYY-MM-DD"), false, false},
                    {QStringLiteral("Support Phone"), QObject::tr("Support Phone"), QString(), false, false},
                },
            };

        case EntryTemplateId::MedicalRecord:
            return {
                EntryTemplateId::MedicalRecord,
                EntryTemplateCategory::Personal,
                IdMedicalRecord,
                QObject::tr("Medical Record / Insurance"),
                IconMedical,
                {
                    {QStringLiteral("Provider"), QObject::tr("Insurer / Clinic"), QString(), false, false},
                    {QStringLiteral("Policy Number"), QObject::tr("Policy / Patient ID"), QString(), true, false},
                    {QStringLiteral("Blood Type"), QObject::tr("Blood Type"), QObject::tr("O+, A-, ..."), false, false},
                    {QStringLiteral("Emergency Contact"), QObject::tr("Emergency Contact"), QString(), false, false},
                    {QStringLiteral("Medical Notes"), QObject::tr("Allergies / Medications"), QString(), true, true},
                },
            };

        case EntryTemplateId::Standard:
        default:
            return {
                EntryTemplateId::Standard,
                EntryTemplateCategory::Primary,
                IdStandard,
                QObject::tr("Standard Login"),
                Entry::DefaultIconNumber,
                {},
            };
        }
    }

    EntryTemplateId idFromString(const QString& idString)
    {
        const QString normalized = idString.trimmed().toLower();
        if (normalized == IdCreditCard) {
            return EntryTemplateId::CreditCard;
        }
        if (normalized == IdBankAccount) {
            return EntryTemplateId::BankAccount;
        }
        if (normalized == IdIdentity) {
            return EntryTemplateId::Identity;
        }
        if (normalized == IdSecureNote) {
            return EntryTemplateId::SecureNote;
        }
        if (normalized == IdWifiRouter) {
            return EntryTemplateId::WifiRouter;
        }
        if (normalized == IdApiCredential) {
            return EntryTemplateId::ApiCredential;
        }
        if (normalized == IdServerDatabase) {
            return EntryTemplateId::ServerDatabase;
        }
        if (normalized == IdSoftwareLicense) {
            return EntryTemplateId::SoftwareLicense;
        }
        if (normalized == IdMembership) {
            return EntryTemplateId::Membership;
        }
        if (normalized == IdMedicalRecord) {
            return EntryTemplateId::MedicalRecord;
        }
        return EntryTemplateId::Standard;
    }

    QString idToString(EntryTemplateId id)
    {
        return definition(id).idString;
    }

    EntryTemplateId fromCustomData(const CustomData* customData)
    {
        if (!customData || !customData->hasKey(CustomData::EntryTemplate)) {
            return EntryTemplateId::Standard;
        }
        return idFromString(customData->value(CustomData::EntryTemplate));
    }

    void saveToCustomData(CustomData* customData, EntryTemplateId id)
    {
        if (!customData) {
            return;
        }
        if (id == EntryTemplateId::Standard) {
            customData->remove(CustomData::EntryTemplate);
        } else {
            customData->set(CustomData::EntryTemplate, idToString(id));
        }
    }

    EntryTemplateId detectFromAttributes(const EntryAttributes* attributes)
    {
        if (!attributes) {
            return EntryTemplateId::Standard;
        }
        if (attributes->hasKey(QStringLiteral("Card Number")) || attributes->hasKey(QStringLiteral("CVV"))) {
            return EntryTemplateId::CreditCard;
        }
        if (attributes->hasKey(QStringLiteral("IBAN")) || attributes->hasKey(QStringLiteral("Account Number"))
            || attributes->hasKey(QStringLiteral("SWIFT / BIC"))) {
            return EntryTemplateId::BankAccount;
        }
        if (attributes->hasKey(QStringLiteral("Document Number"))) {
            return EntryTemplateId::Identity;
        }
        if (attributes->hasKey(QStringLiteral("Network Name (SSID)")) || attributes->hasKey(QStringLiteral("Router IP"))) {
            return EntryTemplateId::WifiRouter;
        }
        if (attributes->hasKey(QStringLiteral("Recovery Codes"))) {
            return EntryTemplateId::SecureNote;
        }
        if (attributes->hasKey(QStringLiteral("API Key")) || attributes->hasKey(QStringLiteral("API Secret"))) {
            return EntryTemplateId::ApiCredential;
        }
        if (attributes->hasKey(QStringLiteral("Host / IP")) || attributes->hasKey(QStringLiteral("Database Name"))) {
            return EntryTemplateId::ServerDatabase;
        }
        if (attributes->hasKey(QStringLiteral("License Key"))) {
            return EntryTemplateId::SoftwareLicense;
        }
        if (attributes->hasKey(QStringLiteral("Member ID"))) {
            return EntryTemplateId::Membership;
        }
        if (attributes->hasKey(QStringLiteral("Policy Number")) || attributes->hasKey(QStringLiteral("Blood Type"))) {
            return EntryTemplateId::MedicalRecord;
        }
        return EntryTemplateId::Standard;
    }

    EntryTemplateId detectFromEntry(const Entry* entry)
    {
        if (!entry) {
            return EntryTemplateId::Standard;
        }
        const EntryTemplateId explicitId = fromCustomData(entry->customData());
        if (explicitId != EntryTemplateId::Standard) {
            return explicitId;
        }
        return detectFromAttributes(entry->attributes());
    }

    void applyTemplateToEntry(Entry* entry, EntryTemplateId id)
    {
        if (!entry) {
            return;
        }
        saveToCustomData(entry->customData(), id);
        const EntryTemplateDefinition def = definition(id);
        if (id != EntryTemplateId::Standard && def.iconNumber >= 0) {
            entry->setIcon(def.iconNumber);
        }
    }

    namespace
    {
        QString extractPureDigits(const QString& input, bool* hasNonDigit = nullptr)
        {
            QString digits;
            digits.reserve(input.size());
            bool invalid = false;
            for (const QChar ch : input) {
                if (ch.isDigit()) {
                    digits.append(ch);
                } else if (!ch.isSpace() && ch != QLatin1Char('-')) {
                    invalid = true;
                }
            }
            if (hasNonDigit) {
                *hasNonDigit = invalid;
            }
            return digits;
        }
    } // namespace

    bool isExpiryFieldKey(const QString& fieldKey)
    {
        return fieldKey == QStringLiteral("Expiration") || fieldKey == QStringLiteral("Expiry Date")
               || fieldKey == QStringLiteral("Renewal Date") || fieldKey == QStringLiteral("Expires");
    }

    QDateTime parseExpiryDate(const QString& text)
    {
        const QString trimmed = text.trimmed();
        if (trimmed.isEmpty()) {
            return {};
        }

        static const QRegularExpression mmYyRx(QStringLiteral("^(\\d{1,2})/(\\d{2}|\\d{4})$"));
        const QRegularExpressionMatch mmYyMatch = mmYyRx.match(trimmed);
        if (mmYyMatch.hasMatch()) {
            const int month = mmYyMatch.captured(1).toInt();
            const QString yearStr = mmYyMatch.captured(2);
            const int year = (yearStr.length() == 2) ? (2000 + yearStr.toInt()) : yearStr.toInt();
            const QDate firstDay(year, month, 1);
            if (!firstDay.isValid()) {
                return {};
            }
            return QDateTime(QDate(year, month, firstDay.daysInMonth()), QTime(23, 59, 59));
        }

        static const QRegularExpression isoRx(QStringLiteral("^(\\d{4})[-/](\\d{1,2})[-/](\\d{1,2})$"));
        const QRegularExpressionMatch isoMatch = isoRx.match(trimmed);
        if (isoMatch.hasMatch()) {
            const int year = isoMatch.captured(1).toInt();
            const int month = isoMatch.captured(2).toInt();
            const int day = isoMatch.captured(3).toInt();
            const QDate date(year, month, day);
            if (!date.isValid()) {
                return {};
            }
            return QDateTime(date, QTime(23, 59, 59));
        }

        return {};
    }

    QString detectCardBrand(const QString& cardNumber)
    {
        bool hasNonDigit = false;
        const QString digits = extractPureDigits(cardNumber, &hasNonDigit);
        if (hasNonDigit || digits.isEmpty()) {
            return {};
        }

        if (digits.startsWith(QLatin1Char('4'))) {
            return QStringLiteral("Visa");
        }
        if (digits.startsWith(QStringLiteral("34")) || digits.startsWith(QStringLiteral("37"))) {
            return QStringLiteral("American Express");
        }

        const int prefix2 = digits.left(2).toInt();
        const int prefix4 = digits.length() >= 4 ? digits.left(4).toInt() : -1;
        if ((digits.length() >= 2 && prefix2 >= 51 && prefix2 <= 55) || (prefix4 >= 2221 && prefix4 <= 2720)) {
            return QStringLiteral("Mastercard");
        }

        const int prefix3 = digits.length() >= 3 ? digits.left(3).toInt() : -1;
        if (digits.startsWith(QStringLiteral("6011")) || digits.startsWith(QStringLiteral("65"))
            || (prefix3 >= 644 && prefix3 <= 649)) {
            return QStringLiteral("Discover");
        }

        if (prefix4 >= 3528 && prefix4 <= 3589) {
            return QStringLiteral("JCB");
        }

        if (digits.startsWith(QStringLiteral("62"))) {
            return QStringLiteral("UnionPay");
        }

        return {};
    }

    QString formatCardNumber(const QString& cardNumber)
    {
        bool hasNonDigit = false;
        const QString digits = extractPureDigits(cardNumber, &hasNonDigit);
        if (hasNonDigit || digits.isEmpty()) {
            return cardNumber.trimmed();
        }

        QString formatted;
        formatted.reserve(digits.size() + digits.size() / 4);
        for (int i = 0; i < digits.size(); ++i) {
            if (i > 0 && (i % 4) == 0) {
                formatted.append(QLatin1Char(' '));
            }
            formatted.append(digits.at(i));
        }
        return formatted;
    }

    QString maskCardNumberLast4(const QString& cardNumber)
    {
        bool hasNonDigit = false;
        const QString digits = extractPureDigits(cardNumber, &hasNonDigit);
        if (hasNonDigit || digits.size() < 4) {
            return QStringLiteral("\u2022\u2022\u2022\u2022\u2022\u2022");
        }
        return QStringLiteral("\u2022\u2022\u2022\u2022 \u2022\u2022\u2022\u2022 \u2022\u2022\u2022\u2022 %1")
            .arg(digits.right(4));
    }
} // namespace EntryTemplates

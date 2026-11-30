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

#include "TestEntryTemplates.h"

#include <QBuffer>
#include <QTest>

#include "core/CustomData.h"
#include "core/Database.h"
#include "core/Entry.h"
#include "core/EntryAttributes.h"
#include "core/EntryTemplates.h"
#include "core/Group.h"
#include "crypto/Crypto.h"
#include "format/KeePass2.h"
#include "format/Kdbx4Reader.h"
#include "format/Kdbx4Writer.h"
#include "keys/CompositeKey.h"
#include "keys/PasswordKey.h"

QTEST_GUILESS_MAIN(TestEntryTemplates)

void TestEntryTemplates::initTestCase()
{
    QVERIFY(Crypto::init());
    QLocale::setDefault(QLocale::c());
}

void TestEntryTemplates::testTemplateDefinitions()
{
    const auto all = EntryTemplates::allTemplates();
    QCOMPARE(all.size(), 11);

    int primaryCount = 0;
    int devCount = 0;
    int personalCount = 0;
    for (const auto& tmpl : all) {
        if (tmpl.id == EntryTemplateId::Standard) {
            continue;
        }
        if (tmpl.category == EntryTemplateCategory::Primary) {
            ++primaryCount;
        } else if (tmpl.category == EntryTemplateCategory::DeveloperIT) {
            ++devCount;
        } else if (tmpl.category == EntryTemplateCategory::Personal) {
            ++personalCount;
        }
    }
    QCOMPARE(primaryCount, 5);
    QCOMPARE(devCount, 3);
    QCOMPARE(personalCount, 2);

    const auto card = EntryTemplates::definition(EntryTemplateId::CreditCard);
    QCOMPARE(card.iconNumber, 66);
    QVERIFY(!card.fields.isEmpty());

    bool hasProtectedCardNumber = false;
    bool hasProtectedCvv = false;
    for (const auto& f : card.fields) {
        if (f.key == QStringLiteral("Card Number") && f.isProtected) {
            hasProtectedCardNumber = true;
        }
        if (f.key == QStringLiteral("CVV") && f.isProtected) {
            hasProtectedCvv = true;
        }
    }
    QVERIFY(hasProtectedCardNumber);
    QVERIFY(hasProtectedCvv);

    const auto bank = EntryTemplates::definition(EntryTemplateId::BankAccount);
    QCOMPARE(bank.iconNumber, 66);
    QVERIFY(!bank.fields.isEmpty());

    const auto note = EntryTemplates::definition(EntryTemplateId::SecureNote);
    QCOMPARE(note.fields.last().isMultiline, true);
    QCOMPARE(note.fields.last().isProtected, true);
}

void TestEntryTemplates::testCustomDataPersistence()
{
    CustomData data;
    QCOMPARE(EntryTemplates::fromCustomData(&data), EntryTemplateId::Standard);

    EntryTemplates::saveToCustomData(&data, EntryTemplateId::CreditCard);
    QVERIFY(data.hasKey(CustomData::EntryTemplate));
    QCOMPARE(EntryTemplates::fromCustomData(&data), EntryTemplateId::CreditCard);

    EntryTemplates::saveToCustomData(&data, EntryTemplateId::Standard);
    QVERIFY(!data.hasKey(CustomData::EntryTemplate));
    QCOMPARE(EntryTemplates::fromCustomData(&data), EntryTemplateId::Standard);
}

void TestEntryTemplates::testDetectFromAttributesAndEntry()
{
    QScopedPointer<Entry> cardEntry(new Entry());
    cardEntry->setUuid(QUuid::createUuid());
    QCOMPARE(EntryTemplates::detectFromEntry(cardEntry.data()), EntryTemplateId::Standard);

    cardEntry->attributes()->set(QStringLiteral("Card Number"), QStringLiteral("4111222233334444"), true);
    QCOMPARE(EntryTemplates::detectFromEntry(cardEntry.data()), EntryTemplateId::CreditCard);

    QScopedPointer<Entry> bankEntry(new Entry());
    bankEntry->setUuid(QUuid::createUuid());
    EntryTemplates::applyTemplateToEntry(bankEntry.data(), EntryTemplateId::BankAccount);
    QCOMPARE(bankEntry->iconNumber(), 66);
    QCOMPARE(EntryTemplates::detectFromEntry(bankEntry.data()), EntryTemplateId::BankAccount);

    EntryAttributes wifiAttrs;
    wifiAttrs.set(QStringLiteral("Network Name (SSID)"), QStringLiteral("HomeNet"));
    QCOMPARE(EntryTemplates::detectFromAttributes(&wifiAttrs), EntryTemplateId::WifiRouter);

    EntryAttributes apiAttrs;
    apiAttrs.set(QStringLiteral("API Key"), QStringLiteral("sk-123"), true);
    QCOMPARE(EntryTemplates::detectFromAttributes(&apiAttrs), EntryTemplateId::ApiCredential);

    EntryAttributes srvAttrs;
    srvAttrs.set(QStringLiteral("Host / IP"), QStringLiteral("10.0.0.5"));
    QCOMPARE(EntryTemplates::detectFromAttributes(&srvAttrs), EntryTemplateId::ServerDatabase);

    EntryAttributes licAttrs;
    licAttrs.set(QStringLiteral("License Key"), QStringLiteral("XXXX-YYYY"), true);
    QCOMPARE(EntryTemplates::detectFromAttributes(&licAttrs), EntryTemplateId::SoftwareLicense);

    EntryAttributes memAttrs;
    memAttrs.set(QStringLiteral("Member ID"), QStringLiteral("9988"), true);
    QCOMPARE(EntryTemplates::detectFromAttributes(&memAttrs), EntryTemplateId::Membership);

    EntryAttributes medAttrs;
    medAttrs.set(QStringLiteral("Policy Number"), QStringLiteral("POL-1"), true);
    QCOMPARE(EntryTemplates::detectFromAttributes(&medAttrs), EntryTemplateId::MedicalRecord);
}

void TestEntryTemplates::testKdbx4RoundTrip()
{
    QScopedPointer<Database> db(new Database());
    db->setFormatVersion(KeePass2::FILE_VERSION_4);
    auto key = QSharedPointer<CompositeKey>::create();
    key->addKey(QSharedPointer<PasswordKey>::create(QStringLiteral("testpass")));
    QVERIFY(db->setKey(key));

    auto* card = new Entry();
    card->setUuid(QUuid::createUuid());
    card->setTitle(QStringLiteral("Visa Platinum"));
    EntryTemplates::applyTemplateToEntry(card, EntryTemplateId::CreditCard);
    card->attributes()->set(QStringLiteral("Card Number"), QStringLiteral("4000123456789010"), true);
    card->attributes()->set(QStringLiteral("CVV"), QStringLiteral("987"), true);
    card->attributes()->set(QStringLiteral("Expiration"), QStringLiteral("12/29"), false);
    card->setGroup(db->rootGroup());

    QBuffer buffer;
    QVERIFY(buffer.open(QIODevice::ReadWrite));
    Kdbx4Writer writer;
    QVERIFY(writer.writeDatabase(&buffer, db.data()));

    buffer.seek(0);
    Kdbx4Reader reader;
    QScopedPointer<Database> reopened(new Database());
    QVERIFY(reader.readDatabase(&buffer, key, reopened.data()));
    QVERIFY(!reader.hasError());

    Entry* reopenedCard = reopened->rootGroup()->findEntryByUuid(card->uuid(), true);
    QVERIFY(reopenedCard);
    QCOMPARE(EntryTemplates::detectFromEntry(reopenedCard), EntryTemplateId::CreditCard);
    QCOMPARE(reopenedCard->attributes()->value(QStringLiteral("Card Number")), QStringLiteral("4000123456789010"));
    QVERIFY(reopenedCard->attributes()->isProtected(QStringLiteral("Card Number")));
    QVERIFY(reopenedCard->attributes()->isProtected(QStringLiteral("CVV")));
}

void TestEntryTemplates::testCardHelpersAndExpiryParsing()
{
    // Card brand detection
    QCOMPARE(EntryTemplates::detectCardBrand(QStringLiteral("4111 1111 1111 1234")), QStringLiteral("Visa"));
    QCOMPARE(EntryTemplates::detectCardBrand(QStringLiteral("5500-0000-0000-0004")), QStringLiteral("Mastercard"));
    QCOMPARE(EntryTemplates::detectCardBrand(QStringLiteral("2221 0000 0000 0009")), QStringLiteral("Mastercard"));
    QCOMPARE(EntryTemplates::detectCardBrand(QStringLiteral("378282246310005")), QStringLiteral("American Express"));
    QCOMPARE(EntryTemplates::detectCardBrand(QStringLiteral("6011000990139424")), QStringLiteral("Discover"));
    QCOMPARE(EntryTemplates::detectCardBrand(QStringLiteral("3530111333300000")), QStringLiteral("JCB"));
    QCOMPARE(EntryTemplates::detectCardBrand(QStringLiteral("{REF:P@I:1234}")), QString());

    // Formatting and masking
    QCOMPARE(EntryTemplates::formatCardNumber(QStringLiteral("4111-2222-3333-4444")),
             QStringLiteral("4111 2222 3333 4444"));
    QCOMPARE(EntryTemplates::maskCardNumberLast4(QStringLiteral("4111222233334444")),
             QStringLiteral("\u2022\u2022\u2022\u2022 \u2022\u2022\u2022\u2022 \u2022\u2022\u2022\u2022 4444"));
    QCOMPARE(EntryTemplates::maskCardNumberLast4(QStringLiteral("123")),
             QStringLiteral("\u2022\u2022\u2022\u2022\u2022\u2022"));

    // Expiry key identification and date parsing
    QVERIFY(EntryTemplates::isExpiryFieldKey(QStringLiteral("Expiration")));
    QVERIFY(EntryTemplates::isExpiryFieldKey(QStringLiteral("Expiry Date")));
    QVERIFY(EntryTemplates::isExpiryFieldKey(QStringLiteral("Renewal Date")));
    QVERIFY(EntryTemplates::isExpiryFieldKey(QStringLiteral("Expires")));
    QVERIFY(!EntryTemplates::isExpiryFieldKey(QStringLiteral("Card Number")));

    const QDateTime mmYy = EntryTemplates::parseExpiryDate(QStringLiteral("12/29"));
    QVERIFY(mmYy.isValid());
    QCOMPARE(mmYy.date(), QDate(2029, 12, 31));
    QCOMPARE(mmYy.time(), QTime(23, 59, 59));

    const QDateTime leapFeb = EntryTemplates::parseExpiryDate(QStringLiteral("02/2028"));
    QVERIFY(leapFeb.isValid());
    QCOMPARE(leapFeb.date(), QDate(2028, 2, 29));

    const QDateTime iso = EntryTemplates::parseExpiryDate(QStringLiteral("2027-06-15"));
    QVERIFY(iso.isValid());
    QCOMPARE(iso.date(), QDate(2027, 6, 15));

    QVERIFY(!EntryTemplates::parseExpiryDate(QStringLiteral("13/29")).isValid());
    QVERIFY(!EntryTemplates::parseExpiryDate(QStringLiteral("invalid")).isValid());
}

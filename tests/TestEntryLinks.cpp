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

#include "TestEntryLinks.h"

#include <QBuffer>
#include <QTest>

#include "core/CustomData.h"
#include "core/Database.h"
#include "core/Entry.h"
#include "core/EntryLinks.h"
#include "core/Group.h"
#include "core/Metadata.h"
#include "crypto/Crypto.h"
#include "format/KeePass2.h"
#include "format/Kdbx4Reader.h"
#include "format/Kdbx4Writer.h"
#include "keys/CompositeKey.h"
#include "keys/PasswordKey.h"

QTEST_GUILESS_MAIN(TestEntryLinks)

void TestEntryLinks::initTestCase()
{
    QVERIFY(Crypto::init());
    QLocale::setDefault(QLocale::c());
}

void TestEntryLinks::testSerializeDeserialize()
{
    const QUuid uuid = QUuid::createUuid();
    QList<EntryLink> links;

    EntryLink entryLink;
    entryLink.type = EntryLink::Type::Entry;
    entryLink.targetUuid = uuid;
    entryLink.label = QStringLiteral("Main Gmail");
    entryLink.relation = QStringLiteral("بريد استرجاع");
    links.append(entryLink);

    EntryLink textLink;
    textLink.type = EntryLink::Type::Text;
    textLink.label = QStringLiteral("حساب بنكي");
    textLink.relation = QStringLiteral("تسجيل دخول");
    links.append(textLink);

    const QString json = EntryLinks::serialize(links);
    QVERIFY(!json.isEmpty());

    const QList<EntryLink> parsed = EntryLinks::deserialize(json);
    QCOMPARE(parsed.size(), 2);
    QCOMPARE(parsed.at(0), entryLink);
    QCOMPARE(parsed.at(1), textLink);

    // Malformed / empty inputs return empty safely
    QVERIFY(EntryLinks::deserialize(QString()).isEmpty());
    QVERIFY(EntryLinks::deserialize(QStringLiteral("{not-an-array}")).isEmpty());
    QVERIFY(EntryLinks::deserialize(QStringLiteral("[{\"type\":\"unknown\"}]")).isEmpty());
}

void TestEntryLinks::testCustomDataPersistence()
{
    CustomData data;
    QVERIFY(EntryLinks::fromCustomData(&data).isEmpty());

    EntryLink link;
    link.type = EntryLink::Type::Text;
    link.label = QStringLiteral("X / Twitter");
    link.relation = QStringLiteral("Social");

    EntryLinks::saveToCustomData(&data, {link});
    QVERIFY(data.hasKey(CustomData::EntryLinks));
    QCOMPARE(EntryLinks::fromCustomData(&data).size(), 1);
    QCOMPARE(EntryLinks::fromCustomData(&data).first().label, QStringLiteral("X / Twitter"));

    // Saving empty list removes key cleanly
    EntryLinks::saveToCustomData(&data, {});
    QVERIFY(!data.hasKey(CustomData::EntryLinks));
    QVERIFY(EntryLinks::fromCustomData(&data).isEmpty());
}

void TestEntryLinks::testBidirectionalAndMissingResolution()
{
    QScopedPointer<Database> db(new Database());
    auto* emailEntry = new Entry();
    emailEntry->setUuid(QUuid::createUuid());
    emailEntry->setTitle(QStringLiteral("Personal Gmail"));
    emailEntry->setUsername(QStringLiteral("user@example.com"));
    emailEntry->setGroup(db->rootGroup());

    auto* bankEntry = new Entry();
    bankEntry->setUuid(QUuid::createUuid());
    bankEntry->setTitle(QStringLiteral("Bank Portal"));
    bankEntry->setUsername(QStringLiteral("client123"));
    bankEntry->setGroup(db->rootGroup());

    // Bank links outgoing to Personal Gmail
    EntryLink toEmail;
    toEmail.type = EntryLink::Type::Entry;
    toEmail.targetUuid = emailEntry->uuid();
    toEmail.label = QStringLiteral("Old Gmail Name");
    toEmail.relation = QStringLiteral("Login email");

    // Bank also links to a missing entry and a text service
    EntryLink toMissing;
    toMissing.type = EntryLink::Type::Entry;
    toMissing.targetUuid = QUuid::createUuid();
    toMissing.label = QStringLiteral("Deleted Recovery");
    toMissing.relation = QStringLiteral("Recovery");

    EntryLink toPhone;
    toPhone.type = EntryLink::Type::Text;
    toPhone.label = QStringLiteral("+213555000000");
    toPhone.relation = QStringLiteral("2FA SMS");

    EntryLinks::saveToCustomData(bankEntry->customData(), {toEmail, toMissing, toPhone});

    const QList<ResolvedEntryLink> bankOutgoing = EntryLinks::outgoingLinks(bankEntry);
    QCOMPARE(bankOutgoing.size(), 3);
    QCOMPARE(bankOutgoing.at(0).direction, ResolvedEntryLink::Direction::Outgoing);
    QCOMPARE(bankOutgoing.at(0).entry.data(), emailEntry);
    QCOMPARE(bankOutgoing.at(0).title, QStringLiteral("Personal Gmail"));
    QCOMPARE(bankOutgoing.at(0).detail, QStringLiteral("user@example.com"));
    QCOMPARE(bankOutgoing.at(0).relation, QStringLiteral("Login email"));
    QVERIFY(!bankOutgoing.at(0).isMissing);

    QVERIFY(bankOutgoing.at(1).isMissing);
    QCOMPARE(bankOutgoing.at(1).title, QStringLiteral("Deleted Recovery"));

    QCOMPARE(bankOutgoing.at(2).type, EntryLink::Type::Text);
    QCOMPARE(bankOutgoing.at(2).title, QStringLiteral("+213555000000"));
    QCOMPARE(bankOutgoing.at(2).relation, QStringLiteral("2FA SMS"));

    // Personal Gmail automatically sees Bank Portal as an incoming link
    const QList<ResolvedEntryLink> gmailAll = EntryLinks::allLinks(emailEntry);
    QCOMPARE(gmailAll.size(), 1);
    QCOMPARE(gmailAll.at(0).direction, ResolvedEntryLink::Direction::Incoming);
    QCOMPARE(gmailAll.at(0).entry.data(), bankEntry);
    QCOMPARE(gmailAll.at(0).title, QStringLiteral("Bank Portal"));
    QCOMPARE(gmailAll.at(0).detail, QStringLiteral("client123"));
    QCOMPARE(gmailAll.at(0).relation, QStringLiteral("Login email"));
}

void TestEntryLinks::testRecycledAndSuggestions()
{
    QScopedPointer<Database> db(new Database());
    db->metadata()->setRecycleBinEnabled(true);

    auto* recycleBin = new Group();
    recycleBin->setUuid(QUuid::createUuid());
    recycleBin->setName(QStringLiteral("Recycle Bin"));
    recycleBin->setParent(db->rootGroup());
    db->metadata()->setRecycleBin(recycleBin);

    auto* mainEntry = new Entry();
    mainEntry->setUuid(QUuid::createUuid());
    mainEntry->setTitle(QStringLiteral("Main Email"));
    mainEntry->setGroup(db->rootGroup());

    auto* oldEntry = new Entry();
    oldEntry->setUuid(QUuid::createUuid());
    oldEntry->setTitle(QStringLiteral("Old Account"));
    oldEntry->setGroup(recycleBin);

    EntryLink link1{EntryLink::Type::Entry, oldEntry->uuid(), QString(), QStringLiteral("Archived")};
    EntryLink link2{EntryLink::Type::Text, QUuid(), QStringLiteral("Instagram"), QStringLiteral("Social")};
    EntryLink link3{EntryLink::Type::Text, QUuid(), QStringLiteral("Facebook"), QStringLiteral("social")};
    EntryLinks::saveToCustomData(mainEntry->customData(), {link1, link2, link3});

    const QList<ResolvedEntryLink> outgoing = EntryLinks::outgoingLinks(mainEntry);
    QCOMPARE(outgoing.size(), 3);
    QVERIFY(outgoing.at(0).isRecycled);
    QCOMPARE(outgoing.at(0).entry.data(), oldEntry);

    const QStringList suggestions = EntryLinks::relationSuggestions(db.data());
    QCOMPARE(suggestions.size(), 3);
    QVERIFY(suggestions.contains(QStringLiteral("Archived")));
    QVERIFY(suggestions.contains(QStringLiteral("Social")));
}

void TestEntryLinks::testUsernameReferenceAndSummary()
{
    QScopedPointer<Database> db(new Database());

    auto* gmail = new Entry();
    gmail->setUuid(QUuid::createUuid());
    gmail->setTitle(QStringLiteral("Primary Gmail"));
    gmail->setUsername(QStringLiteral("my.mail@example.com"));
    gmail->setGroup(db->rootGroup());

    auto* social = new Entry();
    social->setUuid(QUuid::createUuid());
    social->setTitle(QStringLiteral("Social App"));
    social->setUsername(EntryLinks::usernameReference(gmail));
    social->setGroup(db->rootGroup());

    auto* unlinked = new Entry();
    unlinked->setUuid(QUuid::createUuid());
    unlinked->setTitle(QStringLiteral("Standalone Note"));
    unlinked->setGroup(db->rootGroup());

    QCOMPARE(social->resolveMultiplePlaceholders(social->username()), QStringLiteral("my.mail@example.com"));

    EntryLink link1{EntryLink::Type::Entry, gmail->uuid(), QString(), QStringLiteral("Login")};
    EntryLinks::saveToCustomData(social->customData(), {link1});

    EntryLink link2{EntryLink::Type::Text, QUuid(), QStringLiteral("Bank SMS"), QStringLiteral("2FA")};
    EntryLinks::saveToCustomData(gmail->customData(), {link2});

    const QList<EntryLinkSummary> summary = EntryLinks::databaseSummary(db.data());
    QCOMPARE(summary.size(), 3);

    int checked = 0;
    for (const auto& item : summary) {
        if (item.entry == gmail) {
            QCOMPARE(item.outgoingCount, 1);
            QCOMPARE(item.incomingCount, 1);
            QCOMPARE(item.totalCount, 2);
            QVERIFY(item.roles.contains(QStringLiteral("2FA")));
            QVERIFY(item.roles.contains(QStringLiteral("Login")));
            ++checked;
        } else if (item.entry == social) {
            QCOMPARE(item.outgoingCount, 1);
            QCOMPARE(item.incomingCount, 0);
            QCOMPARE(item.totalCount, 1);
            QCOMPARE(item.username, QStringLiteral("my.mail@example.com"));
            ++checked;
        } else if (item.entry == unlinked) {
            QCOMPARE(item.totalCount, 0);
            ++checked;
        }
    }
    QCOMPARE(checked, 3);
}

void TestEntryLinks::testKdbx4RoundTrip()
{
    QScopedPointer<Database> db(new Database());
    db->setFormatVersion(KeePass2::FILE_VERSION_4);
    auto key = QSharedPointer<CompositeKey>::create();
    key->addKey(QSharedPointer<PasswordKey>::create(QStringLiteral("testpass")));
    QVERIFY(db->setKey(key));

    auto* email = new Entry();
    email->setUuid(QUuid::createUuid());
    email->setTitle(QStringLiteral("Email"));
    email->setUsername(QStringLiteral("me@example.com"));
    email->setGroup(db->rootGroup());

    auto* fb = new Entry();
    fb->setUuid(QUuid::createUuid());
    fb->setTitle(QStringLiteral("Facebook"));
    fb->setGroup(db->rootGroup());

    EntryLink link{EntryLink::Type::Entry, email->uuid(), QStringLiteral("Email"), QStringLiteral("تسجيل دخول")};
    EntryLinks::saveToCustomData(fb->customData(), {link});

    QBuffer buffer;
    QVERIFY(buffer.open(QIODevice::ReadWrite));
    Kdbx4Writer writer;
    QVERIFY(writer.writeDatabase(&buffer, db.data()));

    buffer.seek(0);
    Kdbx4Reader reader;
    QScopedPointer<Database> reopened(new Database());
    QVERIFY(reader.readDatabase(&buffer, key, reopened.data()));
    QVERIFY(!reader.hasError());

    Entry* reopenedEmail = reopened->rootGroup()->findEntryByUuid(email->uuid(), true);
    QVERIFY(reopenedEmail);
    const QList<ResolvedEntryLink> incoming = EntryLinks::incomingLinks(reopenedEmail);
    QCOMPARE(incoming.size(), 1);
    QCOMPARE(incoming.first().entryUuid, fb->uuid());
    QCOMPARE(incoming.first().relation, QStringLiteral("تسجيل دخول"));
}

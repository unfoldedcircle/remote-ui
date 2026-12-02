// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QtTest>

#include "ui/groupOpenMode.h"

/**
 * Which groups open as a page of their own (openspec/changes/casa-home-screen, D2). The store holds
 * the ids of the groups that do, so the default - opening in the list - stores nothing.
 */
class testGroupOpenMode : public QObject {
    Q_OBJECT

 private slots:
    void aGroupWithNothingStored_opensInTheList();
    void settingTheMode_addsAndRemoves();
    void settingTheSameModeTwice_changesNothing();
    void anEmptyId_isIgnored();
    void pruning_dropsGroupsTheCoreNoLongerHas();
    void pruning_keepsTheOrderAndDropsDuplicates();
};

using uc::ui::groupOpenMode::opensAsPage;
using uc::ui::groupOpenMode::pruned;
using uc::ui::groupOpenMode::withMode;

void testGroupOpenMode::aGroupWithNothingStored_opensInTheList() {
    QVERIFY(!opensAsPage(QStringList(), QStringLiteral("living-room")));
    QVERIFY(!opensAsPage({QStringLiteral("kitchen")}, QStringLiteral("living-room")));
    QVERIFY(opensAsPage({QStringLiteral("kitchen")}, QStringLiteral("kitchen")));
}

void testGroupOpenMode::settingTheMode_addsAndRemoves() {
    QStringList stored;

    stored = withMode(stored, QStringLiteral("living-room"), true);
    QCOMPARE(stored, QStringList{QStringLiteral("living-room")});
    QVERIFY(opensAsPage(stored, QStringLiteral("living-room")));

    stored = withMode(stored, QStringLiteral("living-room"), false);
    QVERIFY(stored.isEmpty());
    QVERIFY(!opensAsPage(stored, QStringLiteral("living-room")));
}

void testGroupOpenMode::settingTheSameModeTwice_changesNothing() {
    QStringList stored = withMode(QStringList(), QStringLiteral("kitchen"), true);
    QCOMPARE(withMode(stored, QStringLiteral("kitchen"), true), stored);

    // and turning it off twice leaves it off rather than removing something else
    stored = withMode(stored, QStringLiteral("kitchen"), false);
    QCOMPARE(withMode(stored, QStringLiteral("kitchen"), false), QStringList());
}

void testGroupOpenMode::anEmptyId_isIgnored() {
    const QStringList stored{QStringLiteral("kitchen")};

    QCOMPARE(withMode(stored, QString(), true), stored);
    QVERIFY(!opensAsPage(stored, QString()));
}

void testGroupOpenMode::pruning_dropsGroupsTheCoreNoLongerHas() {
    const QStringList stored{QStringLiteral("kitchen"), QStringLiteral("gone")};

    // a deleted group must not leave its preference behind for a later group given the same id
    QCOMPARE(pruned(stored, {QStringLiteral("kitchen"), QStringLiteral("study")}),
             QStringList{QStringLiteral("kitchen")});
    QVERIFY(pruned(stored, QStringList()).isEmpty());
}

void testGroupOpenMode::pruning_keepsTheOrderAndDropsDuplicates() {
    const QStringList stored{QStringLiteral("b"), QStringLiteral("a"), QStringLiteral("b")};
    const QStringList known{QStringLiteral("a"), QStringLiteral("b")};

    QCOMPARE(pruned(stored, known), (QStringList{QStringLiteral("b"), QStringLiteral("a")}));
}

QTEST_GUILESS_MAIN(testGroupOpenMode)

#include "test_group_open_mode.moc"

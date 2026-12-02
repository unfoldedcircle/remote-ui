// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QtTest>

#include "ui/homeScreen.h"

/**
 * The two numbers of the home screen that are arithmetic: the height of a page header and the text of the large clock
 * (openspec/changes/casa-home-screen, D4, D5 and Q-1).
 */
class testHomeScreen : public QObject {
    Q_OBJECT

 private slots:
    void headerHeight_withoutAnActivityBar_isThePlainHeader_data();
    void headerHeight_withoutAnActivityBar_isThePlainHeader();

    void headerHeight_withAnActivityBar_growsForAMediaImage();
    void headerHeight_onTheHomePage_neverGrowsForAMediaImage();

    void largeClockText_isEmptyWhileTheTimeIsUnknown();
    void largeClockText_countsTheHour_data();
    void largeClockText_countsTheHour();
    void largeClockText_neverSpellsTheMeridiem_data();
    void largeClockText_neverSpellsTheMeridiem();
};

using uc::ui::homeScreen::headerHeight;
using uc::ui::homeScreen::largeClockText;
using uc::ui::homeScreen::HEADER_PLAIN;
using uc::ui::homeScreen::HEADER_WITH_ACTIVITY;
using uc::ui::homeScreen::HEADER_WITH_MEDIA_IMAGE;

void testHomeScreen::headerHeight_withoutAnActivityBar_isThePlainHeader_data() {
    QTest::addColumn<bool>("hasMediaImage");
    QTest::addColumn<bool>("isHomePage");

    QTest::newRow("ordinary page") << false << false;
    QTest::newRow("ordinary page, media image") << true << false;
    QTest::newRow("home page") << false << true;
    QTest::newRow("home page, media image") << true << true;
}

void testHomeScreen::headerHeight_withoutAnActivityBar_isThePlainHeader() {
    QFETCH(bool, hasMediaImage);
    QFETCH(bool, isHomePage);

    // no activity bar: nothing else can make the header grow, not even a media image left over from a player that
    // has gone from the bar
    QCOMPARE(headerHeight(false, hasMediaImage, isHomePage), HEADER_PLAIN);
}

void testHomeScreen::headerHeight_withAnActivityBar_growsForAMediaImage() {
    QCOMPARE(headerHeight(true, false, false), HEADER_WITH_ACTIVITY);
    QCOMPARE(headerHeight(true, true, false), HEADER_WITH_MEDIA_IMAGE);
}

void testHomeScreen::headerHeight_onTheHomePage_neverGrowsForAMediaImage() {
    // the clock has taken that height, so the card keeps its compact form instead (D5)
    QCOMPARE(headerHeight(true, false, true), HEADER_WITH_ACTIVITY);
    QCOMPARE(headerHeight(true, true, true), HEADER_WITH_ACTIVITY);
}

void testHomeScreen::largeClockText_isEmptyWhileTheTimeIsUnknown() {
    // the UI draws before it knows the time (ADR 0015): the header shows the picture alone, not a placeholder
    QCOMPARE(largeClockText(QTime(), true), QString());
    QCOMPARE(largeClockText(QTime(), false), QString());
}

void testHomeScreen::largeClockText_countsTheHour_data() {
    QTest::addColumn<QTime>("time");
    QTest::addColumn<bool>("clock24h");
    QTest::addColumn<QString>("expected");

    QTest::newRow("24h, evening") << QTime(21, 4) << true << "21:04";
    QTest::newRow("24h, midnight") << QTime(0, 0) << true << "00:00";
    QTest::newRow("24h, one minute to midnight") << QTime(23, 59) << true << "23:59";
    QTest::newRow("24h, morning keeps its leading zero") << QTime(9, 15) << true << "09:15";

    QTest::newRow("12h, evening counts from twelve") << QTime(21, 4) << false << "9:04";
    QTest::newRow("12h, midnight is twelve") << QTime(0, 0) << false << "12:00";
    QTest::newRow("12h, noon is twelve") << QTime(12, 0) << false << "12:00";
    QTest::newRow("12h, morning has no leading zero") << QTime(9, 15) << false << "9:15";
    QTest::newRow("12h, one minute to midnight") << QTime(23, 59) << false << "11:59";
    QTest::newRow("12h, one past midnight") << QTime(0, 1) << false << "12:01";
}

void testHomeScreen::largeClockText_countsTheHour() {
    QFETCH(QTime, time);
    QFETCH(bool, clock24h);
    QFETCH(QString, expected);

    QCOMPARE(largeClockText(time, clock24h), expected);
}

void testHomeScreen::largeClockText_neverSpellsTheMeridiem_data() {
    QTest::addColumn<QTime>("time");

    QTest::newRow("midnight") << QTime(0, 0);
    QTest::newRow("morning") << QTime(9, 15);
    QTest::newRow("noon") << QTime(12, 0);
    QTest::newRow("evening") << QTime(21, 4);
}

void testHomeScreen::largeClockText_neverSpellsTheMeridiem() {
    QFETCH(QTime, time);

    // a clock that spells it cannot be larger than about 95 px inside the gutter, so the meridiem stays with the
    // status bar's clock (docs/design-system.md section 4)
    for (const bool clock24h : {true, false}) {
        const QString text = largeClockText(time, clock24h);
        QVERIFY2(!text.contains("m", Qt::CaseInsensitive), qPrintable(text));
        QCOMPARE(text.count(':'), 1);
        QCOMPARE(text.length(), clock24h ? 5 : (time.hour() % 12 == 0 || time.hour() % 12 > 9 ? 5 : 4));
    }
}

QTEST_GUILESS_MAIN(testHomeScreen)

#include "test_home_screen.moc"

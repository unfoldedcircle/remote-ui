// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QtTest>

#include "ui/entity/commandRetryPolicy.h"

using uc::ui::isRequestRejected;
using uc::ui::kEntityPageRetries;
using uc::ui::mayResendAfterWakeup;
using uc::ui::mayRetryEntityPage;

// The resume window after a wakeup sends a failed entity command again every 500 ms. These tests cover which
// command and which failure code is allowed into that repetition, see src/ui/entity/commandRetryPolicy.cpp.
class testCommandRetryPolicy : public QObject {
    Q_OBJECT

 private slots:
    void rejected_isNotResent();
    void rejected_isNotResent_data();
    void transient_isResent();
    void transient_isResent_data();
    void heldPress_isNotResentOnAnyCode();
    void entityPage_timeoutIsRetriedAFewTimes();
    void entityPage_rejectedIsNotRetried();
};

// A core that was just started answers a page of the bulk entity load after the request timeout (408): the page is
// requested again a few times, or the entities of the remaining pages would never be loaded.
void testCommandRetryPolicy::entityPage_timeoutIsRetriedAFewTimes() {
    for (int retries = 0; retries < kEntityPageRetries; retries++) {
        QVERIFY(mayRetryEntityPage(408, retries));
        QVERIFY(mayRetryEntityPage(503, retries));
    }
    QVERIFY(!mayRetryEntityPage(408, kEntityPageRetries));
}

void testCommandRetryPolicy::entityPage_rejectedIsNotRetried() {
    QVERIFY(!mayRetryEntityPage(400, 0));
    QVERIFY(!mayRetryEntityPage(403, 0));
}

void testCommandRetryPolicy::rejected_isNotResent_data() {
    QTest::addColumn<int>("code");

    QTest::newRow("400 bad request") << 400;
    QTest::newRow("401 unauthorized") << 401;
    QTest::newRow("403 forbidden") << 403;
    QTest::newRow("422 unprocessable entity") << 422;
    QTest::newRow("501 not implemented") << 501;
}

void testCommandRetryPolicy::rejected_isNotResent() {
    QFETCH(int, code);

    QVERIFY(isRequestRejected(code));
    QVERIFY(!mayResendAfterWakeup(false, code));
}

void testCommandRetryPolicy::transient_isResent_data() {
    QTest::addColumn<int>("code");

    QTest::newRow("404 entity not registered yet") << 404;
    QTest::newRow("408 request timed out") << 408;
    QTest::newRow("409 conflict") << 409;
    QTest::newRow("500 internal server error") << 500;
    QTest::newRow("503 not connected") << 503;
}

void testCommandRetryPolicy::transient_isResent() {
    QFETCH(int, code);

    QVERIFY(!isRequestRejected(code));
    QVERIFY(mayResendAfterWakeup(false, code));
}

void testCommandRetryPolicy::heldPress_isNotResentOnAnyCode() {
    QVERIFY(!mayResendAfterWakeup(true, 503));
    QVERIFY(!mayResendAfterWakeup(true, 404));
    QVERIFY(!mayResendAfterWakeup(true, 400));
}

QTEST_GUILESS_MAIN(testCommandRetryPolicy)

#include "test_command_retry_policy.moc"

// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QTemporaryFile>
#include <QtTest>

#include "config/ipSettings.h"
#include "core/core.h"
#include "test/common/fakeCore.h"
#include "ui/notification.h"

using uc::IpSettings;
using uc::core::Api;

// a remote on DHCP that keeps a static configuration and a manual DNS server
static const char* kDhcpWithStatic = R"({"band": "auto", "bands": ["b"], "ipv4_types": ["DHCP", "STATIC"],
    "ipv4_type": "DHCP", "ipv4": {"address": "192.168.2.34", "netmask": "255.255.255.0", "gateway": "192.168.2.1"},
    "ipv4_apply": {"state": "APPLIED"}, "ipv6_types": ["AUTO", "OFF"], "ipv6_type": "AUTO",
    "dns_servers": ["192.168.2.1"]})";

// a remote on DHCP with everything automatic
static const char* kDhcp = R"({"band": "auto", "bands": ["b"], "ipv4_types": ["DHCP", "STATIC"], "ipv4_type": "DHCP",
    "ipv4_apply": {"state": "APPLIED"}, "ipv6_types": ["AUTO", "OFF"], "ipv6_type": "AUTO"})";

// a remote with a static address
static const char* kStatic = R"({"band": "auto", "bands": ["b"], "ipv4_types": ["DHCP", "STATIC"],
    "ipv4_type": "STATIC", "ipv4": {"address": "192.168.2.34", "netmask": "255.255.255.0", "gateway": "192.168.2.1"},
    "ipv4_apply": {"state": "APPLIED"}, "ipv6_types": ["AUTO", "OFF"], "ipv6_type": "AUTO",
    "dns_servers": ["192.168.2.1", "9.9.9.9"]})";

static QString configEvent(const QString& wifi) {
    return QStringLiteral(R"({"kind": "event", "msg": "configuration_change",
        "msg_data": {"new_state": {"network": {"wifi_enabled": true, "wifi": %1}}}})")
        .arg(wifi);
}

static QString networkCfg(const QString& wifi) {
    return QStringLiteral(R"({"wifi_enabled": true, "wifi": %1})").arg(wifi);
}

// the same configuration with another ipv4_apply
static QString withApply(const char* wifi, const QString& apply) {
    return QString::fromUtf8(wifi).replace(QStringLiteral(R"("ipv4_apply": {"state": "APPLIED"})"),
                                           QStringLiteral(R"("ipv4_apply": %1)").arg(apply));
}

/**
 * The IP settings singleton connected to a FakeCore, with the stored configuration of a configuration_change event.
 */
struct Fixture {
    uc::ui::Notification notification;
    FakeCore             core;
    Api                  api{core.url()};
    IpSettings           settings{&api};
    QStringList          notifications;
    QList<int>           savedPages;
    int                  outcomes = 0;

    Fixture() {
        QObject::connect(&notification, &uc::ui::Notification::notificationCreated, &notification,
                         [this](const QString& message, bool) { notifications.append(message); });
        QObject::connect(&settings, &IpSettings::saved, &settings, [this](int page) { savedPages.append(page); });
        QObject::connect(&settings, &IpSettings::outcomeReported, &settings, [this] { outcomes++; });
    }

    bool connect(const char* wifi) {
        QSignalSpy connected(&api, &Api::connected);
        if (!connected.wait()) {
            return false;
        }
        return store(QString::fromUtf8(wifi));
    }

    // the core reports a stored configuration
    bool store(const QString& wifi) {
        QSignalSpy changed(&api, &Api::cfgNetworkChanged);
        core.send(configEvent(wifi));
        return changed.wait();
    }

    // the request of the last set_network_cfg, its id and wifi object
    int         lastId() const { return core.requests.isEmpty() ? -1 : core.requests.last().value("id").toInt(); }
    QVariantMap lastWifi() const {
        return core.requests.isEmpty() ? QVariantMap()
                                       : core.requests.last().value("msg_data").toMap().value("wifi").toMap();
    }

    // Save and wait for the request at the core
    bool saveAndWait(int page) {
        const int before = core.requests.size();
        if (!settings.save(page)) {
            return false;
        }
        return QTest::qWaitFor([&] { return core.requests.size() > before; });
    }

    void fillStaticForm() {
        settings.setMode("STATIC");
        settings.setValue("address", "192.168.2.50");
        settings.setValue("netmask", "255.255.255.0");
        settings.setValue("gateway", "192.168.2.1");
        settings.setValue("formDns.0", "192.168.2.1");
    }
};

/**
 * The form state of the IP settings (openspec network-ip-settings, design D3 to D9): what Save sends, how the answer
 * and the outcome of a change are followed, refusals, and the stored configuration of the core.
 */
class testIpSettings : public QObject {
    Q_OBJECT

 private slots:
    void initTestCase();

    void stored_dhcpWithStaticConfiguration();
    void stored_missingFieldsAreKept();
    void stored_unknownMode();
    void stored_followsChangeElsewhere_whenNotEdited();
    void stored_keepsEditedPage();

    void request_nothingChanged();
    void request_modeOnly();
    void request_staticValues();
    void request_backToDhcp();
    void request_dnsServerOfTheForm();
    void request_dnsPage();
    void request_timeServers();
    void request_searchDomain();
    void request_ipv6();
    void request_ipv6NotSwitchable();

    void reconnectConfirmation();

    void validation_errorShownAfterLeaving();
    void validation_networkAddressMessage();
    void validation_gatewayOutsideSubnet();
    void validation_duplicateDnsServer();
    void validation_hostName();
    void validation_requiredFields();
    void validation_saveChecksEveryField();

    void lists_limits();
    void lists_longerStoredList();
    void lists_removeMovesErrors();

    void useCurrentValues();
    void quickPicks();

    void answer200_showsStoredValues();
    void answer202_outcomeFromEvent();
    void answer202_partialEventIsNoOutcome();
    void answer202_lostEvent_readsConfiguration();
    void answer202_lostEvent_stillPending();
    void failed_reasons_data();
    void failed_reasons();
    void failed_edit();
    void failed_applyAnyway();
    void addressInUse();
    void busy();
    void validationError_atTheField();
    void validationError_entryAfterAnEmptyOne();
    void validationError_unknownField();
    void otherRefusal_keepsTheForm();
    void timeOut_keepsTheForm();
    void changeStartedElsewhere_blocks();
    void saveWhileSaving_isRefused();

 private:
    QTemporaryFile m_token;
};

void testIpSettings::initTestCase() {
    QVERIFY(m_token.open());
    m_token.write("test-token");
    m_token.flush();
    qputenv("UC_TOKEN_PATH", QFile::encodeName(m_token.fileName()));
}

void testIpSettings::stored_dhcpWithStaticConfiguration() {
    Fixture f;
    QVERIFY(f.connect(kDhcpWithStatic));

    QCOMPARE(f.settings.getStoredMode(), QStringLiteral("DHCP"));
    QVERIFY(f.settings.getStaticAvailable());
    QCOMPARE(f.settings.getSavedStaticAddress(), QStringLiteral("192.168.2.34"));
    QCOMPARE(f.settings.getStoredDnsServers(), QStringList({"192.168.2.1"}));
    QVERIFY(f.settings.getIpv6Switchable());
    // the form shows the stored values
    QCOMPARE(f.settings.getMode(), QStringLiteral("DHCP"));
    QCOMPARE(f.settings.getAddress(), QStringLiteral("192.168.2.34"));

    QVERIFY(f.store(QString::fromUtf8(kStatic)));
    QCOMPARE(f.settings.getSavedStaticAddress(), QString());
}

// the first configuration_change of a change carries no ipv4_apply and no capability lists (design D4)
void testIpSettings::stored_missingFieldsAreKept() {
    Fixture f;
    QVERIFY(f.connect(withApply(kDhcp, R"({"state": "FAILED", "error": "OS_ERROR"})").toUtf8().constData()));

    QVERIFY(f.store(R"({"band": "auto", "bands": [], "ipv4_type": "DHCP", "ipv6_type": "AUTO",
        "dns_servers": ["9.9.9.9"]})"));

    QVERIFY(f.settings.getStaticAvailable());
    QVERIFY(f.settings.getIpv6Switchable());
    QVERIFY(!f.settings.getBlocked());
    QCOMPARE(f.settings.getStoredDnsServers(), QStringList({"9.9.9.9"}));

    // a missing list is automatic, not kept
    QVERIFY(f.store(QString::fromUtf8(kDhcp)));
    QCOMPARE(f.settings.getStoredDnsServers(), QStringList());
}

// an unknown mode is shown by its name, and nothing is sent for it (ADR 0018)
void testIpSettings::stored_unknownMode() {
    Fixture f;
    QVERIFY(f.connect(QString::fromUtf8(kDhcp)
                          .replace(R"("ipv4_type": "DHCP")", R"("ipv4_type": "LINK_LOCAL")")
                          .toUtf8()
                          .constData()));

    QCOMPARE(f.settings.getStoredMode(), QStringLiteral("LINK_LOCAL"));
    QCOMPARE(f.settings.getMode(), QStringLiteral("LINK_LOCAL"));
    QVERIFY(f.settings.request(IpSettings::Main).isEmpty());
}

void testIpSettings::stored_followsChangeElsewhere_whenNotEdited() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));

    QVERIFY(f.store(QString::fromUtf8(kStatic)));
    QCOMPARE(f.settings.getMode(), QStringLiteral("STATIC"));
    QCOMPARE(f.settings.getFormDns(), QStringList({"192.168.2.1", "9.9.9.9"}));
    QCOMPARE(f.settings.getDnsList(), QStringList({"192.168.2.1", "9.9.9.9"}));
}

void testIpSettings::stored_keepsEditedPage() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));

    f.settings.addEntry("ntp");
    f.settings.setValue("ntp.0", "ntp.example.lan");
    QVERIFY(f.store(QString::fromUtf8(kStatic)));

    QCOMPARE(f.settings.getNtpServers(), QStringList({"ntp.example.lan"}));
    QCOMPARE(f.settings.getMode(), QStringLiteral("STATIC"));
}

void testIpSettings::request_nothingChanged() {
    Fixture f;
    QVERIFY(f.connect(kStatic));

    QVERIFY(f.settings.request(IpSettings::Main).isEmpty());
    QVERIFY(f.settings.request(IpSettings::Dns).isEmpty());
    QVERIFY(f.settings.request(IpSettings::Advanced).isEmpty());
    QVERIFY(!f.settings.getMainSavable());
    QVERIFY(!f.settings.save(IpSettings::Main));
}

// switching to a mode whose values are stored sends only ipv4_type
void testIpSettings::request_modeOnly() {
    Fixture f;
    QVERIFY(f.connect(kDhcpWithStatic));

    f.settings.setMode("STATIC");
    QCOMPARE(f.settings.request(IpSettings::Main), QVariantMap({{"ipv4_type", "STATIC"}}));
    QVERIFY(f.settings.getMainSavable());
}

void testIpSettings::request_staticValues() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));

    f.fillStaticForm();
    f.settings.addEntry("formDns");
    f.settings.setValue("formDns.1", "9.9.9.9");

    const QVariantMap expected{
        {"ipv4_type", "STATIC"},
        {"ipv4", QVariantMap{{"address", "192.168.2.50"}, {"netmask", "255.255.255.0"}, {"gateway", "192.168.2.1"}}},
        {"dns_servers", QStringList({"192.168.2.1", "9.9.9.9"})},
    };
    QCOMPARE(f.settings.request(IpSettings::Main), expected);
    QVERIFY(f.settings.getMainSavable());

    // the static values are sent together when one of them changed
    QVERIFY(f.store(QString::fromUtf8(kStatic)));
    f.settings.reset(IpSettings::Main);
    f.settings.setValue("gateway", "192.168.2.254");
    QCOMPARE(f.settings.request(IpSettings::Main), QVariantMap({{"ipv4", QVariantMap{{"address", "192.168.2.34"},
                                                                                     {"netmask", "255.255.255.0"},
                                                                                     {"gateway", "192.168.2.254"}}}}));
}

void testIpSettings::request_backToDhcp() {
    Fixture f;
    QVERIFY(f.connect(kStatic));

    f.settings.setMode("DHCP");
    QCOMPARE(f.settings.request(IpSettings::Main), QVariantMap({{"ipv4_type", "DHCP"}}));
}

// Only a DNS server changed: the request contains dns_servers and no other field
void testIpSettings::request_dnsServerOfTheForm() {
    Fixture f;
    QVERIFY(f.connect(kStatic));

    f.settings.setValue("formDns.1", "1.1.1.1");
    QCOMPARE(f.settings.request(IpSettings::Main),
             QVariantMap({{"dns_servers", QStringList({"192.168.2.1", "1.1.1.1"})}}));
}

// Manual DNS with DHCP: dns_servers ["9.9.9.9"]; Automatic is saved as an empty list
void testIpSettings::request_dnsPage() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));

    QVERIFY(f.settings.getDnsAutomatic());
    f.settings.setDnsAutomatic(false);
    QCOMPARE(f.settings.getDnsList(), QStringList({QString()}));
    f.settings.setValue("dns.0", "9.9.9.9");
    QCOMPARE(f.settings.request(IpSettings::Dns), QVariantMap({{"dns_servers", QStringList({"9.9.9.9"})}}));

    f.settings.setDnsAutomatic(true);
    QVERIFY(f.settings.request(IpSettings::Dns).isEmpty());

    QVERIFY(f.store(QString::fromUtf8(kDhcpWithStatic)));
    QVERIFY(!f.settings.getDnsAutomatic());
    f.settings.setDnsAutomatic(true);
    QCOMPARE(f.settings.request(IpSettings::Dns), QVariantMap({{"dns_servers", QStringList()}}));
}

void testIpSettings::request_timeServers() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));

    f.settings.addEntry("ntp");
    f.settings.setValue("ntp.0", "ntp.example.lan");
    QCOMPARE(f.settings.request(IpSettings::Advanced),
             QVariantMap({{"ntp_servers", QStringList({"ntp.example.lan"})}}));
}

void testIpSettings::request_searchDomain() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));

    f.settings.addEntry("search");
    f.settings.setValue("search.0", "lan");
    QCOMPARE(f.settings.request(IpSettings::Advanced), QVariantMap({{"search_domains", QStringList({"lan"})}}));
}

void testIpSettings::request_ipv6() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));

    f.settings.setIpv6Enabled(false);
    QCOMPARE(f.settings.request(IpSettings::Advanced), QVariantMap({{"ipv6_type", "OFF"}}));
    f.settings.setIpv6Enabled(true);
    QVERIFY(f.settings.request(IpSettings::Advanced).isEmpty());
}

void testIpSettings::request_ipv6NotSwitchable() {
    Fixture f;
    QVERIFY(f.connect(QString::fromUtf8(kDhcp).replace(R"(["AUTO", "OFF"])", R"(["AUTO"])").toUtf8().constData()));

    QVERIFY(!f.settings.getIpv6Switchable());
    f.settings.setIpv6Enabled(false);
    QVERIFY(f.settings.getIpv6Enabled());
    QVERIFY(f.settings.request(IpSettings::Advanced).isEmpty());
}

// DNS servers, search domain and IPv6 reconnect WiFi; the time servers and a change of the address do not ask
void testIpSettings::reconnectConfirmation() {
    Fixture f;
    QVERIFY(f.connect(kStatic));

    f.settings.setValue("formDns.1", "1.1.1.1");
    QVERIFY(f.settings.needsReconnectConfirmation(IpSettings::Main));
    f.settings.setValue("address", "192.168.2.35");
    QVERIFY(!f.settings.needsReconnectConfirmation(IpSettings::Main));

    f.settings.addEntry("ntp");
    f.settings.setValue("ntp.0", "ntp.example.lan");
    QVERIFY(!f.settings.needsReconnectConfirmation(IpSettings::Advanced));
    f.settings.addEntry("search");
    f.settings.setValue("search.0", "lan");
    QVERIFY(f.settings.needsReconnectConfirmation(IpSettings::Advanced));
    f.settings.reset(IpSettings::Advanced);
    f.settings.setIpv6Enabled(false);
    QVERIFY(f.settings.needsReconnectConfirmation(IpSettings::Advanced));

    f.settings.setDnsAutomatic(true);  // ignored with STATIC
    QVERIFY(!f.settings.getDnsAutomatic());
    f.settings.setValue("dns.0", "1.1.1.1");
    QVERIFY(f.settings.needsReconnectConfirmation(IpSettings::Dns));
}

// the error shows once the field is left, and stays until the value is valid
void testIpSettings::validation_errorShownAfterLeaving() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));

    f.fillStaticForm();
    f.settings.setValue("address", "192.168.2");
    QVERIFY(!f.settings.getErrors().contains("address"));
    QVERIFY(!f.settings.getMainSavable());

    f.settings.leaveField("address");
    QCOMPARE(f.settings.getErrors().value("address").toString(),
             QStringLiteral("Enter four numbers from 0 to 255, separated by dots."));

    f.settings.setValue("address", "192.168.2.5");
    QVERIFY(!f.settings.getErrors().contains("address"));
    QVERIFY(f.settings.getMainSavable());
}

void testIpSettings::validation_networkAddressMessage() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));

    f.fillStaticForm();
    f.settings.setValue("address", "192.168.2.0");
    f.settings.leaveField("address");
    QCOMPARE(f.settings.getErrors().value("address").toString(),
             QStringLiteral("This is the network address of the subnet. Use 192.168.2.1 to 192.168.2.254."));
    QVERIFY(!f.settings.getMainSavable());

    // the error follows the mask
    f.settings.setValue("netmask", "255.255.0.0");
    QVERIFY(!f.settings.getErrors().contains("address"));
}

void testIpSettings::validation_gatewayOutsideSubnet() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));

    f.fillStaticForm();
    f.settings.setValue("address", "192.168.2.34");
    f.settings.setValue("gateway", "192.168.3.1");
    f.settings.leaveField("gateway");
    QCOMPARE(f.settings.getErrors().value("gateway").toString(),
             QStringLiteral("Must be in the subnet of the IP address: 192.168.2.1 to 192.168.2.254."));
}

void testIpSettings::validation_duplicateDnsServer() {
    Fixture f;
    QVERIFY(f.connect(kStatic));

    f.settings.setValue("formDns.1", "192.168.2.1");
    f.settings.leaveField("formDns.1");
    QCOMPARE(f.settings.getErrors().value("formDns.1").toString(),
             QStringLiteral("This DNS server is already in the list."));
    QVERIFY(!f.settings.getErrors().contains("formDns.0"));
    QVERIFY(!f.settings.getMainSavable());
}

void testIpSettings::validation_hostName() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));

    f.settings.addEntry("ntp");
    f.settings.setValue("ntp.0", "ntp.example_lan");
    f.settings.leaveField("ntp.0");
    QCOMPARE(f.settings.getErrors().value("ntp.0").toString(),
             QString::fromUtf8("Use letters, digits, “-” and “.” only."));
    QVERIFY(!f.settings.getAdvancedSavable());
}

void testIpSettings::validation_requiredFields() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));

    f.settings.setMode("STATIC");
    for (const char* field : {"address", "netmask", "gateway", "formDns.0"}) {
        f.settings.leaveField(field);
    }
    const QVariantMap errors = f.settings.getErrors();
    QCOMPARE(errors.value("address").toString(), QStringLiteral("Required for a static IP address."));
    QCOMPARE(errors.value("netmask").toString(), QStringLiteral("Required for a static IP address."));
    QCOMPARE(errors.value("gateway").toString(), QStringLiteral("Required for a static IP address."));
    QCOMPARE(errors.value("formDns.0").toString(), QStringLiteral("Enter at least one DNS server."));

    // a second, empty DNS field is not required: it is left out
    f.fillStaticForm();
    f.settings.addEntry("formDns");
    f.settings.leaveField("formDns.1");
    QVERIFY(f.settings.getErrors().isEmpty());
    QCOMPARE(f.settings.request(IpSettings::Main).value("dns_servers").toStringList(), QStringList({"192.168.2.1"}));
}

void testIpSettings::validation_saveChecksEveryField() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));

    f.fillStaticForm();
    f.settings.setValue("gateway", "192.168.9.1");
    QVERIFY(!f.settings.save(IpSettings::Main));
    QVERIFY(f.settings.getErrors().contains("gateway"));
    QVERIFY(f.core.requests.isEmpty());
}

void testIpSettings::lists_limits() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));

    QVERIFY(f.settings.canAdd("formDns"));
    f.settings.addEntry("formDns");
    f.settings.addEntry("formDns");
    QCOMPARE(f.settings.getFormDns().size(), 3);
    QVERIFY(!f.settings.canAdd("formDns"));
    f.settings.addEntry("formDns");
    QCOMPARE(f.settings.getFormDns().size(), 3);

    f.settings.addEntry("ntp");
    f.settings.addEntry("ntp");
    QVERIFY(!f.settings.canAdd("ntp"));
    f.settings.addEntry("search");
    QVERIFY(!f.settings.canAdd("search"));

    // a DNS list keeps one field
    f.settings.removeEntry("formDns", 0);
    f.settings.removeEntry("formDns", 0);
    f.settings.removeEntry("formDns", 0);
    QCOMPARE(f.settings.getFormDns(), QStringList({QString()}));
    // the time servers can be emptied
    f.settings.removeEntry("ntp", 0);
    f.settings.removeEntry("ntp", 0);
    QCOMPARE(f.settings.getNtpServers(), QStringList());
}

// Four time servers stored: all are listed, none can be added until fewer than two are left
void testIpSettings::lists_longerStoredList() {
    Fixture f;
    QVERIFY(f.connect(QString::fromUtf8(kDhcp)
                          .replace(R"("ipv6_type": "AUTO")",
                                   R"("ipv6_type": "AUTO", "ntp_servers": ["a.lan", "b.lan", "c.lan", "d.lan"])")
                          .toUtf8()
                          .constData()));

    QCOMPARE(f.settings.getNtpServers(), QStringList({"a.lan", "b.lan", "c.lan", "d.lan"}));
    QVERIFY(!f.settings.canAdd("ntp"));
    f.settings.setValue("ntp.3", "e.lan");
    QCOMPARE(f.settings.request(IpSettings::Advanced),
             QVariantMap({{"ntp_servers", QStringList({"a.lan", "b.lan", "c.lan", "e.lan"})}}));
    f.settings.removeEntry("ntp", 0);
    f.settings.removeEntry("ntp", 0);
    QVERIFY(!f.settings.canAdd("ntp"));
    f.settings.removeEntry("ntp", 0);
    QVERIFY(f.settings.canAdd("ntp"));
}

void testIpSettings::lists_removeMovesErrors() {
    Fixture f;
    QVERIFY(f.connect(kStatic));

    f.settings.addEntry("formDns");
    f.settings.setValue("formDns.2", "1.1.1");
    f.settings.leaveField("formDns.2");
    QVERIFY(f.settings.getErrors().contains("formDns.2"));

    f.settings.removeEntry("formDns", 1);
    QCOMPARE(f.settings.getFormDns(), QStringList({"192.168.2.1", "1.1.1"}));
    QVERIFY(f.settings.getErrors().contains("formDns.1"));
    QVERIFY(!f.settings.getErrors().contains("formDns.2"));

    f.settings.removeEntry("formDns", 1);
    QVERIFY(f.settings.getErrors().isEmpty());
}

// Make the DHCP address permanent
void testIpSettings::useCurrentValues() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));
    QVERIFY(!f.settings.getCurrentValuesAvailable());

    uc::core::Ipv4Status inEffect;
    inEffect.valid = true;
    inEffect.source = "DHCP";
    inEffect.address = "192.168.2.57";
    inEffect.netmask = "255.255.255.0";
    inEffect.gateway = "192.168.2.1";
    inEffect.dnsServers = QStringList({"192.168.2.1", "8.8.8.8"});
    f.settings.setIpv4InEffect(inEffect);
    QVERIFY(f.settings.getCurrentValuesAvailable());

    f.settings.setMode("STATIC");
    f.settings.useCurrentValues();
    QCOMPARE(f.settings.getAddress(), QStringLiteral("192.168.2.57"));
    QCOMPARE(f.settings.getNetmask(), QStringLiteral("255.255.255.0"));
    QCOMPARE(f.settings.getGateway(), QStringLiteral("192.168.2.1"));
    QCOMPARE(f.settings.getFormDns(), QStringList({"192.168.2.1"}));
    QVERIFY(f.settings.getMainSavable());
}

void testIpSettings::quickPicks() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));
    f.settings.setMode("STATIC");

    f.settings.setActiveField("netmask");
    QCOMPARE(f.settings.getQuickPicks().size(), 3);
    QCOMPARE(f.settings.getQuickPicks().first().toMap().value("label").toString(),
             QString::fromUtf8("255.255.255.0 · /24"));
    QCOMPARE(f.settings.getQuickPicks().first().toMap().value("value").toString(), QStringLiteral("255.255.255.0"));

    // the first address of the subnet, once address and mask are valid
    f.settings.setActiveField("gateway");
    QVERIFY(f.settings.getQuickPicks().isEmpty());
    f.settings.setValue("address", "192.168.2.50");
    f.settings.setValue("netmask", "255.255.255.0");
    QCOMPARE(f.settings.getQuickPicks().size(), 1);
    QCOMPARE(f.settings.getQuickPicks().first().toMap().value("value").toString(), QStringLiteral("192.168.2.1"));

    // "Use gateway", once the gateway is valid
    f.settings.setActiveField("formDns.0");
    QVERIFY(f.settings.getQuickPicks().isEmpty());
    f.settings.setValue("gateway", "192.168.2.1");
    QCOMPARE(f.settings.getQuickPicks().size(), 1);
    QCOMPARE(f.settings.getQuickPicks().first().toMap().value("label").toString(), QStringLiteral("Use gateway"));
    QVERIFY(f.settings.getQuickPicks().first().toMap().value("emptyOnly").toBool());
    QCOMPARE(f.settings.getQuickPicks().first().toMap().value("value").toString(), QStringLiteral("192.168.2.1"));

    f.settings.setActiveField("address");
    QVERIFY(f.settings.getQuickPicks().isEmpty());
}

// Time server saved: the page shows the stored values, without an applying screen
void testIpSettings::answer200_showsStoredValues() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));

    f.settings.addEntry("ntp");
    f.settings.setValue("ntp.0", "ntp.example.lan");
    QVERIFY(f.saveAndWait(IpSettings::Advanced));
    QCOMPARE(f.settings.getState(), IpSettings::Saving);
    QVERIFY(!f.settings.getAdvancedSavable());

    f.core.answer(f.lastId(), 200, "network_cfg",
                  networkCfg(QString::fromUtf8(kDhcp).replace(
                      R"("ipv6_type": "AUTO")", R"("ipv6_type": "AUTO", "ntp_servers": ["ntp.example.lan"])")));
    QTRY_COMPARE(f.settings.getState(), IpSettings::Idle);
    QCOMPARE(f.savedPages, QList<int>({IpSettings::Advanced}));
    QCOMPARE(f.settings.getNtpServers(), QStringList({"ntp.example.lan"}));
    QVERIFY(f.settings.request(IpSettings::Advanced).isEmpty());
    QCOMPARE(f.outcomes, 0);
}

// Static address saved and applied: PENDING, then the outcome of a configuration change
void testIpSettings::answer202_outcomeFromEvent() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));

    uc::core::Ipv4Status inEffect;
    inEffect.valid = true;
    inEffect.address = "192.168.2.57";
    f.settings.setIpv4InEffect(inEffect);

    f.fillStaticForm();
    QVERIFY(f.saveAndWait(IpSettings::Main));
    QCOMPARE(f.settings.getChangeAddress(), QStringLiteral("192.168.2.50"));
    QCOMPARE(f.settings.getChangeGateway(), QStringLiteral("192.168.2.1"));
    QCOMPARE(f.settings.getPreviousAddress(), QStringLiteral("192.168.2.57"));

    const QString pending = QStringLiteral(R"({"band": "auto", "bands": ["b"], "ipv4_types": ["DHCP", "STATIC"],
        "ipv4_type": "STATIC", "ipv4": {"address": "192.168.2.50", "netmask": "255.255.255.0",
        "gateway": "192.168.2.1"}, "ipv4_apply": {"state": "PENDING"}, "ipv6_types": ["AUTO", "OFF"],
        "ipv6_type": "AUTO", "dns_servers": ["192.168.2.1"]})");
    f.core.answer(f.lastId(), 202, "network_cfg", networkCfg(pending));
    QTRY_COMPARE(f.settings.getState(), IpSettings::Applying);
    QVERIFY(!f.settings.getBlocked());
    QVERIFY(!f.settings.getMainSavable());

    QVERIFY(f.store(QString(pending).replace("PENDING", "APPLIED")));
    QCOMPARE(f.settings.getState(), IpSettings::Applied);
    QCOMPARE(f.outcomes, 1);
    QCOMPARE(f.settings.getStoredMode(), QStringLiteral("STATIC"));
    QCOMPARE(f.settings.getMode(), QStringLiteral("STATIC"));
    QVERIFY(f.savedPages.isEmpty());

    f.settings.acknowledgeOutcome();
    QCOMPARE(f.settings.getState(), IpSettings::Idle);
}

// a configuration change without ipv4_apply keeps the wait (design D4)
void testIpSettings::answer202_partialEventIsNoOutcome() {
    Fixture f;
    QVERIFY(f.connect(kDhcpWithStatic));

    f.settings.setMode("STATIC");
    QVERIFY(f.saveAndWait(IpSettings::Main));
    QCOMPARE(f.lastWifi(), QVariantMap({{"ipv4_type", "STATIC"}}));
    f.core.answer(f.lastId(), 202, "network_cfg",
                  networkCfg(withApply(kDhcpWithStatic, R"({"state": "PENDING"})")
                                 .replace(R"("ipv4_type": "DHCP")", R"("ipv4_type": "STATIC")")));
    QTRY_COMPARE(f.settings.getState(), IpSettings::Applying);

    QVERIFY(f.store(R"({"band": "auto", "bands": [], "ipv4_type": "STATIC", "ipv6_type": "AUTO",
        "ipv4": {"address": "192.168.2.34", "netmask": "255.255.255.0", "gateway": "192.168.2.1"},
        "dns_servers": ["192.168.2.1"]})"));
    QCOMPARE(f.settings.getState(), IpSettings::Applying);
    QCOMPARE(f.outcomes, 0);
}

// No event: get_network_cfg is sent and its ipv4_apply decides
void testIpSettings::answer202_lostEvent_readsConfiguration() {
    Fixture f;
    QVERIFY(f.connect(kDhcpWithStatic));
    f.settings.setApplyTimeout(100);

    f.settings.setMode("STATIC");
    QVERIFY(f.saveAndWait(IpSettings::Main));
    f.core.answer(f.lastId(), 202, "network_cfg", networkCfg(withApply(kDhcpWithStatic, R"({"state": "PENDING"})")));
    QTRY_COMPARE(f.settings.getState(), IpSettings::Applying);

    QTRY_COMPARE(f.core.requests.last().value("msg").toString(), QStringLiteral("get_network_cfg"));
    f.core.answer(
        f.lastId(), 200, "network_cfg",
        networkCfg(QString::fromUtf8(kDhcpWithStatic).replace(R"("ipv4_type": "DHCP")", R"("ipv4_type": "STATIC")")));
    QTRY_COMPARE(f.settings.getState(), IpSettings::Applied);
    QCOMPARE(f.outcomes, 1);
}

// the read still reports PENDING: the wait ends with "Not applied" of an unknown reason
void testIpSettings::answer202_lostEvent_stillPending() {
    Fixture f;
    QVERIFY(f.connect(kDhcpWithStatic));
    f.settings.setApplyTimeout(100);

    f.settings.setMode("STATIC");
    QVERIFY(f.saveAndWait(IpSettings::Main));
    f.core.answer(f.lastId(), 202, "network_cfg", networkCfg(withApply(kDhcpWithStatic, R"({"state": "PENDING"})")));
    QTRY_COMPARE(f.core.requests.last().value("msg").toString(), QStringLiteral("get_network_cfg"));
    f.core.answer(f.lastId(), 200, "network_cfg", networkCfg(withApply(kDhcpWithStatic, R"({"state": "PENDING"})")));

    QTRY_COMPARE(f.settings.getState(), IpSettings::Failed);
    QCOMPARE(f.settings.getFailureReason(), QString());
    QVERIFY(!f.settings.getCanForce());
    QCOMPARE(f.outcomes, 1);
}

void testIpSettings::failed_reasons_data() {
    QTest::addColumn<QString>("reason");
    QTest::addColumn<bool>("canForce");

    QTest::newRow("gateway unreachable") << "GATEWAY_UNREACHABLE" << true;
    QTest::newRow("address not configured") << "ADDRESS_NOT_CONFIGURED" << true;
    QTest::newRow("system error") << "OS_ERROR" << false;
    QTest::newRow("unknown") << "SOMETHING_NEW" << false;
}

void testIpSettings::failed_reasons() {
    QFETCH(QString, reason);
    QFETCH(bool, canForce);

    Fixture f;
    QVERIFY(f.connect(kDhcp));
    f.fillStaticForm();
    QVERIFY(f.saveAndWait(IpSettings::Main));
    f.core.answer(f.lastId(), 202, "network_cfg", networkCfg(withApply(kDhcp, R"({"state": "PENDING"})")));
    QTRY_COMPARE(f.settings.getState(), IpSettings::Applying);

    // rolled back: the previous values with the reason
    QVERIFY(f.store(withApply(kDhcp, QStringLiteral(R"({"state": "FAILED", "error": "%1"})").arg(reason))));
    QCOMPARE(f.settings.getState(), IpSettings::Failed);
    QCOMPARE(f.settings.getFailureReason(), reason);
    QCOMPARE(f.settings.getCanForce(), canForce);
    QCOMPARE(f.outcomes, 1);
    // the pages show the previous values
    QCOMPARE(f.settings.getMode(), QStringLiteral("DHCP"));
}

// Edit: the form shows the values of the failed request and Save is enabled
void testIpSettings::failed_edit() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));
    f.fillStaticForm();
    QVERIFY(f.saveAndWait(IpSettings::Main));
    f.core.answer(f.lastId(), 202, "network_cfg", networkCfg(withApply(kDhcp, R"({"state": "PENDING"})")));
    QTRY_COMPARE(f.settings.getState(), IpSettings::Applying);
    QVERIFY(f.store(withApply(kDhcp, R"({"state": "FAILED", "error": "GATEWAY_UNREACHABLE"})")));

    f.settings.edit();
    QCOMPARE(f.settings.getState(), IpSettings::Idle);
    QCOMPARE(f.settings.getMode(), QStringLiteral("STATIC"));
    QCOMPARE(f.settings.getAddress(), QStringLiteral("192.168.2.50"));
    QCOMPARE(f.settings.getGateway(), QStringLiteral("192.168.2.1"));
    QCOMPARE(f.settings.getFormDns(), QStringList({"192.168.2.1"}));
    QVERIFY(f.settings.getMainSavable());
}

// Apply anyway, confirmed: the same request with ipv4_force
void testIpSettings::failed_applyAnyway() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));
    f.fillStaticForm();
    QVERIFY(f.saveAndWait(IpSettings::Main));
    const QVariantMap sent = f.lastWifi();
    f.core.answer(f.lastId(), 202, "network_cfg", networkCfg(withApply(kDhcp, R"({"state": "PENDING"})")));
    QTRY_COMPARE(f.settings.getState(), IpSettings::Applying);
    QVERIFY(f.store(withApply(kDhcp, R"({"state": "FAILED", "error": "GATEWAY_UNREACHABLE"})")));

    f.settings.applyAnyway();
    QTRY_COMPARE(f.core.requests.size(), 2);
    QVariantMap forced = sent;
    forced.insert("ipv4_force", true);
    QCOMPARE(f.lastWifi(), forced);
    QCOMPARE(f.settings.getState(), IpSettings::Saving);
}

void testIpSettings::addressInUse() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));
    f.fillStaticForm();
    f.settings.setValue("address", "192.168.2.34");
    QVERIFY(f.saveAndWait(IpSettings::Main));
    f.core.answer(f.lastId(), 409, "result", R"({"code": "ADDRESS_IN_USE", "message": "in use"})");

    QTRY_VERIFY(f.settings.getAddressInUse());
    QCOMPARE(f.settings.getState(), IpSettings::Idle);
    QCOMPARE(f.settings.getErrors().value("address").toString(),
             QStringLiteral("Another device on this network already uses 192.168.2.34."));
    // the form keeps its values, no outcome, no notification
    QCOMPARE(f.settings.getAddress(), QStringLiteral("192.168.2.34"));
    QCOMPARE(f.outcomes, 0);
    QVERIFY(f.notifications.isEmpty());
    QVERIFY(!f.settings.getMainSavable());

    // "Use it anyway…", confirmed
    f.settings.applyAnyway();
    QTRY_COMPARE(f.core.requests.size(), 2);
    QCOMPARE(f.lastWifi().value("ipv4_force").toBool(), true);
    QCOMPARE(f.lastWifi().value("ipv4").toMap().value("address").toString(), QStringLiteral("192.168.2.34"));
}

void testIpSettings::busy() {
    Fixture f;
    QVERIFY(f.connect(kDhcpWithStatic));
    f.settings.setMode("STATIC");
    QVERIFY(f.saveAndWait(IpSettings::Main));
    f.core.answer(f.lastId(), 409, "result", R"({"code": "BUSY", "message": "pending"})");

    QTRY_VERIFY(f.settings.getBlocked());
    QVERIFY(!f.settings.getMainSavable());
    QVERIFY(!f.settings.save(IpSettings::Main));

    // the outcome of the other change unblocks the pages, which show the stored configuration
    QVERIFY(f.store(QString::fromUtf8(kDhcpWithStatic)));
    QVERIFY(!f.settings.getBlocked());
    QCOMPARE(f.settings.getMode(), QStringLiteral("DHCP"));
}

// The core rejects a value: the second DNS server field shows the error, the form keeps its values
void testIpSettings::validationError_atTheField() {
    Fixture f;
    QVERIFY(f.connect(kStatic));
    f.settings.setValue("formDns.1", "1.1.1.1");
    QVERIFY(f.saveAndWait(IpSettings::Main));
    f.core.answer(f.lastId(), 400, "result", R"({"code": "VALIDATION_ERROR", "message": "Invalid",
        "errors": [{"field": "dns_servers[1]", "field_errors": [{"message": "Not allowed"}]}]})");

    QTRY_COMPARE(f.settings.getErrors().value("formDns.1").toString(), QStringLiteral("Not allowed"));
    QCOMPARE(f.settings.getFormDns(), QStringList({"192.168.2.1", "1.1.1.1"}));
    QVERIFY(f.notifications.isEmpty());
    QVERIFY(!f.settings.getMainSavable());

    // a new value clears the core's error
    f.settings.setValue("formDns.1", "1.0.0.1");
    QVERIFY(!f.settings.getErrors().contains("formDns.1"));
    QVERIFY(f.settings.getMainSavable());
}

// the index of errors[] counts the entries that were sent, without the empty ones
void testIpSettings::validationError_entryAfterAnEmptyOne() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));
    f.settings.setDnsAutomatic(false);
    f.settings.addEntry("dns");
    f.settings.addEntry("dns");
    f.settings.setValue("dns.0", "9.9.9.9");
    f.settings.setValue("dns.2", "1.1.1.1");
    QVERIFY(f.saveAndWait(IpSettings::Dns));
    QCOMPARE(f.lastWifi(), QVariantMap({{"dns_servers", QStringList({"9.9.9.9", "1.1.1.1"})}}));
    f.core.answer(f.lastId(), 400, "result", R"({"code": "VALIDATION_ERROR", "message": "Invalid",
        "errors": [{"field": "dns_servers[1]"}]})");

    QTRY_COMPARE(f.settings.getErrors().value("dns.2").toString(), QStringLiteral("Invalid"));
}

void testIpSettings::validationError_unknownField() {
    Fixture f;
    QVERIFY(f.connect(kStatic));
    f.settings.setValue("formDns.1", "1.1.1.1");
    QVERIFY(f.saveAndWait(IpSettings::Main));
    f.core.answer(f.lastId(), 400, "result", R"({"code": "VALIDATION_ERROR", "message": "Invalid",
        "errors": [{"field": "mtu"}]})");

    QTRY_COMPARE(f.notifications.size(), 1);
    QCOMPARE(f.notifications.first(), QStringLiteral("Error setting IP settings: Invalid"));
    QVERIFY(f.settings.getErrors().isEmpty());
}

void testIpSettings::otherRefusal_keepsTheForm() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));
    f.fillStaticForm();
    QVERIFY(f.saveAndWait(IpSettings::Main));
    f.core.answer(f.lastId(), 422, "result", R"({"code": "NOT_SUPPORTED", "message": "STATIC is not supported"})");

    QTRY_COMPARE(f.notifications.size(), 1);
    QCOMPARE(f.notifications.first(), QStringLiteral("Error setting IP settings: STATIC is not supported"));
    QCOMPARE(f.settings.getState(), IpSettings::Idle);
    QCOMPARE(f.settings.getAddress(), QStringLiteral("192.168.2.50"));
    QVERIFY(f.settings.getMainSavable());
}

void testIpSettings::timeOut_keepsTheForm() {
    qputenv("UC_UI_REQUEST_TIMEOUT", "200");
    Fixture f;
    qunsetenv("UC_UI_REQUEST_TIMEOUT");
    QVERIFY(f.connect(kDhcp));

    f.fillStaticForm();
    QVERIFY(f.saveAndWait(IpSettings::Main));
    QTRY_COMPARE(f.notifications.size(), 1);
    QCOMPARE(f.settings.getState(), IpSettings::Idle);
    QCOMPARE(f.settings.getAddress(), QStringLiteral("192.168.2.50"));
}

// Change started in the web configurator: the pages are blocked until the outcome
void testIpSettings::changeStartedElsewhere_blocks() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));

    QVERIFY(f.store(withApply(kStatic, R"({"state": "PENDING"})")));
    QVERIFY(f.settings.getBlocked());
    QCOMPARE(f.settings.getState(), IpSettings::Idle);
    f.settings.setMode("DHCP");
    QCOMPARE(f.settings.getMode(), QStringLiteral("STATIC"));
    QVERIFY(!f.settings.save(IpSettings::Main));

    // not this UI's outcome: no applied or failed screen
    QVERIFY(f.store(QString::fromUtf8(kStatic)));
    QVERIFY(!f.settings.getBlocked());
    QCOMPARE(f.settings.getState(), IpSettings::Idle);
    QCOMPARE(f.outcomes, 0);
}

// one change at a time (ADR 0017)
void testIpSettings::saveWhileSaving_isRefused() {
    Fixture f;
    QVERIFY(f.connect(kDhcp));
    f.fillStaticForm();
    QVERIFY(f.saveAndWait(IpSettings::Main));

    f.settings.addEntry("ntp");
    f.settings.setValue("ntp.0", "ntp.example.lan");
    QVERIFY(!f.settings.save(IpSettings::Advanced));
    QCOMPARE(f.core.requests.size(), 1);
}

QTEST_GUILESS_MAIN(testIpSettings)
#include "test_ip_settings.moc"

// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QJSEngine>
#include <QObject>
#include <QQmlEngine>
#include <QSet>
#include <QTimer>
#include <QVariant>

#include "../core/core.h"

namespace uc {

/**
 * The IP settings of the WiFi interface (openspec network-ip-settings, design D3 to D9, ADR 0024): the configuration
 * the core stores, the values the user edits on the three pages, their errors, the request built from the difference
 * and the state of a change until the core reports its outcome.
 *
 * Each page edits its own fields and saves only those: Main the mode and the static form (address, subnet mask,
 * gateway, DNS servers), Dns the DNS servers used with DHCP, Advanced the time servers, the search domain and IPv6.
 * A field is named by a string: "address", "netmask", "gateway", or a list and an index, "formDns.0", "dns.1",
 * "ntp.0", "search.0".
 *
 * QML binds to the properties and calls the invokables; it holds no rule (ADR 0012).
 */
class IpSettings : public QObject {
    Q_OBJECT

    Q_PROPERTY(State state READ getState NOTIFY changed)
    // the error name of a change that was not applied; empty for an unknown reason
    Q_PROPERTY(QString failureReason READ getFailureReason NOTIFY changed)
    // "Apply anyway" is offered for the failure
    Q_PROPERTY(bool canForce READ getCanForce NOTIFY changed)
    // a change of the IP settings is pending that this UI did not start, or the core refused with BUSY
    Q_PROPERTY(bool blocked READ getBlocked NOTIFY changed)

    // the stored configuration
    Q_PROPERTY(QString storedMode READ getStoredMode NOTIFY changed)
    Q_PROPERTY(bool staticAvailable READ getStaticAvailable NOTIFY changed)
    // the stored static address while the mode is not STATIC, empty otherwise
    Q_PROPERTY(QString savedStaticAddress READ getSavedStaticAddress NOTIFY changed)
    Q_PROPERTY(QStringList storedDnsServers READ getStoredDnsServers NOTIFY changed)
    Q_PROPERTY(bool ipv6Switchable READ getIpv6Switchable NOTIFY changed)
    // the remote has an IPv4 configuration in effect ("Use current values")
    Q_PROPERTY(bool currentValuesAvailable READ getCurrentValuesAvailable NOTIFY changed)

    // the edited values
    Q_PROPERTY(QString mode READ getMode NOTIFY changed)
    Q_PROPERTY(QString address READ getAddress NOTIFY changed)
    Q_PROPERTY(QString netmask READ getNetmask NOTIFY changed)
    Q_PROPERTY(QString gateway READ getGateway NOTIFY changed)
    Q_PROPERTY(QStringList formDns READ getFormDns NOTIFY changed)
    Q_PROPERTY(bool dnsAutomatic READ getDnsAutomatic NOTIFY changed)
    Q_PROPERTY(QStringList dnsList READ getDnsList NOTIFY changed)
    Q_PROPERTY(QStringList ntpServers READ getNtpServers NOTIFY changed)
    Q_PROPERTY(QStringList searchDomains READ getSearchDomains NOTIFY changed)
    Q_PROPERTY(bool ipv6Enabled READ getIpv6Enabled NOTIFY changed)

    // the message of each field that has an error, by field name
    Q_PROPERTY(QVariantMap errors READ getErrors NOTIFY changed)
    // the address field shows that another device uses the address ("Use it anyway…")
    Q_PROPERTY(bool addressInUse READ getAddressInUse NOTIFY changed)
    // Save is enabled: something changed and every field is valid
    Q_PROPERTY(bool mainSavable READ getMainSavable NOTIFY changed)
    Q_PROPERTY(bool dnsSavable READ getDnsSavable NOTIFY changed)
    Q_PROPERTY(bool advancedSavable READ getAdvancedSavable NOTIFY changed)

    // the change that is applied or was applied: its mode, address and gateway, and the address in effect before
    Q_PROPERTY(QString changeMode READ getChangeMode NOTIFY changed)
    Q_PROPERTY(QString changeAddress READ getChangeAddress NOTIFY changed)
    Q_PROPERTY(QString changeGateway READ getChangeGateway NOTIFY changed)
    Q_PROPERTY(QString previousAddress READ getPreviousAddress NOTIFY changed)

    // the field the numeric keypad edits, and its quick picks: a list of maps with `label`, `value` and `emptyOnly`
    Q_PROPERTY(QString activeField READ getActiveField WRITE setActiveField NOTIFY changed)
    Q_PROPERTY(QVariantList quickPicks READ getQuickPicks NOTIFY changed)

 public:
    enum Page { Main, Dns, Advanced };
    Q_ENUM(Page)

    enum State {
        Idle,
        Saving,    // the request is sent and not answered yet
        Applying,  // the core accepted a change of the address (202) and has not reported its outcome
        Applied,   // the outcome is APPLIED
        Failed,    // the outcome is FAILED, or unknown
    };
    Q_ENUM(State)

    // how long the UI waits for the outcome before it reads the configuration once (design D7)
    static constexpr int kApplyTimeoutMs = 20000;
    // the most entries each list offers
    static constexpr int kMaxDnsServers = 3;
    static constexpr int kMaxNtpServers = 2;
    static constexpr int kMaxSearchDomains = 1;

    explicit IpSettings(core::Api* core, QObject* parent = nullptr);
    ~IpSettings();

    State   getState() const { return m_state; }
    QString getFailureReason() const { return m_failureReason; }
    bool    getCanForce() const;
    bool    getBlocked() const { return m_blocked; }

    QString     getStoredMode() const { return m_stored.ipv4Type; }
    bool        getStaticAvailable() const;
    QString     getSavedStaticAddress() const;
    QStringList getStoredDnsServers() const { return m_stored.dnsServers; }
    bool        getIpv6Switchable() const;
    bool        getCurrentValuesAvailable() const { return m_inEffect.valid; }

    QString     getMode() const { return m_mode; }
    QString     getAddress() const { return m_address; }
    QString     getNetmask() const { return m_netmask; }
    QString     getGateway() const { return m_gateway; }
    QStringList getFormDns() const { return m_formDns; }
    bool        getDnsAutomatic() const { return m_dnsAutomatic; }
    QStringList getDnsList() const { return m_dnsList; }
    QStringList getNtpServers() const { return m_ntpServers; }
    QStringList getSearchDomains() const { return m_searchDomains; }
    bool        getIpv6Enabled() const { return m_ipv6Enabled; }

    QVariantMap getErrors() const;
    bool        getAddressInUse() const { return m_addressInUse; }
    bool        getMainSavable() const { return isSavable(Main); }
    bool        getDnsSavable() const { return isSavable(Dns); }
    bool        getAdvancedSavable() const { return isSavable(Advanced); }

    QString getChangeMode() const { return m_changeForm.mode; }
    QString getChangeAddress() const { return m_changeForm.address; }
    QString getChangeGateway() const { return m_changeForm.gateway; }
    QString getPreviousAddress() const { return m_previousAddress; }

    QString      getActiveField() const { return m_activeField; }
    void         setActiveField(const QString& field);
    QVariantList getQuickPicks() const;

    // the page opens or is cancelled: its fields show the stored configuration again
    Q_INVOKABLE void reset(int page);
    Q_INVOKABLE void setMode(const QString& mode);
    Q_INVOKABLE void setValue(const QString& field, const QString& value);
    Q_INVOKABLE void setDnsAutomatic(bool automatic);
    Q_INVOKABLE void setIpv6Enabled(bool enabled);
    // the user left the field: its error is shown from now on, until the value is valid
    Q_INVOKABLE void leaveField(const QString& field);
    // list: "formDns", "dns", "ntp" or "search"
    Q_INVOKABLE bool canAdd(const QString& list) const;
    Q_INVOKABLE void addEntry(const QString& list);
    Q_INVOKABLE void removeEntry(const QString& list, int index);
    // the address, subnet mask, gateway and first DNS server in effect into the static form
    Q_INVOKABLE void useCurrentValues();

    // Save asks "Reconnect WiFi?" first: a change of the DNS servers, the search domain or IPv6 that does not change
    // the address configuration (design D6)
    Q_INVOKABLE bool needsReconnectConfirmation(int page) const;
    // checks every field of the page and sends the difference; false if a field is invalid or nothing changed
    Q_INVOKABLE bool save(int page);
    // after a failure or an address in use: the form shows the values of the change again
    Q_INVOKABLE void edit();
    // after a failure or an address in use, confirmed: the same change with ipv4_force
    Q_INVOKABLE void applyAnyway();
    // the applied screen or the failure warning was closed
    Q_INVOKABLE void acknowledgeOutcome();

    // the request Save would send for the page: only the fields that differ from the stored configuration (design D6)
    QVariantMap request(int page) const;

    // the IPv4 configuration in effect, from the WiFi status and the network_change event
    void setIpv4InEffect(const core::Ipv4Status& ipv4);

    // for tests: the time to wait for the outcome
    void setApplyTimeout(int msec) { m_applyTimer.setInterval(msec); }

    static QObject* qmlInstance(QQmlEngine* engine, QJSEngine* scriptEngine);

 signals:
    void changed();
    // a page was saved without an applying screen (200): it shows the stored values, a sub page closes
    void saved(int page);
    // the core reported the outcome of a change of the address
    void outcomeReported();

 private slots:
    void onConfigChanged(int reqId, int code, core::Config config);
    void onNetworkCfgChanged(core::cfgNetwork config);
    void onNetworkCfgAnswer(int reqId, int code, QString errorName, QString message, QVariantList errors,
                            core::cfgNetwork config);
    void onApplyTimeout();

 private:
    // the static form, kept for a change: "Edit" restores it
    struct Form {
        QString     mode;
        QString     address;
        QString     netmask;
        QString     gateway;
        QStringList dns;
    };

    void               adopt(const core::cfgWifi& wifi);
    void               checkOutcome();
    void               setState(State state);
    void               send(const QVariantMap& request);
    bool               isSavable(int page) const;
    QStringList        fieldsOf(int page) const;
    QString            validate(const QString& field) const;
    QString            rangeOf(const QString& address, const QString& netmask) const;
    QString            message(int error, const QString& field) const;
    QStringList*       list(const QString& name);
    const QStringList* list(const QString& name) const;
    int                maxEntries(const QString& name) const;
    void               mapCoreErrors(const QVariantList& errors, const QString& message);

    static QStringList withoutEmpty(const QStringList& list);
    static QString     fieldOfCoreError(const QString& field, int page, const QString& mode);

    static IpSettings* s_instance;
    core::Api*         m_core;

    core::cfgWifi    m_stored;
    core::Ipv4Status m_inEffect;

    QString     m_mode;
    QString     m_address;
    QString     m_netmask;
    QString     m_gateway;
    QStringList m_formDns;
    bool        m_dnsAutomatic = true;
    QStringList m_dnsList;
    QStringList m_ntpServers;
    QStringList m_searchDomains;
    bool        m_ipv6Enabled = true;

    // fields whose error is shown, and errors the core named
    QSet<QString>           m_shown;
    QHash<QString, QString> m_coreErrors;
    bool                    m_addressInUse = false;

    State       m_state = Idle;
    bool        m_blocked = false;
    QString     m_failureReason;
    int         m_requestId = -1;
    int         m_readId = -1;
    int         m_requestPage = Main;
    QVariantMap m_request;
    Form        m_changeForm;
    QString     m_previousAddress;
    QTimer      m_applyTimer;

    QString m_activeField;
};

}  // namespace uc

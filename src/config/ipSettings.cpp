// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ipSettings.h"

#include <QRegularExpression>

#include "../logging.h"
#include "../ui/notification.h"
#include "ipValidation.h"

namespace uc {

IpSettings* IpSettings::s_instance = nullptr;

static const QString kDhcp = QStringLiteral("DHCP");
static const QString kStatic = QStringLiteral("STATIC");

IpSettings::IpSettings(core::Api* core, QObject* parent) : QObject(parent), m_core(core) {
    Q_ASSERT(s_instance == nullptr);
    s_instance = this;

    qmlRegisterSingletonType<IpSettings>("IpSettings", 1, 0, "IpSettings", &IpSettings::qmlInstance);

    m_applyTimer.setSingleShot(true);
    m_applyTimer.setInterval(kApplyTimeoutMs);
    QObject::connect(&m_applyTimer, &QTimer::timeout, this, &IpSettings::onApplyTimeout);

    QObject::connect(m_core, &core::Api::configChanged, this, &IpSettings::onConfigChanged);
    QObject::connect(m_core, &core::Api::cfgNetworkChanged, this, &IpSettings::onNetworkCfgChanged);
    QObject::connect(m_core, &core::Api::respNetworkCfg, this, &IpSettings::onNetworkCfgAnswer);

    reset(Main);
    reset(Dns);
    reset(Advanced);
}

IpSettings::~IpSettings() {
    s_instance = nullptr;
}

QObject* IpSettings::qmlInstance(QQmlEngine* engine, QJSEngine* scriptEngine) {
    Q_UNUSED(scriptEngine)

    QObject* obj = s_instance;
    engine->setObjectOwnership(obj, QQmlEngine::CppOwnership);

    return obj;
}

bool IpSettings::getCanForce() const {
    return m_state == Failed && (m_failureReason == QLatin1String("GATEWAY_UNREACHABLE") ||
                                 m_failureReason == QLatin1String("ADDRESS_NOT_CONFIGURED"));
}

bool IpSettings::getStaticAvailable() const {
    return m_stored.ipv4Types.contains(kStatic);
}

QString IpSettings::getSavedStaticAddress() const {
    return m_stored.ipv4Type != kStatic ? m_stored.ipv4.address : QString();
}

bool IpSettings::getIpv6Switchable() const {
    return m_stored.ipv6Types.contains(QStringLiteral("OFF"));
}

/*
 * Stored configuration
 */

void IpSettings::onConfigChanged(int reqId, int code, core::Config config) {
    Q_UNUSED(reqId)
    if (code == 200) {
        adopt(config.networkCfg.wifi);
    }
}

void IpSettings::onNetworkCfgChanged(core::cfgNetwork config) {
    adopt(config.wifi);
}

void IpSettings::adopt(const core::cfgWifi& wifi) {
    // a page with changes keeps them, the others follow the stored configuration (a change in the web configurator)
    const bool mainChanged = !request(Main).isEmpty();
    const bool dnsChanged = !request(Dns).isEmpty();
    const bool advancedChanged = !request(Advanced).isEmpty();

    // read-only fields that a message did not carry keep their value: the first configuration_change of a change
    // comes without ipv4_apply and the capability lists (design D4)
    if (!wifi.ipv4Types.isEmpty()) {
        m_stored.ipv4Types = wifi.ipv4Types;
    }
    if (!wifi.ipv6Types.isEmpty()) {
        m_stored.ipv6Types = wifi.ipv6Types;
    }
    if (!wifi.ipv4Apply.state.isEmpty()) {
        m_stored.ipv4Apply = wifi.ipv4Apply;
    }
    if (!wifi.ipv4Type.isEmpty()) {
        m_stored.ipv4Type = wifi.ipv4Type;
    }
    if (!wifi.ipv6Type.isEmpty()) {
        m_stored.ipv6Type = wifi.ipv6Type;
    }
    // no ipv4 object: no static configuration stored; no list: automatic
    m_stored.ipv4 = wifi.ipv4;
    m_stored.dnsServers = wifi.dnsServers;
    m_stored.ntpServers = wifi.ntpServers;
    m_stored.searchDomains = wifi.searchDomains;

    if (m_state != Saving) {
        if (!mainChanged) {
            reset(Main);
        }
        if (!dnsChanged) {
            reset(Dns);
        }
        if (!advancedChanged) {
            reset(Advanced);
        }
    }

    const QString applyState = wifi.ipv4Apply.state;
    if (!applyState.isEmpty()) {
        if (m_state == Applying) {
            checkOutcome();
        } else if (m_state != Saving) {
            // a change this UI did not start blocks the pages until its outcome
            const bool pending = applyState == QLatin1String("PENDING");
            if (pending != m_blocked) {
                qCInfo(lcConfig()) << "IP settings change pending elsewhere:" << pending;
                m_blocked = pending;
                if (!pending) {
                    reset(Main);
                    reset(Dns);
                    reset(Advanced);
                }
            }
        }
    }

    emit changed();
}

// the outcome is the first stored state that is APPLIED or FAILED (design D7); another state is waited out like PENDING
void IpSettings::checkOutcome() {
    const QString state = m_stored.ipv4Apply.state;
    if (state != QLatin1String("APPLIED") && state != QLatin1String("FAILED")) {
        return;
    }

    m_applyTimer.stop();
    // the form shows the configuration in effect: the new one, or the previous one after a rollback ("Edit" restores
    // the change)
    reset(Main);
    if (state == QLatin1String("APPLIED")) {
        qCInfo(lcConfig()) << "IP settings applied";
        m_failureReason.clear();
        setState(Applied);
    } else {
        qCWarning(lcConfig()) << "IP settings not applied:" << m_stored.ipv4Apply.error;
        m_failureReason = m_stored.ipv4Apply.error;
        setState(Failed);
    }
    emit outcomeReported();
}

void IpSettings::onApplyTimeout() {
    if (m_state != Applying) {
        return;
    }
    qCWarning(lcConfig()) << "No outcome of the IP settings change, reading the configuration";
    m_readId = m_core->getNetworkCfg();
    if (m_readId < 0) {
        m_failureReason.clear();
        setState(Failed);
        emit outcomeReported();
    }
}

void IpSettings::setIpv4InEffect(const core::Ipv4Status& ipv4) {
    if (m_inEffect != ipv4) {
        m_inEffect = ipv4;
        emit changed();
    }
}

void IpSettings::setState(State state) {
    if (m_state != state) {
        m_state = state;
        emit changed();
    }
}

/*
 * Request and answer
 */

QStringList IpSettings::withoutEmpty(const QStringList& list) {
    QStringList result;
    for (const QString& entry : list) {
        if (!entry.trimmed().isEmpty()) {
            result.append(entry.trimmed());
        }
    }
    return result;
}

QVariantMap IpSettings::request(int page) const {
    QVariantMap result;

    switch (page) {
        case Main: {
            if (!m_mode.isEmpty() && m_mode != m_stored.ipv4Type) {
                result.insert("ipv4_type", m_mode);
            }
            if (m_mode == kStatic) {
                const core::cfgIpv4 form{m_address.trimmed(), m_netmask.trimmed(), m_gateway.trimmed()};
                if (form != m_stored.ipv4) {
                    result.insert("ipv4", QVariantMap{
                                              {"address", form.address},
                                              {"netmask", form.netmask},
                                              {"gateway", form.gateway},
                                          });
                }
                const QStringList dns = withoutEmpty(m_formDns);
                if (dns != m_stored.dnsServers) {
                    result.insert("dns_servers", dns);
                }
            }
            break;
        }
        case Dns: {
            const QStringList dns = m_dnsAutomatic ? QStringList() : withoutEmpty(m_dnsList);
            if (dns != m_stored.dnsServers) {
                result.insert("dns_servers", dns);
            }
            break;
        }
        case Advanced: {
            const QStringList ntp = withoutEmpty(m_ntpServers);
            if (ntp != m_stored.ntpServers) {
                result.insert("ntp_servers", ntp);
            }
            const QStringList search = withoutEmpty(m_searchDomains);
            if (search != m_stored.searchDomains) {
                result.insert("search_domains", search);
            }
            if (getIpv6Switchable()) {
                const QString ipv6 = m_ipv6Enabled ? QStringLiteral("AUTO") : QStringLiteral("OFF");
                if (ipv6 != m_stored.ipv6Type) {
                    result.insert("ipv6_type", ipv6);
                }
            }
            break;
        }
        default:
            break;
    }

    return result;
}

bool IpSettings::needsReconnectConfirmation(int page) const {
    const QVariantMap r = request(page);
    return (r.contains("dns_servers") || r.contains("search_domains") || r.contains("ipv6_type")) &&
           !r.contains("ipv4_type") && !r.contains("ipv4");
}

bool IpSettings::save(int page) {
    if (m_state != Idle || m_blocked) {
        return false;
    }

    // Save checks every field of the page
    for (const QString& field : fieldsOf(page)) {
        m_shown.insert(field);
    }
    if (!isSavable(page)) {
        emit changed();
        return false;
    }

    m_requestPage = page;
    m_changeForm = page == Main ? Form{m_mode, m_address.trimmed(), m_netmask.trimmed(), m_gateway.trimmed(),
                                       withoutEmpty(m_formDns)}
                                : Form{m_stored.ipv4Type, QString(), QString(), QString(), QStringList()};
    m_previousAddress = m_inEffect.address;
    send(request(page));
    return true;
}

void IpSettings::send(const QVariantMap& request) {
    m_request = request;
    qCInfo(lcConfig()) << "Saving IP settings:" << request.keys();

    m_requestId = m_core->setNetworkIpCfg(request);
    if (m_requestId < 0) {
        //: Notification: the IP settings could not be sent to the core, e.g. while it restarts
        ui::Notification::createNotification(tr("IP settings could not be saved. Try again."), true);
        setState(Idle);
        return;
    }
    setState(Saving);
}

void IpSettings::onNetworkCfgAnswer(int reqId, int code, QString errorName, QString message, QVariantList errors,
                                    core::cfgNetwork config) {
    if (reqId >= 0 && reqId == m_readId) {
        // the read after the wait for the outcome (design D7)
        m_readId = -1;
        if (m_state != Applying) {
            return;
        }
        if (code == 200) {
            adopt(config.wifi);
        }
        if (m_state == Applying) {
            qCWarning(lcConfig()) << "IP settings change without outcome:" << code << m_stored.ipv4Apply.state;
            reset(Main);
            m_failureReason.clear();
            setState(Failed);
            emit outcomeReported();
        }
        return;
    }

    // the latest request wins (ADR 0017)
    if (reqId < 0 || reqId != m_requestId) {
        return;
    }
    m_requestId = -1;

    if (code == 200 || code == 201) {
        qCInfo(lcConfig()) << "IP settings saved";
        setState(Idle);
        adopt(config.wifi);
        reset(m_requestPage);
        emit changed();
        emit saved(m_requestPage);
        return;
    }

    if (code == 202) {
        qCInfo(lcConfig()) << "IP settings accepted, applying";
        setState(Applying);
        m_applyTimer.start();
        adopt(config.wifi);
        return;
    }

    qCWarning(lcConfig()) << "Error setting IP settings:" << code << errorName << message;
    setState(Idle);

    if (code == 409 && errorName == QLatin1String("ADDRESS_IN_USE")) {
        m_addressInUse = true;
        m_shown.insert(QStringLiteral("address"));
    } else if (code == 409 && errorName == QLatin1String("BUSY")) {
        m_blocked = true;
    } else if (code == 400 && errorName == QLatin1String("VALIDATION_ERROR") && !errors.isEmpty()) {
        mapCoreErrors(errors, message);
    } else {
        //: Notification: the core refused the IP settings. %1 is the core's error message
        ui::Notification::createNotification(tr("Error setting IP settings: %1").arg(message), true);
    }
    emit changed();
}

QString IpSettings::fieldOfCoreError(const QString& field, int page, const QString& mode) {
    if (field == QLatin1String("ipv4.address") || field == QLatin1String("ipv4.netmask") ||
        field == QLatin1String("ipv4.gateway")) {
        return page == Main ? field.mid(5) : QString();
    }

    static const QRegularExpression entry(QStringLiteral("^(dns_servers|ntp_servers|search_domains)(\\[(\\d+)\\])?$"));
    const QRegularExpressionMatch   match = entry.match(field);
    if (!match.hasMatch()) {
        return QString();
    }
    const QString index = match.captured(3).isEmpty() ? QStringLiteral("0") : match.captured(3);
    const QString name = match.captured(1);
    if (name == QLatin1String("dns_servers")) {
        if (page == Main && mode == kStatic) {
            return QStringLiteral("formDns.") + index;
        }
        return page == Dns ? QStringLiteral("dns.") + index : QString();
    }
    if (page != Advanced) {
        return QString();
    }
    return (name == QLatin1String("ntp_servers") ? QStringLiteral("ntp.") : QStringLiteral("search.")) + index;
}

// errors[].field names the field relative to `wifi`; a list index counts the entries that were sent, without the
// empty ones of the page (design D9)
void IpSettings::mapCoreErrors(const QVariantList& errors, const QString& message) {
    bool allShown = true;

    for (const QVariant& item : errors) {
        const QVariantMap error = item.toMap();
        QString           field = fieldOfCoreError(error.value("field").toString(), m_requestPage, m_mode);
        const int         dot = field.indexOf(QLatin1Char('.'));
        if (!field.isEmpty() && dot > 0 && list(field.left(dot))) {
            // the n-th entry that was sent is the n-th entry that is not empty
            const QString      name = field.left(dot);
            const QStringList* entries = list(name);
            int                wanted = field.mid(dot + 1).toInt();
            field.clear();
            for (int i = 0; i < entries->size(); i++) {
                if (!entries->at(i).trimmed().isEmpty() && wanted-- == 0) {
                    field = QStringLiteral("%1.%2").arg(name).arg(i);
                    break;
                }
            }
        }
        if (field.isEmpty()) {
            allShown = false;
            continue;
        }
        const QString text = error.value("message").toString();
        m_coreErrors.insert(field, text.isEmpty() ? message : text);
        m_shown.insert(field);
    }

    if (!allShown) {
        //: Notification: the core refused the IP settings. %1 is the core's error message
        ui::Notification::createNotification(tr("Error setting IP settings: %1").arg(message), true);
    }
}

void IpSettings::edit() {
    if (m_state != Failed) {
        return;
    }
    m_mode = m_changeForm.mode;
    m_address = m_changeForm.address;
    m_netmask = m_changeForm.netmask;
    m_gateway = m_changeForm.gateway;
    m_formDns = m_changeForm.dns.isEmpty() ? QStringList({QString()}) : m_changeForm.dns;
    m_failureReason.clear();
    m_state = Idle;
    emit changed();
}

void IpSettings::applyAnyway() {
    if (m_request.isEmpty() || (m_state != Failed && !(m_state == Idle && m_addressInUse))) {
        return;
    }
    QVariantMap forced = m_request;
    forced.insert("ipv4_force", true);
    m_addressInUse = false;
    m_failureReason.clear();
    m_state = Idle;
    send(forced);
}

void IpSettings::acknowledgeOutcome() {
    if (m_state == Applied || m_state == Failed) {
        setState(Idle);
    }
}

/*
 * Edited values
 */

void IpSettings::reset(int page) {
    auto forget = [this](const QStringList& prefixes) {
        for (const QString& prefix : prefixes) {
            for (auto it = m_shown.begin(); it != m_shown.end();) {
                if (it->startsWith(prefix)) {
                    it = m_shown.erase(it);
                } else {
                    ++it;
                }
            }
            for (auto it = m_coreErrors.begin(); it != m_coreErrors.end();) {
                if (it.key().startsWith(prefix)) {
                    it = m_coreErrors.erase(it);
                } else {
                    ++it;
                }
            }
        }
    };

    switch (page) {
        case Main:
            m_mode = m_stored.ipv4Type;
            m_address = m_stored.ipv4.address;
            m_netmask = m_stored.ipv4.netmask;
            m_gateway = m_stored.ipv4.gateway;
            m_formDns = m_stored.dnsServers.isEmpty() ? QStringList({QString()}) : m_stored.dnsServers;
            m_addressInUse = false;
            forget({"address", "netmask", "gateway", "formDns."});
            break;
        case Dns:
            m_dnsAutomatic = m_stored.dnsServers.isEmpty() && m_stored.ipv4Type != kStatic;
            m_dnsList = m_stored.dnsServers.isEmpty() ? QStringList({QString()}) : m_stored.dnsServers;
            forget({"dns."});
            break;
        case Advanced:
            m_ntpServers = m_stored.ntpServers;
            m_searchDomains = m_stored.searchDomains;
            m_ipv6Enabled = m_stored.ipv6Type != QLatin1String("OFF");
            forget({"ntp.", "search."});
            break;
        default:
            return;
    }
    emit changed();
}

void IpSettings::setMode(const QString& mode) {
    if (m_state != Idle || m_blocked || (mode == kStatic && !getStaticAvailable())) {
        return;
    }
    if (m_mode != mode) {
        m_mode = mode;
        emit changed();
    }
}

QStringList* IpSettings::list(const QString& name) {
    return const_cast<QStringList*>(static_cast<const IpSettings*>(this)->list(name));
}

const QStringList* IpSettings::list(const QString& name) const {
    if (name == QLatin1String("formDns")) {
        return &m_formDns;
    }
    if (name == QLatin1String("dns")) {
        return &m_dnsList;
    }
    if (name == QLatin1String("ntp")) {
        return &m_ntpServers;
    }
    if (name == QLatin1String("search")) {
        return &m_searchDomains;
    }
    return nullptr;
}

int IpSettings::maxEntries(const QString& name) const {
    if (name == QLatin1String("ntp")) {
        return kMaxNtpServers;
    }
    if (name == QLatin1String("search")) {
        return kMaxSearchDomains;
    }
    return kMaxDnsServers;
}

void IpSettings::setValue(const QString& field, const QString& value) {
    if (field == QLatin1String("address")) {
        if (m_address == value) {
            return;
        }
        m_address = value;
        m_addressInUse = false;
    } else if (field == QLatin1String("netmask")) {
        if (m_netmask == value) {
            return;
        }
        m_netmask = value;
    } else if (field == QLatin1String("gateway")) {
        if (m_gateway == value) {
            return;
        }
        m_gateway = value;
    } else {
        const int    dot = field.indexOf(QLatin1Char('.'));
        QStringList* entries = dot > 0 ? list(field.left(dot)) : nullptr;
        bool         ok = false;
        const int    index = dot > 0 ? field.mid(dot + 1).toInt(&ok) : -1;
        if (!entries || !ok || index < 0 || index >= entries->size() || entries->at(index) == value) {
            return;
        }
        (*entries)[index] = value;
    }

    // an error of the core applies to the value it was given
    m_coreErrors.remove(field);
    emit changed();
}

void IpSettings::setDnsAutomatic(bool automatic) {
    if (m_stored.ipv4Type == kStatic || m_dnsAutomatic == automatic) {
        return;
    }
    m_dnsAutomatic = automatic;
    if (!automatic && m_dnsList.isEmpty()) {
        m_dnsList.append(QString());
    }
    emit changed();
}

void IpSettings::setIpv6Enabled(bool enabled) {
    if (getIpv6Switchable() && m_ipv6Enabled != enabled) {
        m_ipv6Enabled = enabled;
        emit changed();
    }
}

void IpSettings::leaveField(const QString& field) {
    if (!m_shown.contains(field)) {
        m_shown.insert(field);
        emit changed();
    }
}

bool IpSettings::canAdd(const QString& name) const {
    const QStringList* entries = list(name);
    return entries && entries->size() < maxEntries(name);
}

void IpSettings::addEntry(const QString& name) {
    if (canAdd(name)) {
        list(name)->append(QString());
        emit changed();
    }
}

void IpSettings::removeEntry(const QString& name, int index) {
    QStringList* entries = list(name);
    if (!entries || index < 0 || index >= entries->size()) {
        return;
    }
    entries->removeAt(index);
    // the DNS lists show at least one field
    if (entries->isEmpty() && (name == QLatin1String("formDns") || name == QLatin1String("dns"))) {
        entries->append(QString());
    }

    // the fields after the removed one move up by one
    const QString prefix = name + QLatin1Char('.');
    auto          shift = [&prefix, index](const QString& field, bool* keep) -> QString {
        *keep = true;
        if (!field.startsWith(prefix)) {
            return field;
        }
        const int i = field.mid(prefix.size()).toInt();
        if (i == index) {
            *keep = false;
        }
        return i > index ? prefix + QString::number(i - 1) : field;
    };
    QSet<QString> shown;
    for (const QString& field : qAsConst(m_shown)) {
        bool          keep = false;
        const QString moved = shift(field, &keep);
        if (keep) {
            shown.insert(moved);
        }
    }
    m_shown = shown;
    QHash<QString, QString> coreErrors;
    for (auto it = m_coreErrors.constBegin(); it != m_coreErrors.constEnd(); ++it) {
        bool          keep = false;
        const QString moved = shift(it.key(), &keep);
        if (keep) {
            coreErrors.insert(moved, it.value());
        }
    }
    m_coreErrors = coreErrors;

    emit changed();
}

void IpSettings::useCurrentValues() {
    if (!m_inEffect.valid) {
        return;
    }
    if (getStaticAvailable()) {
        m_mode = kStatic;
    }
    m_address = m_inEffect.address;
    m_netmask = m_inEffect.netmask;
    m_gateway = m_inEffect.gateway;
    if (!m_inEffect.dnsServers.isEmpty()) {
        if (m_formDns.isEmpty()) {
            m_formDns.append(m_inEffect.dnsServers.first());
        } else {
            m_formDns[0] = m_inEffect.dnsServers.first();
        }
    }
    m_addressInUse = false;
    for (const QString& field : {QStringLiteral("address"), QStringLiteral("netmask"), QStringLiteral("gateway"),
                                 QStringLiteral("formDns.0")}) {
        m_coreErrors.remove(field);
    }
    emit changed();
}

/*
 * Validation
 */

QStringList IpSettings::fieldsOf(int page) const {
    QStringList fields;
    switch (page) {
        case Main:
            if (m_mode == kStatic) {
                fields << QStringLiteral("address") << QStringLiteral("netmask") << QStringLiteral("gateway");
                for (int i = 0; i < m_formDns.size(); i++) {
                    fields << QStringLiteral("formDns.%1").arg(i);
                }
            }
            break;
        case Dns:
            if (!m_dnsAutomatic) {
                for (int i = 0; i < m_dnsList.size(); i++) {
                    fields << QStringLiteral("dns.%1").arg(i);
                }
            }
            break;
        case Advanced:
            for (int i = 0; i < m_ntpServers.size(); i++) {
                fields << QStringLiteral("ntp.%1").arg(i);
            }
            for (int i = 0; i < m_searchDomains.size(); i++) {
                fields << QStringLiteral("search.%1").arg(i);
            }
            break;
        default:
            break;
    }
    return fields;
}

bool IpSettings::isSavable(int page) const {
    if (m_state != Idle || m_blocked || request(page).isEmpty()) {
        return false;
    }
    if (page == Main && m_addressInUse) {
        return false;
    }
    for (const QString& field : fieldsOf(page)) {
        if (!validate(field).isEmpty() || m_coreErrors.contains(field)) {
            return false;
        }
    }
    return true;
}

QVariantMap IpSettings::getErrors() const {
    QVariantMap errors;
    for (const QString& field : m_shown) {
        QString text;
        if (field == QLatin1String("address") && m_addressInUse) {
            //: IP settings: error under the IP address field. %1 is the address that was saved
            text = tr("Another device on this network already uses %1.").arg(m_address.trimmed());
        } else if (m_coreErrors.contains(field)) {
            text = m_coreErrors.value(field);
        } else {
            text = validate(field);
        }
        if (!text.isEmpty()) {
            errors.insert(field, text);
        }
    }
    return errors;
}

QString IpSettings::rangeOf(const QString& address, const QString& netmask) const {
    quint32 value = 0;
    quint32 mask = 0;
    if (!ipv4::parse(address.trimmed(), &value) || !ipv4::parse(netmask.trimmed(), &mask)) {
        return QString();
    }
    return QStringLiteral("%1|%2").arg(ipv4::toString(ipv4::firstHost(value, mask)),
                                       ipv4::toString(ipv4::lastHost(value, mask)));
}

QString IpSettings::validate(const QString& field) const {
    const int   dot = field.indexOf(QLatin1Char('.'));
    ipv4::Error error = ipv4::Error::None;

    if (field == QLatin1String("address")) {
        error = ipv4::checkAddress(m_address.trimmed(), m_netmask.trimmed());
    } else if (field == QLatin1String("netmask")) {
        error = ipv4::checkNetmask(m_netmask.trimmed());
    } else if (field == QLatin1String("gateway")) {
        error = ipv4::checkGateway(m_gateway.trimmed(), m_address.trimmed(), m_netmask.trimmed());
    } else if (dot > 0) {
        const QString      name = field.left(dot);
        const QStringList* entries = list(name);
        const int          index = field.mid(dot + 1).toInt();
        if (!entries || index < 0 || index >= entries->size()) {
            return QString();
        }
        const QString value = entries->at(index).trimmed();

        if (name == QLatin1String("formDns") || name == QLatin1String("dns")) {
            if (value.isEmpty()) {
                // one DNS server is required: the first field says so while all are empty
                const bool required = (name == QLatin1String("formDns") || !m_dnsAutomatic) &&
                                      withoutEmpty(*entries).isEmpty() && index == 0;
                //: IP settings: error under the first DNS server field when no DNS server is entered
                return required ? tr("Enter at least one DNS server.") : QString();
            }
            error = ipv4::checkServerAddress(value);
            if (error == ipv4::Error::None) {
                for (int i = 0; i < index; i++) {
                    if (entries->at(i).trimmed() == value) {
                        //: IP settings: error under a DNS server field that repeats an earlier one
                        return tr("This DNS server is already in the list.");
                    }
                }
            }
        } else if (value.isEmpty()) {
            return QString();
        } else if (name == QLatin1String("ntp")) {
            error = ipv4::checkTimeServer(value);
        } else {
            error = ipv4::checkHostName(value);
        }
    }

    return message(static_cast<int>(error), field);
}

QString IpSettings::message(int error, const QString& field) const {
    const QStringList range = rangeOf(m_address, m_netmask).split(QLatin1Char('|'));
    const QString     first = range.value(0);
    const QString     last = range.value(1);

    switch (static_cast<ipv4::Error>(error)) {
        case ipv4::Error::None:
            return QString();
        case ipv4::Error::Empty:
            //: IP settings: error under a required field of the static form that is empty
            return tr("Required for a static IP address.");
        case ipv4::Error::Format:
            //: IP settings: error under an address field that does not hold an IPv4 address
            return tr("Enter four numbers from 0 to 255, separated by dots.");
        case ipv4::Error::Netmask:
            //: IP settings: error under the subnet mask field
            return tr("Not a subnet mask. Use 255.0.0.0 to 255.255.255.252.");
        case ipv4::Error::Reserved:
            //: IP settings: error under the IP address field for an address no device can have (0.x, 127.x, 169.254.x,
            //: 224.x and above)
            return tr("This address cannot be used for the remote.");
        case ipv4::Error::NetworkAddress:
            //: IP settings: error under the IP address or gateway field. %1 and %2 are the first and the last usable
            //: address of the subnet
            return tr("This is the network address of the subnet. Use %1 to %2.").arg(first, last);
        case ipv4::Error::BroadcastAddress:
            //: IP settings: error under the IP address or gateway field. %1 and %2 are the first and the last usable
            //: address of the subnet
            return tr("This is the broadcast address of the subnet. Use %1 to %2.").arg(first, last);
        case ipv4::Error::OutsideSubnet:
            //: IP settings: error under the gateway field. %1 and %2 are the first and the last usable address of
            //: the subnet of the IP address
            return tr("Must be in the subnet of the IP address: %1 to %2.").arg(first, last);
        case ipv4::Error::SameAsAddress:
            //: IP settings: error under the gateway field when it equals the IP address of the remote
            return tr("Must not be the IP address of the remote.");
        case ipv4::Error::HostNameCharacters:
            //: IP settings: error under a time server or search domain field with a character that a host name
            //: cannot have
            return tr("Use letters, digits, “-” and “.” only.");
        case ipv4::Error::HostNameLabel:
            //: IP settings: error under a time server or search domain field: "a..b", ".a", "-a" or "a-" are wrong
            return tr("No empty part between dots, and no “-” at the start or end of a part.");
        case ipv4::Error::HostNameLength:
            //: IP settings: error under a time server or search domain field that is too long
            return tr("Use at most 253 characters.");
    }
    Q_UNUSED(field)
    return QString();
}

/*
 * Numeric keypad
 */

void IpSettings::setActiveField(const QString& field) {
    if (m_activeField != field) {
        m_activeField = field;
        emit changed();
    }
}

QVariantList IpSettings::getQuickPicks() const {
    QVariantList picks;
    // emptyOnly: offered while the field is empty ("Use gateway" for a DNS server)
    auto pick = [&picks](const QString& label, const QString& value, bool emptyOnly = false) {
        picks.append(QVariantMap{{"label", label}, {"value", value}, {"emptyOnly", emptyOnly}});
    };

    if (m_activeField == QLatin1String("netmask")) {
        pick(QStringLiteral("255.255.255.0 · /24"), QStringLiteral("255.255.255.0"));
        pick(QStringLiteral("255.255.0.0 · /16"), QStringLiteral("255.255.0.0"));
        pick(QStringLiteral("255.0.0.0 · /8"), QStringLiteral("255.0.0.0"));
    } else if (m_activeField == QLatin1String("gateway")) {
        quint32 address = 0;
        quint32 mask = 0;
        if (ipv4::checkAddress(m_address.trimmed(), m_netmask.trimmed()) == ipv4::Error::None &&
            ipv4::checkNetmask(m_netmask.trimmed()) == ipv4::Error::None &&
            ipv4::parse(m_address.trimmed(), &address) && ipv4::parse(m_netmask.trimmed(), &mask)) {
            const QString first = ipv4::toString(ipv4::firstHost(address, mask));
            pick(first, first);
        }
    } else if (m_activeField.startsWith(QLatin1String("formDns."))) {
        if (ipv4::checkGateway(m_gateway.trimmed(), m_address.trimmed(), m_netmask.trimmed()) == ipv4::Error::None) {
            //: IP settings, numeric keypad: quick pick that fills in the gateway as the DNS server
            pick(tr("Use gateway"), m_gateway.trimmed(), true);
        }
    } else if (m_activeField.startsWith(QLatin1String("dns."))) {
        quint32 gateway = 0;
        if (ipv4::parse(m_inEffect.gateway, &gateway)) {
            //: IP settings, numeric keypad: quick pick that fills in the gateway as the DNS server
            pick(tr("Use gateway"), m_inEffect.gateway, true);
        }
    }

    return picks;
}

}  // namespace uc

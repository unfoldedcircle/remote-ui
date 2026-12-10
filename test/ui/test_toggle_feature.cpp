// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QtTest>

#include "ui/entity/climate.h"
#include "ui/entity/cover.h"
#include "ui/entity/light.h"
#include "ui/entity/mediaPlayer.h"
#include "ui/entity/remote.h"
#include "ui/entity/switch.h"
#include "ui/entity/toggleFeature.h"

using uc::ui::entity::ToggleFeature;

/**
 * The toggle item of an activity or remote page shows a two-state entity feature and changes it with a tap.
 * ToggleFeature holds the table of toggle-capable features: when the item is supported, when it is on and which
 * command a tap sends.
 *
 * @see https://github.com/unfoldedcircle/core-api/blob/main/doc/ui-widgets.md#toggle
 */
class testToggleFeature : public QObject {
    Q_OBJECT

 private slots:
    void resolve_defaultsToOnOff();

    void support_data();
    void support();

    void isOn_data();
    void isOn();

    void command_data();
    void command();

    void command_shuffleSendsTheOppositeValue();
    void unsupported_hasNoCommandAndIsOff();
    void reportsState_followsReadableOfASwitch();

 private:
    // an entity of the type with the features and attributes, owned by the test object
    QObject* makeEntity(const QString& type, const QStringList& features, const QVariantMap& attributes = QVariantMap(),
                        const QVariantMap& options = QVariantMap());
};

QObject* testToggleFeature::makeEntity(const QString& type, const QStringList& features, const QVariantMap& attributes,
                                       const QVariantMap& options) {
    using namespace uc::ui::entity;  // NOLINT(build/namespaces)

    QVariantMap name;
    name.insert(QStringLiteral("en"), QStringLiteral("Entity"));
    const QString id = type + QStringLiteral("-1");
    const QString integration = QStringLiteral("integration-1");

    if (type == QStringLiteral("switch")) {
        return new Switch(id, name, "en", QString(), QString(), QString(), features, true, attributes, options,
                          integration, this);
    }
    if (type == QStringLiteral("light")) {
        return new Light(id, name, "en", QString(), QString(), QString(), features, true, attributes, options,
                         integration, this);
    }
    if (type == QStringLiteral("media_player")) {
        return new MediaPlayer(id, name, "en", QString(), QString(), QString(), features, true, attributes, options,
                               integration, this);
    }
    if (type == QStringLiteral("climate")) {
        return new Climate(id, name, "en", QString(), QString(), QString(), features, true, attributes, options,
                           integration, uc::Config::UnitSystems::Metric, this);
    }
    if (type == QStringLiteral("remote")) {
        return new Remote(id, name, "en", QString(), QString(), QString(), features, true, attributes, options,
                          integration, this);
    }
    if (type == QStringLiteral("cover")) {
        return new Cover(id, name, "en", QString(), QString(), QString(), features, true, attributes, integration,
                         this);
    }
    return nullptr;
}

void testToggleFeature::resolve_defaultsToOnOff() {
    QCOMPARE(ToggleFeature::resolve(QString()), QStringLiteral("on_off"));
    QCOMPARE(ToggleFeature::resolve(QStringLiteral("default")), QStringLiteral("on_off"));
    QCOMPARE(ToggleFeature::resolve(QStringLiteral("mute")), QStringLiteral("mute"));
}

void testToggleFeature::support_data() {
    QTest::addColumn<QString>("type");
    QTest::addColumn<QStringList>("features");
    QTest::addColumn<QString>("feature");
    QTest::addColumn<int>("support");

    // the on_off feature of a switch and a light is always present
    QTest::newRow("switch without features") << "switch" << QStringList() << "" << int(ToggleFeature::Supported);
    QTest::newRow("light, on_off") << "light" << QStringList{"on_off"} << "on_off" << int(ToggleFeature::Supported);
    QTest::newRow("light, dim is no toggle")
        << "light" << QStringList{"dim"} << "dim" << int(ToggleFeature::Unsupported);

    QTest::newRow("media player, on_off")
        << "media_player" << QStringList{"on_off"} << "" << int(ToggleFeature::Supported);
    // toggle alone is not enough: the player may not report its power state
    QTest::newRow("media player, toggle only")
        << "media_player" << QStringList{"toggle"} << "" << int(ToggleFeature::Unsupported);
    QTest::newRow("media player, features not loaded")
        << "media_player" << QStringList() << "" << int(ToggleFeature::FeaturesUnknown);
    QTest::newRow("mute, mute_toggle") << "media_player" << QStringList{"mute_toggle"} << "mute"
                                       << int(ToggleFeature::Supported);
    QTest::newRow("mute, mute and unmute")
        << "media_player" << QStringList{"mute", "unmute"} << "mute" << int(ToggleFeature::Supported);
    QTest::newRow("mute, mute only") << "media_player" << QStringList{"mute", "on_off"} << "mute"
                                     << int(ToggleFeature::Unsupported);
    QTest::newRow("shuffle") << "media_player" << QStringList{"shuffle"} << "shuffle" << int(ToggleFeature::Supported);
    QTest::newRow("shuffle missing") << "media_player" << QStringList{"on_off"} << "shuffle"
                                     << int(ToggleFeature::Unsupported);
    QTest::newRow("repeat is no toggle") << "media_player" << QStringList{"repeat"} << "repeat"
                                         << int(ToggleFeature::Unsupported);

    QTest::newRow("climate, on_off") << "climate" << QStringList{"on_off", "heat"} << ""
                                     << int(ToggleFeature::Supported);
    QTest::newRow("climate without on_off")
        << "climate" << QStringList{"heat"} << "" << int(ToggleFeature::Unsupported);

    QTest::newRow("remote, on_off") << "remote" << QStringList{"on_off", "send"} << "" << int(ToggleFeature::Supported);
    // the state of a remote with toggle alone is unknown
    QTest::newRow("remote, toggle only") << "remote" << QStringList{"toggle", "send"} << ""
                                         << int(ToggleFeature::Unsupported);

    QTest::newRow("cover") << "cover" << QStringList{"open", "close"} << "" << int(ToggleFeature::Unsupported);
}

void testToggleFeature::support() {
    QFETCH(QString, type);
    QFETCH(QStringList, features);
    QFETCH(QString, feature);
    QFETCH(int, support);

    QObject* entity = makeEntity(type, features);
    QVERIFY(entity);
    QCOMPARE(ToggleFeature::support(entity, feature), support);
}

void testToggleFeature::isOn_data() {
    QTest::addColumn<QString>("type");
    QTest::addColumn<QStringList>("features");
    QTest::addColumn<QString>("feature");
    QTest::addColumn<QVariantMap>("attributes");
    QTest::addColumn<bool>("on");

    auto state = [](const char* value) { return QVariantMap{{"state", QString::fromLatin1(value)}}; };

    QTest::newRow("switch on") << "switch" << QStringList() << "" << state("ON") << true;
    QTest::newRow("switch off") << "switch" << QStringList() << "" << state("OFF") << false;
    QTest::newRow("switch unknown") << "switch" << QStringList() << "" << state("UNKNOWN") << false;
    QTest::newRow("switch unavailable") << "switch" << QStringList() << "" << state("UNAVAILABLE") << false;
    QTest::newRow("switch, no state") << "switch" << QStringList() << "" << QVariantMap() << false;
    QTest::newRow("light on") << "light" << QStringList() << "" << state("ON") << true;

    const QStringList power{"on_off"};
    QTest::newRow("player on") << "media_player" << power << "" << state("ON") << true;
    QTest::newRow("player playing") << "media_player" << power << "" << state("PLAYING") << true;
    QTest::newRow("player paused") << "media_player" << power << "" << state("PAUSED") << true;
    QTest::newRow("player buffering") << "media_player" << power << "" << state("BUFFERING") << true;
    QTest::newRow("player standby") << "media_player" << power << "" << state("STANDBY") << true;
    QTest::newRow("player off") << "media_player" << power << "" << state("OFF") << false;
    QTest::newRow("player unknown") << "media_player" << power << "" << state("UNKNOWN") << false;

    const QStringList mute{"mute_toggle"};
    QTest::newRow("muted") << "media_player" << mute << "mute" << QVariantMap{{"state", "ON"}, {"muted", true}} << true;
    QTest::newRow("not muted") << "media_player" << mute << "mute" << QVariantMap{{"state", "ON"}, {"muted", false}}
                               << false;
    QTest::newRow("muted never reported") << "media_player" << mute << "mute" << state("ON") << false;
    // mute follows the muted attribute, not the power state
    QTest::newRow("muted while off") << "media_player" << mute << "mute"
                                     << QVariantMap{{"state", "OFF"}, {"muted", true}} << true;

    QTest::newRow("shuffle on") << "media_player" << QStringList{"shuffle"} << "shuffle"
                                << QVariantMap{{"state", "PLAYING"}, {"shuffle", true}} << true;
    QTest::newRow("shuffle off") << "media_player" << QStringList{"shuffle"} << "shuffle"
                                 << QVariantMap{{"state", "PLAYING"}, {"shuffle", false}} << false;

    QTest::newRow("climate heat") << "climate" << power << "" << state("HEAT") << true;
    QTest::newRow("climate auto") << "climate" << power << "" << state("AUTO") << true;
    QTest::newRow("climate off") << "climate" << power << "" << state("OFF") << false;
    QTest::newRow("climate unknown") << "climate" << power << "" << state("UNKNOWN") << false;

    QTest::newRow("remote on") << "remote" << power << "" << state("ON") << true;
    QTest::newRow("remote off") << "remote" << power << "" << state("OFF") << false;
}

void testToggleFeature::isOn() {
    QFETCH(QString, type);
    QFETCH(QStringList, features);
    QFETCH(QString, feature);
    QFETCH(QVariantMap, attributes);
    QFETCH(bool, on);

    QObject* entity = makeEntity(type, features, attributes);
    QVERIFY(entity);
    QCOMPARE(ToggleFeature::isOn(entity, feature), on);
}

void testToggleFeature::command_data() {
    QTest::addColumn<QString>("type");
    QTest::addColumn<QStringList>("features");
    QTest::addColumn<QString>("feature");
    QTest::addColumn<bool>("shownOn");
    QTest::addColumn<QString>("command");

    // the toggle command whatever the state shown
    QTest::newRow("light with toggle, on")
        << "light" << QStringList{"on_off", "toggle"} << "" << true << "light.toggle";
    QTest::newRow("light with toggle, off")
        << "light" << QStringList{"on_off", "toggle"} << "" << false << "light.toggle";
    QTest::newRow("switch with toggle") << "switch" << QStringList{"toggle"} << "" << true << "switch.toggle";

    // without it the state shown decides
    QTest::newRow("switch, on") << "switch" << QStringList{"on_off"} << "" << true << "switch.off";
    QTest::newRow("switch, off or unknown") << "switch" << QStringList{"on_off"} << "" << false << "switch.on";
    QTest::newRow("switch, features not loaded") << "switch" << QStringList() << "" << true << "switch.off";

    QTest::newRow("player with toggle") << "media_player" << QStringList{"on_off", "toggle"} << "" << true
                                        << "media_player.toggle";
    QTest::newRow("player, on") << "media_player" << QStringList{"on_off"} << "" << true << "media_player.off";
    QTest::newRow("player, off") << "media_player" << QStringList{"on_off"} << "" << false << "media_player.on";

    QTest::newRow("mute with mute_toggle") << "media_player" << QStringList{"mute_toggle", "mute", "unmute"} << "mute"
                                           << false << "media_player.mute_toggle";
    QTest::newRow("mute, not muted") << "media_player" << QStringList{"mute", "unmute"} << "mute" << false
                                     << "media_player.mute";
    QTest::newRow("mute, muted") << "media_player" << QStringList{"mute", "unmute"} << "mute" << true
                                 << "media_player.unmute";
    // the toggle feature of the player is its power toggle, not a mute toggle
    QTest::newRow("mute, toggle feature")
        << "media_player" << QStringList{"toggle", "mute", "unmute"} << "mute" << true << "media_player.unmute";

    // a climate device has no toggle command
    QTest::newRow("climate, heating") << "climate" << QStringList{"on_off"} << "" << true << "climate.off";
    QTest::newRow("climate, off") << "climate" << QStringList{"on_off"} << "" << false << "climate.on";

    QTest::newRow("remote with toggle") << "remote" << QStringList{"on_off", "toggle"} << "" << false
                                        << "remote.toggle";
    QTest::newRow("remote, off") << "remote" << QStringList{"on_off"} << "" << false << "remote.on";
    QTest::newRow("remote, on") << "remote" << QStringList{"on_off"} << "" << true << "remote.off";
}

void testToggleFeature::command() {
    QFETCH(QString, type);
    QFETCH(QStringList, features);
    QFETCH(QString, feature);
    QFETCH(bool, shownOn);
    QFETCH(QString, command);

    QObject* entity = makeEntity(type, features);
    QVERIFY(entity);

    const QVariantMap result = ToggleFeature::command(entity, feature, shownOn);
    QCOMPARE(result.value("command").toString(), command);
    QVERIFY(result.value("params").toMap().isEmpty());
}

void testToggleFeature::command_shuffleSendsTheOppositeValue() {
    // the state shown decides, not the attribute: it is still the old one until the entity change arrives
    QObject* player = makeEntity("media_player", {"shuffle"}, {{"state", "PLAYING"}, {"shuffle", false}});

    QVariantMap result = ToggleFeature::command(player, "shuffle", false);
    QCOMPARE(result.value("command").toString(), QStringLiteral("media_player.shuffle"));
    QCOMPARE(result.value("params").toMap(), QVariantMap({{"shuffle", true}}));

    result = ToggleFeature::command(player, "shuffle", true);
    QCOMPARE(result.value("params").toMap(), QVariantMap({{"shuffle", false}}));
}

void testToggleFeature::unsupported_hasNoCommandAndIsOff() {
    QObject* cover = makeEntity("cover", {"open", "close"}, {{"state", "OPEN"}});
    QVERIFY(ToggleFeature::command(cover, "", false).isEmpty());
    QVERIFY(!ToggleFeature::isOn(cover, ""));

    QObject* remote = makeEntity("remote", {"toggle"}, {{"state", "ON"}});
    QVERIFY(ToggleFeature::command(remote, "", true).isEmpty());
    QVERIFY(!ToggleFeature::isOn(remote, ""));

    QObject* light = makeEntity("light", {"on_off", "dim"}, {{"state", "ON"}});
    QVERIFY(ToggleFeature::command(light, "dim", true).isEmpty());

    QVERIFY(ToggleFeature::command(nullptr, "", true).isEmpty());
    QCOMPARE(ToggleFeature::support(nullptr, ""), int(ToggleFeature::Unsupported));
}

void testToggleFeature::reportsState_followsReadableOfASwitch() {
    QVERIFY(ToggleFeature::reportsState(makeEntity("switch", {"on_off"})));
    QVERIFY(!ToggleFeature::reportsState(makeEntity("switch", {"on_off"}, QVariantMap(), {{"readable", false}})));
    QVERIFY(ToggleFeature::reportsState(makeEntity("light", {"on_off"})));
}

QTEST_MAIN(testToggleFeature)

#include "test_toggle_feature.moc"

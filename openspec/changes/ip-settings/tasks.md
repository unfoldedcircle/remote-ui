Five phases, one pull request each. Phase 1 decides two open points before anything is built on
them. Phases 2 and 3 are C++ only; phase 3 needs the structs and the request of phase 2. Phase 4
(shared QML components and the keypad) is file-disjoint from 2 and 3 except `remote-ui.pro` and
the `.qrc` files. Phase 5 needs all of them. Nothing is merged before the core release with the
new fields is fixed: at the earliest firmware 2.16.0 (design.md, Open Questions 1).

## 1. Prototypes and answers

- [x] 1.1 Check whether an existing numeric keypad (a Qt Virtual Keyboard layout, or a keypad
      of this code base) can serve address fields: none fits. Prototype a `numbers` layout in
      the fallback layout folder, selected by `Qt.ImhFormattedNumbersOnly`, on the desktop;
      other fields keep their layout. Recorded in design.md D10.
- [x] 1.2 Check whether the UI's connection receives `network_change`: it does, without a
      subscription request (core-simulator with the new fields); recorded in design.md D5 and
      Open Questions 2.
- [ ] 1.3 The prototype layout of 1.1 on a device (Remote Two or Remote 3): selected for the
      address field, other fields keep their layout.

## 2. Core-API client

- [ ] 2.1 `test/core`: a test of the network configuration parsing with the present payloads of
      `get_config` and `configuration_change`, passing before any change (its target in
      `test/core/CMakeLists.txt`).
- [ ] 2.2 `structs.h`: `cfgWifi` with `ipv4Types`, `ipv4`, `ipv4Apply`, `ipv6Types`, `ipv6Type`,
      `dnsServers`, `ntpServers`, `searchDomains`; `WifiStatus` with the optional `ipv4`.
- [ ] 2.3 `core.cpp`: one parser for the network configuration, used by `get_config`,
      `configuration_change` and the `network_cfg` response; tests for the new fields, missing
      fields (kept, design D4) and unknown values.
- [ ] 2.4 `Api::setNetworkIpCfg` and the signal with `code`, error name, message, `errors[]` and
      the configuration; tests for `200`, `202`, `400` with `errors[]`, `409` and a time-out.
      `onResult` unchanged, its tests still pass.
- [ ] 2.5 `processWifiStatus`: `ipv4`; the `network_change` event (enum, handler, signal; it
      arrives without a subscription, design D5); tests.

## 3. IP settings logic

- [ ] 3.1 `src/config/ipValidation.h/.cpp` with `test/config/test_ip_validation.cpp`: every rule
      of the spec requirements "IPv4 values follow the address rules" and "Advanced page",
      including /8 and /30, /31 and a non-contiguous mask, network and broadcast address, the
      usable range in the message, duplicates, host name labels and 253 characters. Registered
      in `remote-ui.pro` (`HEADERS`, `SOURCES`), the new `test/config/CMakeLists.txt` and
      `test/CMakeLists.txt`.
- [ ] 3.2 `src/config/ipSettings.h/.cpp` (`uc::IpSettings`, QML singleton registered where the
      other singletons are): stored and edited values, `dirty`, `valid`, field errors, the
      request from the difference, the reconnect question, "Use current values", the quick
      picks, list limits with longer stored lists.
- [ ] 3.3 State of a change: `Saving`, `Applying` with the 20 s read, `Applied`, `Failed` with
      the kept request, force, `Busy`, refusals by error name (design D7 to D9).
- [ ] 3.4 `test/config/test_ip_settings.cpp`: the difference for each kind of change (mode only,
      static values, each list, IPv6), the outcome from an event and from the read, a lost
      event, `FAILED` with each reason and an unknown one, force, `ADDRESS_IN_USE`, `BUSY`,
      `errors[]` mapping, a change started elsewhere.
- [ ] 3.5 `Config`: adopts the IP fields from every network configuration; `Wifi`: the `ipv4`
      property, status request after an outcome.

## 4. Shared components and the keypad

- [ ] 4.1 `InputField.qml`: persistent error (design D11); the transient `showError()` behaves
      as before.
- [ ] 4.2 `LoadingScreen.qml`: optional title and message.
- [ ] 4.3 The numeric layout with "Next" and the quick-pick row; registered in
      `resources/qrc/keyboard.qrc`.
- [ ] 4.4 The warning with two actions (design D8): extend the notification or a dialog of the
      page; record the choice in design.md.
- [ ] 4.5 `docs/design-system.md`: persistent field error, numeric keypad, form buttons.

## 5. Pages

- [ ] 5.1 `Wifi.qml`: the "IP settings" row and the sub page loader.
- [ ] 5.2 `IpSettings.qml`: options, values in effect, static form, hints, "Use current
      values", pending notice, "Cancel" and "Save"; registered in `resources/qrc/main.qrc`.
- [ ] 5.3 `IpSettingsDns.qml` and `IpSettingsAdvanced.qml`; registered in `main.qrc`.
- [ ] 5.4 Applying and applied screens, "Not applied", "Apply without checking?", "Reconnect
      WiFi?", address in use at the field.
- [ ] 5.5 Focus chain of every page, BACK and HOME on every layer, focus after removing a list
      entry (`docs/key-navigation.md` check list).
- [ ] 5.6 `resources/translations/en_US.ts`: every text with its translator comment.
- [ ] 5.7 `CHANGELOG.md`, "Unreleased", "Added".

## 6. Verification

- [ ] 6.1 `make test`, `./cpplint.sh`, `./design-check.sh`; `make macos` and `make ucr2` build
      without translation churn; binary size read from the `ucr2` build.
- [ ] 6.2 Desktop (`UC_MODEL=UCR2`, keypad) against a core-simulator with the new fields:
      every page and the d-pad order, the keypad and its picks, each validation message, DHCP
      to Static (`202`, applying, applied) and back, DNS, time server, search domain and IPv6
      (`200`, with and without the reconnect question).
- [ ] 6.3 Device, Remote Two and Remote 3: a real change to a static address and back; a wrong
      gateway (rollback, "Edit", "Apply anyway"); an address in use; a change started in the
      web configurator while the page is open; a restart of the UI during a change; page
      heights and the keypad on both panels.
- [ ] 6.4 `openspec validate ip-settings --strict`.

## Workflow follow-up

- Archive the change after the last pull request is merged.

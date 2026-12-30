## Context

Current state at `d726659`:

- **Network configuration in the client.** `Api::setNetworkCfg` (`core.cpp:795-813`) takes five
  values (Bluetooth, WiFi, Wake on WLAN, band, scan interval) and always sends all of them.
  `Api::getNetworkCfg` (`core.cpp:791-793`) is declared and never called. The `network_cfg`
  response goes to the generic result handler, which keeps the `code` and the message and drops
  the payload (`core.cpp:1697`, `1956-1960`).
- **Parsing.** The network configuration is parsed twice with the same lines: from `get_config`
  (`core.cpp:2597-2612`) and from the `configuration_change` event (`core.cpp:2761-2779`), into
  `cfgWifi` (`structs.h:197-203`). `wifi.ipv4_type` is already read into `cfgWifi::ipv4Type`
  (`core.cpp:2604`, `2770`) and used nowhere: `Config::onNetworkCfgChanged`
  (`config.cpp:1096-1117`) copies the other fields only.
- **Results.** `Api::onResult` (`core.h:327-352`) calls the success function for `200` and `201`
  and the failure function with `code` and message for everything else, so `202` is a failure
  today. The error name of a response (`msg_data.code`) and `errors[]` are not read anywhere.
  A request that got no answer ends as `408` (`core.cpp:1915`). Every network setter of `Config`
  (`config.cpp:663-760`) shows "Error setting …: <message>" as a warning notification.
- **WiFi status.** `Api::processWifiStatus` (`core.cpp:3047-3070`) reads 17 fields, among them
  `ip_address` into `WifiStatus::ipAddress` (`structs.h:328`); no subnet mask, gateway or DNS
  server. `Wifi` (`src/system/wifi.h:143`) exposes `ipAddress` (`wifi.h:146-153`) and sets it
  only for the state `COMPLETED` (`wifi.cpp:128-129`); it is not cleared on a disconnect. The
  status is requested at start (`wifi.cpp:33`), on the `CONNECTED` event (`wifi.cpp:528`) and by
  the pages that show it.
- **Events.** The client handles `wifi_change` (`core.cpp:2317-2322`) and
  `configuration_change`. There is no handler for `network_change` (`enums.h:27-32`).
- **Where the address is shown.** In the details of the current network (`WifiInfo.qml:155-159`)
  and in the web configurator address (`WebConfig.qml:210`, `Profile.qml:453`,
  `onboarding/Finish.qml:134`). The About page shows the MAC address only.
- **Wifi & Bluetooth page.** `Wifi.qml` (328 lines) is a `Settings.Page` with three switch rows
  (`:68`, `:86`, `:105`), the scan interval slider (`:129`), the band `MenuRow` on the Remote 3
  and the desktop (`:163`), two network lists (`:200`, `:213`) and "Delete all networks"
  (`:232`). Every control is sent when it changes.
- **Sub pages.** The settings have three levels; the third is the `thirdPage` loader
  (`Profile.qml:712-718`). One page opens pages below itself: the web view settings, with a
  loader that fills the page (`WebView.qml:383-402`), `openSubPage` (`WebView.qml:122-125`) and
  a `done` signal that returns the focus to the row.
- **Fields.** `InputField.qml` shows an error with a red border and a caption for 2 s
  (`:77-90`, `:184-195`). Forms chain their fields with `navUp` / `navDown` and
  `keyboardFollowsFocus` (`WifiPassword.qml:94-168`, `WifiSetup.qml:184-196`).
- **On-screen keyboard.** 16 layout folders under `src/qml/keyboard/layouts`, each with
  `main.qml`; no numeric layout: `digits.fallback` and `numbers.fallback` are empty marker
  files in ten folders, not listed in `keyboard.qrc`, and the `fallback` folder holds `main`,
  `symbols` and `handwriting` only. No field sets a numeric input hint, a validator or an input
  mask. The design system records typing as touch only (`docs/design-system.md:204-205`).
- **Waiting and asking.** `LoadingScreen.qml` is the full-screen wait (`start`, `stop`,
  `success`, `failure`, `:39-113`), without a text. `ui.createActionableWarningNotification`
  (`uiController.h:177`) takes a title, a message and one action.
- **Connection.** The UI talks to the core on the loopback address (`main.cpp:162-166`), so a
  change of the WiFi address does not close its connection.
- **Tests.** No test covers the parsing of the network configuration or of the WiFi status.
  `testCore` covers `onResult`; `testWifi` the security mapping and the scan list.

## Goals / Non-Goals

**Goals:** the pages and behaviour of proposal.md on both models, with the validation, the form
state and the parsing unit tested.

**Non-Goals:**

- No IP settings per WiFi network: the core stores one configuration for the interface.
- No static IPv6 address and no display of IPv6 addresses: the WiFi status has none.
- No "Reset IP settings": "Automatic (DHCP)" returns the remote to DHCP.
- No longer lists than three DNS servers, two time servers and one search domain. The core
  accepts more; a longer stored list is shown and can be shortened.
- No IP settings in the onboarding and in the dock set-up.
- No change to how the other network settings are sent.
- No warning that an address lies in the router's DHCP range: the remote does not know the
  range.

## Decisions

### D1: The entry is a row on the Wifi & Bluetooth page

A `MenuRow` "IP settings" with the stored mode as value, after the band row, visible while WiFi
is enabled like the network lists. The setting belongs to the interface, so it is not in the
details of a network. The row is shown on both models and also when `ipv4_types` lacks
`STATIC`, because DNS and time servers are offered either way. Alternative: an entry in the
settings menu; rejected, it is a WiFi setting.

### D2: The pages use the loader pattern of the web view settings

`Wifi.qml` gets a sub page loader like `WebView.qml:383-402`; the IP settings page gets the same
loader for "DNS servers" and "Advanced". This is a fourth level, which "Level navigation" of
`settings-menu` now names. Each page is a `Settings.Page` with BACK and HOME. Alternative: one
long page with every setting; rejected, the static form alone is two screens high and the rare
settings would hide the common one.

### D3: Form state and validation are C++

`uc::IpSettings` (`src/config/ipSettings.h/.cpp`), a QML singleton: the stored configuration,
the edited values of the three pages, a `dirty` and a `valid` flag, the error of each field, the
request built from the difference, and the state of a change (`Idle`, `Saving`, `Applying`,
`Applied`, `Failed`). A change that is pending elsewhere (`BUSY`, or `PENDING` in a configuration
change) is a `blocked` flag next to the state, not a state: it can begin and end in any state of
this UI's own change. The rules are free functions in `src/config/ipValidation.h/.cpp`
(parse an address, mask to prefix length, usable range of a subnet, host name) without Qt Quick,
so they are tested alone (ADR 0009, ADR 0012). QML binds to the singleton and holds no rule.
Alternative: validation in QML next to the fields; rejected by ADR 0012.

### D4: The client gets one request for the IP fields and reads its whole answer

- `cfgWifi` gets the new fields; one function parses the network configuration for
  `get_config`, `configuration_change` and the `network_cfg` response, replacing the two copies.
- `Api::setNetworkIpCfg(const QVariantMap &wifi)` sends `set_network_cfg` with `wifi` only. The
  five-value `setNetworkCfg` stays as it is.
- Its answer is delivered with a new signal that carries the request id, `code`, the error name
  (`msg_data.code`), the message, `errors[]` and, for `200` and `202`, the parsed configuration.
  `onResult` is not changed: `202` stays a failure for every other request.
- `IpSettings` adopts the IP fields from every network configuration it receives (the
  configuration of `Api`, `configuration_change` and the `network_cfg` answers), so the entry
  row and the pages follow a change made in the web configurator. `Config` is not changed: the
  IP state stays in one place, and nothing else reads it (implementation, task 3.5).
- Missing fields: `ipv4_apply`, `ipv4_types`, `ipv6_types`, `ipv4_type` and `ipv6_type` keep
  their value when a `configuration_change` lacks them: the core-simulator sends each change
  twice, first without `ipv4_apply` and the capability lists, then complete (task 1.2). The
  server lists and `ipv4` do not: the Core-API schema says that an empty or missing list means
  automatic, and a missing `ipv4` means no stored static configuration (implementation).

Unknown values of `ipv4_type`, `ipv6_type`, `ipv4_apply.state` and `ipv4_apply.error` are kept
as strings and shown by a fallback (ADR 0018): an unknown mode is shown as its name with both
options unselected, an unknown error like `OS_ERROR`.

### D5: The values in effect come from the WiFi status and from network_change

`WifiStatus` gets an optional `ipv4`; `Wifi` exposes it as one property, a `QVariantMap` with
`source`, `address`, `netmask`, `gateway` and the three lists, empty while there is no address
(implementation: a map instead of a `Q_GADGET`, since `structs.h` is not run through moc and
the tests would need it in their build). A handler
for `network_change` takes `ipv4` of an `ONLINE` event and clears it otherwise. `Wifi` also
requests the status when `IpSettings` reports an outcome. The existing `ipAddress` property is
not changed. Alternative: poll the status while the page is open; rejected, the event exists and
polling costs battery.

Verified (task 1.2): the event reaches the UI's connection without a subscription request. The
core subscribes a session that authenticates with the UI's API key (role `remote-ui`) to the
`all` channel; other clients need `subscribe_events` with `network`. Against a core-simulator
with the new fields, a client that authenticates like the UI (`auth` with the token, nothing
else) reported `["all"]` from `get_event_subscriptions` and received `network_change` with
`state: "ONLINE"` and `ipv4` (with `source`) about 0.5 s after each `set_network_cfg`: a DNS
change (`200`), DHCP to Static and back (`202`). No subscription is added.

### D6: Save sends the difference

`IpSettings` compares the edited values with the stored ones and sends only what differs
(spec "Save sends the changed fields"). The static values are sent together as `ipv4` when one
of them changed. This is what lets the core tell a change of the address (answered `202`) from
a change of a server list (answered `200`), and what makes "back to the stored static
configuration" a request with `ipv4_type` alone.

Whether the reconnect question is asked is decided from the same difference: `dns_servers`,
`search_domains` or `ipv6_type` changed, and neither `ipv4_type` nor `ipv4`.

### D7: The outcome is the next state that is not PENDING

After a `202` the singleton keeps the request and goes to `Applying`. The first network
configuration whose `ipv4_apply.state` is present and not `PENDING` is the outcome (one without
`ipv4_apply` is not, see D4); the UI does not compare
time stamps, because the core refuses every other change while one is pending. A single-shot
timer of 20 s sends `get_network_cfg` once when no event arrived; when that answer is still
`PENDING` or fails, the wait ends with the "Not applied" warning of an unknown reason. An
unknown `ipv4_apply.state` is not an outcome either: it is waited out like `PENDING`, and the
20 s read decides (implementation). The
applying screen is `LoadingScreen` with a title and a message, which it gets as optional
properties; it has no cancel action because the core cannot abort a change.

The request is kept in memory only. After a restart of the UI the pages show the stored
configuration and no dialog (the state is `FAILED` or `APPLIED` without a request of this UI).

### D8: Failure and force

`Failed` shows the warning with the reason (spec). "Edit" restores the kept request into the
form. "Apply anyway" and "Use it anyway…" open the same confirmation; confirming sends the kept
request plus `ipv4_force: true`, which the core answers `202` and applies without check and
rollback. The warning needs two actions where the notification component has one.

Decided (task 4.4): a dialog of the IP settings pages, `IpSettingsDialog.qml`, on
`FormDialog`: title, message, an optional value in the value role, and up to two buttons
(secondary left, primary right). It serves "Not applied", "Apply without checking?" (starts
on Cancel, the confirming button is destructive), "Reconnect WiFi?" and the applied screen,
which has no button and closes after 3 s or on any key. The actionable notification is not
extended: it is shared by every notification, and the IP settings are its only user of a
second action. The applied screen follows the address in effect while it is open: with DHCP
the address arrives with `network_change` about 0.5 s after the outcome.

### D9: Refusals are mapped by error name

| Answer                               | Shown                                                    |
| ------------------------------------ | -------------------------------------------------------- |
| `409` `ADDRESS_IN_USE`               | error at the IP address field, "Use it anyway…"          |
| `409` `BUSY`                         | pending notice, controls disabled                        |
| `400` `VALIDATION_ERROR` with fields | error at each named field                                |
| anything else, `408`                 | warning notification with the core's message, form kept |

`errors[].field` is matched as `ipv4.<name>` and `<list>[<index>]`; a name that matches no
field falls to the last row. The UI's own validation runs first, so the third row is the case
where the core is stricter than the UI.

### D10: A numeric layout of the on-screen keyboard

A `numbers` layout in the fallback layout folder (0–9, ".", backspace, "Next", hide) in the
existing style, selected by `Qt.ImhFormattedNumbersOnly` on address fields, registered in
`keyboard.qrc`. The quick picks are a row of the layout that the focused field fills through
`IpSettings`; a pick replaces the text of the overlay's field (`InputContext.inputItem`), and
"Use gateway" is shown for an empty field only. "Next" is a plain `Key` with `Qt.Key_Return`
and the label "Next" (implementation, instead of the `EnterKey` of the prototype, which needs
an `EnterKeyAction` on every field); the overlay passes Return on as OK, which moves to the
field's `nextField`.

Fields and the overlay (implementation): on the IP settings pages the d-pad stops on a field's
frame and OK or a tap opens the overlay; the text input of the page's field never takes the
focus. The overlay is used by no other field of the app (every other `InputField` sets
`moveInput: false`), and on a page that manages its focus (`ButtonNavigation.manageFocus`) it
closed itself again: the page took the focus back to the text input while it still owned the
input, and parked the focus when the overlay took the input at the end of its animation, which
hid the input method and closed the overlay. The overlay now takes the input as soon as it is
visible, before its field takes the focus, and "Next" opens the overlay for the next field
through the field (`openKeyboard()`). When the overlay closes, the field's frame takes the
focus back, so the d-pad continues from there. The limits (three dots, 255) are an input validator on the field, so they hold
for a pasted or programmatic value as well. Typing stays touch only, as the design system
records for every text field; the d-pad moves between the fields. Alternative: the PIN key pad
component; rejected, it is not an input method, so the field overlay, the focus handling and
"Next" would be written a second time.

Checked (task 1.1), nothing existing fits:

- Qt Virtual Keyboard 5.15 maps `Qt.ImhFormattedNumbersOnly` to the layout type `numbers`,
  `Qt.ImhDigitsOnly` to `digits` and `Qt.ImhDialableCharactersOnly` to `dialpad`. It looks for
  `<locale>/<type>.qml`, then, if `<locale>/<type>.fallback` exists, for `fallback/<type>.qml`,
  and otherwise uses `main`, all in the one layout path. The app sets that path to
  `qrc:/keyboard/layouts`, so the built-in layouts of the plugin are never used. They would not
  fit either: `numbers` is a calculator pad (brackets, operators, space), and `digits` takes the
  decimal separator of the locale, a comma in several languages.
- The PIN `KeyPad` (`src/qml/keypad/KeyPad.qml`) is no input method: it builds its own 4-digit
  string with fixed 140 px keys and has no ".", so the field overlay, focus handling and "Next"
  would be written a second time.

Prototype (desktop build, Qt 5.15.19, `en_US`): a `fallback/numbers.qml` registered in
`keyboard.qrc` is selected for a field with `Qt.ImhFormattedNumbersOnly` through the existing
field overlay, which copies the hints; text fields shown before and after keep `en_US/main.qml`.
Findings for the implementation: every locale folder needs a `numbers.fallback` in
`keyboard.qrc` (five folders have none, and the ten existing ones are not registered); the
overlay copies `inputMethodHints` but no validator, so the validator is passed on as well; the
enter key shows a text only with an `EnterKeyAction` on the field, otherwise the style asks for
an icon it does not ship. The layout comes from the application's resources on the desktop and
on the device alike, so the desktop result holds for the device (maintainer, 2026-12-15).

### D11: A field error can stay

`InputField` gets a property for a persistent error next to `showError()`: border and caption
stay while it is set, the 2 s reset applies to `showError()` only. The haptic error is played
when the error appears, not on every validation. A persistent error may take three lines (the
range of usable addresses does not fit in two); the host leaves room for it
(`persistentErrorHeight`).

### D12: Texts

All texts are new entries of `en_US.ts` with translator comments (ADR 0006). Addresses and host
names use the value text style (Space Mono 26), labels and hints the label, help and caption
roles; the error uses `red`. No new colour or size.

## Risks / Trade-offs

Failure modes (the change touches the Core-API event handling, keyboard focus and the qrc
registration):

- [The outcome event is lost] → the 20 s read (D7); the wait always ends.
- [The UI restarts while a change is pending] → the request is gone; the page shows the pending
  notice from the configuration and then the stored values. "Edit" is not offered.
- [A forced static address is wrong] → the remote is unreachable from the network, but the UI
  is on loopback: the user changes the settings on the remote. The confirmation says so.
- [The web configurator starts a change while the form is open] → `PENDING` in a configuration
  change disables the form (spec); a Save in the same moment is refused with `BUSY`.
- [`202` handled as a failure by a shared helper] → the IP request has its own signal (D4);
  `onResult` is untouched and tested.
- [The parser refactoring changes the other network fields] → a unit test with the present
  payloads is written before the two copies are merged.
- [The numeric layout is not selected, or steals the layout of other fields] → shown on the
  desktop prototype (D10); fallback: the main layout with the validator.
- [The keyboard covers the field or the quick picks] → the existing field overlay shows the
  value above the keys; the picks are part of the layout.
- [A new `.qml` or layout missing in a `.qrc`] → fails at runtime only; the tasks list each
  registration and the desktop walk-through opens every page and the keypad.
- [Focus is lost when a list entry is removed] → the focus moves to the entry above, or to "Add"
  for the last one; walked with the keypad.
- [Wake on WLAN or docks break after an address change] → outside the UI; the applied screen
  tells the user that other systems need the new address.

Trade-offs:

- A fourth settings level is one more BACK press; it keeps the common page short.
- The form deviates from "every setting applies at once" (ADR 0024).
- A user without touch cannot type an address, as in every text field today.

Resource impact:

- One single-shot 20 s timer per address change; no polling, no animation beyond the existing
  loading screen. CPU and battery: negligible, not measured.
- Memory: one singleton with a few strings; the pages are loaded on demand and released on
  BACK.
- Binary: four QML pages, one keyboard layout and two C++ units; expected well below 100 kB,
  to be read from the `make ucr2` build.
- Input-to-request latency and frame rate: no change to existing paths.

## Migration Plan

Nothing is migrated: the UI stores no IP setting. Against a core without the new fields the row
would show an empty mode; UI and core ship in one firmware release (ADR 0005), so the
implementation is merged when the core release is fixed.

Verification:

- Unit tests: validation, form difference, state machine, parsing.
- Desktop (`UC_MODEL=UCR2`, single window, keypad) against a core-simulator with the new
  fields: every page, the d-pad order, the keypad, validation, `200` and `202` with the applying
  and applied screens. The simulator reports the host's values with DHCP and the stored ones
  with Static, and never fails a change.
- Device, both models: a real change to a static address and back, a wrong gateway (rollback,
  "Edit", "Apply anyway"), an address in use, a change started in the web configurator, the
  keypad on the panel, the page heights (800 and 854 px).

Rollback: revert the pull requests; the core keeps working with the other clients.

## Open Questions

1. **Core release.** The Core-API fields are not in a released core (AGENTS.md, "Ask First").
   The firmware release is not decided: not 2.15.0, at the earliest 2.16.0 (maintainer,
   2026-12-15). The implementation is merged when the release is fixed.
2. **`network_change` for the UI.** Answered (maintainer, 2026-12-15) and verified against a
   core-simulator with the new fields (task 1.2): the UI's connection receives the event without
   a subscription request (D5).
3. **Numeric layout.** Answered (task 1.1): no existing keypad fits, neither a Qt Virtual
   Keyboard layout nor the PIN key pad; the layout of D10 is built. The desktop prototype
   selects it for `Qt.ImhFormattedNumbersOnly` and leaves other fields alone. No separate
   device check: the layout is compiled into the application on both.
4. **`device-configuration`, "Settings are written through the core and applied on success".**
   Decided (maintainer, 2026-12-15): this change splits the requirement. The list of settings
   that share a command moves into two requirements of its own ("… are sent with their
   siblings"); the rest stays and names the IP settings with their `202` as the exception.
5. **"Use it anyway…"** after `ADDRESS_IN_USE`. Decided (maintainer, 2026-12-15): it is
   offered. It helps where an access point answers for other addresses, and it leads to the
   same confirmation as "Apply anyway".
6. **Entry row on the Remote Two.** Decided: the row follows "Active WiFi scanning", the
   position it has on the Remote 3 without the band row.

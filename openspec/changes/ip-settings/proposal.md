## Why

The remote takes its IP address from the DHCP server of the WiFi network and offers no other way.
Users who address the remote from other systems (integrations on another host, home automation,
the REST API), who run a network without DHCP, or who need other DNS or time servers than the
router announces, cannot set that up. The address the remote uses is shown only in the details of
the current network.

## What Changes

- A new row "IP settings" on the "Wifi & Bluetooth" settings page shows the current mode (DHCP or
  Static) and opens a new page.
- The "IP settings" page shows the mode as two options, "Automatic (DHCP)" and "Static IPv4", and
  below them the values in effect: IP address, subnet mask, gateway and DNS servers. A stored
  static configuration that is not active is named on the Static option.
- Selecting "Static IPv4" opens a form: IP address, subnet mask, gateway and one to three DNS
  servers, with "Use current values" to take over what the remote uses now. Nothing is sent
  before "Save".
- Address fields get a numeric on-screen keypad with quick picks for the common subnet masks, the
  usual gateway address and "Use gateway" for the DNS server.
- Values are checked at the field; the error stays until the value is valid.
- A "DNS servers" page sets manual DNS servers while DHCP is used. An "Advanced" page sets up to
  two time servers, one search domain and switches IPv6 off.
- A change of the address is applied by the core after it answered. The UI shows "Applying IP
  settings" until the core reports the outcome, then the new address, or why the change was not
  applied. A change the core rolled back can be edited or, after a warning, applied without the
  check.
- An address another device uses is refused by the core and shown at the address field.
- The UI reads the IPv4 configuration in effect from the WiFi status.

The settings apply to the remote on every saved WiFi network, not to a single network.

## Capabilities

### New Capabilities

- `network-ip-settings`: the IP settings of the WiFi interface on the remote: entry row, the
  pages, the static form with its keypad and validation, saving, following an address change,
  failure and force, refusals.

### Modified Capabilities

- `wifi`: the WiFi status carries the IPv4 configuration in effect (new requirement; "WiFi
  status" is unchanged).
- `settings-menu`: "Level navigation" (the IP settings page opens pages of its own) and
  "Immediate application of settings" (the IP settings pages are saved with "Save").
- `device-configuration`: "Settings are written through the core and applied on success" names
  the IP settings and their `202` answer as the exception. Its list of settings that share a
  core command moves into two requirements of its own ("… are sent with their siblings"),
  unchanged in content.

## Impact

- Hardware models: Remote Two and Remote 3 alike (ADR 0008).
- Core-API, all in the WebSocket API of a remote-core release that is **not published yet**; the
  firmware version is open (design.md, Open Questions):
  - `get_network_cfg`, `set_network_cfg` and `configuration_change` with the new fields of
    `wifi`: `ipv4_types`, `ipv4_type`, `ipv4` (`address`, `netmask`, `gateway`), `ipv4_apply`
    (`state`, `error`, `updated_at`), `ipv6_types`, `ipv6_type`, `dns_servers`, `ntp_servers`,
    `search_domains`, and the write-only `ipv4_force`.
  - `set_network_cfg` answers `202` for a change of the address configuration, and refuses with
    `409` `ADDRESS_IN_USE`, `409` `BUSY`, `422` `NOT_SUPPORTED` and `400` `VALIDATION_ERROR`
    (`errors[].field`).
  - `get_wifi_status` and the `network_change` event with `ipv4` (`source`, `address`,
    `netmask`, `gateway`, `dns_servers`, `search_domains`, `ntp_servers`).
- Code: the Core-API client (`src/core/`), `src/config/`, `src/system/wifi.*`, a new IP settings
  controller with its validation, new QML pages under `src/qml/settings/settings/`, a numeric
  keyboard layout, `InputField.qml`, `LoadingScreen.qml`, `remote-ui.pro`, `main.qrc`,
  `keyboard.qrc`, `en_US.ts`.
- Tests: new unit tests for the validation, the form state and the parsing of the new fields.
- Docs: `CHANGELOG.md`, `docs/design-system.md` (persistent field error, numeric keypad),
  `docs/key-navigation.md` if the form needs a new rule. New ADR 0024.
- Third-party code and assets: none.

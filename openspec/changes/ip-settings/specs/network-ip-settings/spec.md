## Purpose

The IP settings of the WiFi interface on the remote: choosing between DHCP and a static IPv4
address, DNS servers, time servers, a search domain and IPv6, and following a change of the
address until the core reports its outcome.

## ADDED Requirements

### Requirement: IP settings row on the Wifi & Bluetooth page

The "Wifi & Bluetooth" page SHALL show a row "IP settings" after the "WiFi band" row (on the
Remote Two, where there is no band row, after "Active WiFi scanning"), while WiFi is enabled. The
row SHALL show the stored mode, "DHCP" or "Static", and SHALL open the IP settings page by tap or
DPAD_MIDDLE.

#### Scenario: Row opens the page

- **WHEN** the user selects "IP settings" with the d-pad and presses DPAD_MIDDLE
- **THEN** the IP settings page opens and takes the input

#### Scenario: Back from the page

- **WHEN** the user presses BACK on the IP settings page
- **THEN** the "Wifi & Bluetooth" page is shown with "IP settings" selected

### Requirement: The IP settings page shows the mode and the values in effect

The page SHALL show the mode as two options, "Automatic (DHCP)" and "Static IPv4", with the
stored mode selected, and below them the IPv4 values in effect, read-only: IP address, subnet
mask, gateway and DNS servers, headed by their source ("from DHCP" or "static"). It SHALL offer
the rows "DNS servers" and "Advanced" and SHALL state that the settings apply to the remote on
every saved WiFi network.

#### Scenario: DHCP

- **WHEN** the mode is DHCP and the remote uses `192.168.2.57`
- **THEN** "Automatic (DHCP)" is selected and "IP address 192.168.2.57" is listed under "Current
  values · from DHCP"

#### Scenario: No address

- **WHEN** the WiFi status carries no IPv4 configuration
- **THEN** the page reads "No IPv4 address. The remote is not connected to a WiFi network." in
  place of the values

### Requirement: A stored static configuration is shown while DHCP is active

While the mode is DHCP and the core holds a static configuration, the "Static IPv4" option SHALL
name it as saved and not active. Selecting the option SHALL open the form filled with it.

#### Scenario: Back on DHCP

- **WHEN** the mode is DHCP and the stored static address is `192.168.2.34`
- **THEN** the Static option reads "Saved: 192.168.2.34 · not active"

### Requirement: Static is disabled when the remote cannot apply it

When `ipv4_types` of the network configuration does not contain `STATIC`, the "Static IPv4"
option SHALL be shown disabled with "Not available on this device" and SHALL NOT be selectable.
The "DNS servers" and "Advanced" rows SHALL stay available.

#### Scenario: Static not offered

- **WHEN** `ipv4_types` is `["DHCP"]`
- **THEN** the d-pad skips the Static option and a tap on it does nothing

### Requirement: The static form is saved as a whole

Selecting "Static IPv4" SHALL show the form: IP address, subnet mask, gateway, one to three DNS
servers, "Cancel" and "Save". Nothing SHALL be sent before "Save". Above the fields the page
SHALL say that Static applies to IPv4 only and that the address should be outside the router's
DHCP range or reserved there. "Cancel" and BACK SHALL discard the changes.

#### Scenario: Static selected

- **WHEN** the user selects "Static IPv4" while the mode is DHCP
- **THEN** the form is shown and no request is sent

#### Scenario: Cancel

- **WHEN** the user changed a field and chooses "Cancel"
- **THEN** the page shows the stored configuration again and no request is sent

### Requirement: The form can take over the values in effect

While the remote has an IPv4 configuration, the form SHALL offer "Use current values", which
names the values it fills in and copies the address, subnet mask, gateway and the first DNS
server in effect into the fields.

#### Scenario: Make the DHCP address permanent

- **WHEN** the remote uses `192.168.2.57` / `255.255.255.0` with gateway and DNS server
  `192.168.2.1`, and the user chooses "Use current values"
- **THEN** the four fields hold these values and Save is enabled

### Requirement: Address fields use a numeric keypad

A field for an IPv4 address SHALL open an on-screen keypad with the digits, ".", backspace,
"Next" and hide, and SHALL show the field above the keys. A fourth dot and a number above 255
SHALL NOT be accepted. "Next" SHALL move to the next field of the form. Like every on-screen
keyboard the keypad is operated by touch.

#### Scenario: Octet above 255

- **WHEN** the field holds `192.168.2.25` and the user taps "6"
- **THEN** the field still holds `192.168.2.25`

#### Scenario: Next

- **WHEN** the user taps "Next" in the IP address field
- **THEN** the subnet mask field is edited

### Requirement: The keypad offers quick picks

Above the keys the keypad SHALL offer: for the subnet mask `255.255.255.0`, `255.255.0.0` and
`255.0.0.0`; for the gateway the first address of the subnet, once address and mask are valid;
for an empty DNS server field "Use gateway", once the gateway is valid. A pick SHALL replace the
field's value.

#### Scenario: Mask pick

- **WHEN** the user edits the subnet mask and taps "255.255.255.0 · /24"
- **THEN** the field holds `255.255.255.0`

### Requirement: Values are checked at the field

A field SHALL be checked when it is left and all fields on "Save". An invalid field SHALL show a
red border and a message below it until its value is valid. "Save" SHALL be disabled while a
field is invalid or nothing has changed. With Static, the address, the subnet mask, the gateway
and at least one DNS server SHALL be required.

#### Scenario: Error stays

- **WHEN** the user leaves the IP address field with `192.168.2.0` and mask `255.255.255.0`
- **THEN** the field shows "This is the network address of the subnet. Use 192.168.2.1 to
  192.168.2.254." until the value is changed, and Save is disabled

#### Scenario: Nothing changed

- **WHEN** the form equals the stored configuration
- **THEN** Save is disabled

### Requirement: IPv4 values follow the address rules

The form SHALL apply these rules:

- Every address: four numbers from 0 to 255 separated by dots.
- Subnet mask: contiguous, `255.0.0.0` to `255.255.255.252`.
- IP address: not the network or broadcast address of its subnet; not in `0.x`, `127.x`,
  `169.254.x` or `224.x` and above.
- Gateway: in the subnet of the IP address, different from it, not the network or broadcast
  address.
- DNS servers: no duplicates.

#### Scenario: Gateway outside the subnet

- **WHEN** the address is `192.168.2.34` / `255.255.255.0` and the gateway is `192.168.3.1`
- **THEN** the gateway field shows "Must be in the subnet of the IP address: 192.168.2.1 to
  192.168.2.254."

#### Scenario: Duplicate DNS server

- **WHEN** the second DNS server equals the first
- **THEN** the second field shows "This DNS server is already in the list."

### Requirement: DNS servers page

The "DNS servers" page SHALL offer a switch "Automatic" and, while it is off, a list of one to
three IPv4 addresses in order of preference, each removable, with "Add DNS server" while fewer
than three are entered. Automatic SHALL be saved as an empty list. With the mode Static the
switch SHALL be off and disabled, and the list is the one of the static form. The page has
"Cancel" and "Save".

#### Scenario: Manual DNS with DHCP

- **WHEN** the mode is DHCP, the user turns "Automatic" off, enters `9.9.9.9` and saves
- **THEN** `dns_servers: ["9.9.9.9"]` is sent and the "DNS servers" row reads "Manual (1)"

#### Scenario: Static

- **WHEN** the mode is Static
- **THEN** the "Automatic" switch is off and cannot be changed

### Requirement: Advanced page

The "Advanced" page SHALL offer up to two time servers, each an IPv4 address or a host name, one
optional search domain, and a switch "IPv6" (on is `AUTO`, off is `OFF`), with "Cancel" and
"Save". When `ipv6_types` does not contain `OFF`, the switch SHALL be replaced by the read-only
value "Automatic". A host name SHALL consist of letters, digits, "-" and "." in labels that do
not start or end with "-", at most 253 characters.

#### Scenario: Invalid host name

- **WHEN** the user enters the time server `ntp.example_lan`
- **THEN** the field shows "Use letters, digits, “-” and “.” only." and Save is disabled

#### Scenario: IPv6 cannot be switched off

- **WHEN** `ipv6_types` is `["AUTO"]`
- **THEN** the page shows "IPv6 Automatic" without a switch

### Requirement: Longer stored lists are kept

A list of time servers or search domains that is longer than the page offers SHALL be shown in
full. Its entries can be changed and removed, and none can be added until the list is shorter
than the limit of the page.

#### Scenario: Four time servers stored

- **WHEN** the core reports four time servers
- **THEN** the Advanced page lists all four and offers no "Add time server"

### Requirement: Save sends the changed fields

"Save" SHALL send one `set_network_cfg` request that contains only `wifi` with the IP fields
that differ from the stored configuration. Switching to a mode whose values are already stored
SHALL send only `ipv4_type`.

#### Scenario: Only a DNS server changed

- **WHEN** the user changes the second DNS server and saves
- **THEN** the request contains `wifi.dns_servers` and no other field

#### Scenario: Back to the stored static configuration

- **WHEN** the mode is DHCP, a static configuration is stored, and the user selects "Static
  IPv4" and saves without changing a value
- **THEN** the request contains `wifi.ipv4_type: "STATIC"` only

### Requirement: A change that reconnects WiFi is confirmed first

Before saving a change of the DNS servers, the search domain or IPv6 that does not change the
address configuration, the UI SHALL ask "Reconnect WiFi?" and say that saving briefly reconnects
WiFi. The request SHALL be sent only after the confirmation. A change of the time servers alone
SHALL NOT ask.

#### Scenario: DNS change cancelled

- **WHEN** the user saves a changed DNS server and cancels the question
- **THEN** no request is sent and the page keeps the entered values

### Requirement: A change answered with 200 is shown at once

When the core answers `200`, the UI SHALL adopt the configuration of the response and show the
IP settings page with it, without an applying screen.

#### Scenario: Time server saved

- **WHEN** the user saves a new time server and the core answers `200`
- **THEN** the IP settings page is shown with the stored values

### Requirement: A change answered with 202 shows an applying screen

When the core answers `202`, the UI SHALL show a full-screen "Applying IP settings" wait that
says what is checked and that it takes up to 10 seconds, without a cancel action, until a
`configuration_change` reports `wifi.ipv4_apply.state` other than `PENDING`. If none arrives
within 20 s, the UI SHALL read the network configuration once and use its state.

#### Scenario: Static address saved

- **WHEN** the user saves the static address `192.168.2.34` with gateway `192.168.2.1` and the
  core answers `202`
- **THEN** the screen reads "Applying IP settings" and "Checking that the gateway 192.168.2.1
  answers from 192.168.2.34."

#### Scenario: No event

- **WHEN** no configuration change arrived 20 s after the `202`
- **THEN** `get_network_cfg` is sent and its `ipv4_apply` decides what is shown

### Requirement: An applied change names the new address

For the state `APPLIED` the UI SHALL show a success screen with the mode and the address in
effect, and SHALL say that whatever used the old address needs the new one, with the address of
the web configurator. The screen SHALL close after 3 s or on any key and return to the IP
settings page.

#### Scenario: Static address applied

- **WHEN** the outcome is `APPLIED` for the static address `192.168.2.34` and the remote used
  `192.168.2.57` before
- **THEN** the screen reads "Static IP active", "192.168.2.34", and names the old address
  `192.168.2.57`

### Requirement: A change that was not applied is explained

For the state `FAILED` the UI SHALL show a warning "Not applied" that names the reason by
`ipv4_apply.error` (`GATEWAY_UNREACHABLE`, `ADDRESS_NOT_CONFIGURED`, `OS_ERROR`), says that the
previous settings are active again, and offers "Edit", which has the initial focus and returns
to the form with the values of the failed request. An unknown reason SHALL be shown like
`OS_ERROR`.

#### Scenario: Gateway did not answer

- **WHEN** the outcome is `FAILED` with `GATEWAY_UNREACHABLE`
- **THEN** the warning reads that the gateway did not answer from the requested address

#### Scenario: Edit

- **WHEN** the user chooses "Edit"
- **THEN** the form shows the values of the failed request and Save is enabled

### Requirement: A change can be applied without the check after a warning

For `GATEWAY_UNREACHABLE` and `ADDRESS_NOT_CONFIGURED` the warning SHALL also offer "Apply
anyway"; for `OS_ERROR` it SHALL NOT. "Apply anyway" SHALL ask "Apply without checking?" with
the consequence; only its confirmation repeats the request with `ipv4_force: true`. The form
itself SHALL have no force control.

#### Scenario: Confirmed

- **WHEN** the user chooses "Apply anyway" and confirms
- **THEN** the same request is sent with `wifi.ipv4_force: true`

#### Scenario: Cancelled

- **WHEN** the user cancels "Apply without checking?"
- **THEN** no request is sent and the "Not applied" warning is shown again

#### Scenario: System error

- **WHEN** the reason is `OS_ERROR`
- **THEN** only "Edit" is offered, with the advice to create a support bundle if it happens
  again

### Requirement: An address in use is shown at the field

When the core refuses with `409` `ADDRESS_IN_USE`, the form SHALL stay with its values and show
at the IP address field that another device on the network uses the address, with an action
"Use it anyway…" that leads to "Apply without checking?". No applying screen SHALL be shown.

#### Scenario: Address in use

- **WHEN** the user saves `192.168.2.34` and the core answers `409` `ADDRESS_IN_USE`
- **THEN** the IP address field reads "Another device on this network already uses
  192.168.2.34." and the form keeps its values

### Requirement: A change pending elsewhere blocks the pages

While the network configuration reports `ipv4_apply.state: PENDING` for a change this UI did not
start, and after a refusal with `409` `BUSY`, the IP settings pages SHALL show a notice that a
change of the IP settings is being applied, and the mode options and "Save" SHALL be disabled.
When a configuration change reports another state, the notice SHALL clear and the pages show the
stored configuration.

#### Scenario: Change started in the web configurator

- **WHEN** the IP settings page is open and a configuration change reports `PENDING`
- **THEN** the notice is shown and Save is disabled

### Requirement: Other refusals keep the form

A `400` `VALIDATION_ERROR` whose `errors[]` name a field (`ipv4.address`, `ipv4.netmask`,
`ipv4.gateway`, a list entry such as `dns_servers[1]`) SHALL be shown at that field. Every other
refusal, including `422` `NOT_SUPPORTED` and a request that timed out, SHALL show a warning
notification with the core's message. The form SHALL keep its values.

#### Scenario: The core rejects a value

- **WHEN** the core answers `400` `VALIDATION_ERROR` with an error for `dns_servers[1]`
- **THEN** the second DNS server field shows the error and the form keeps its values

### Requirement: The IP settings pages are operated with the d-pad

On every IP settings page the options, rows, fields, switches, list actions and buttons SHALL be
reachable with DPAD_UP and DPAD_DOWN in their order on the page, and "Cancel" and "Save" with
DPAD_LEFT and DPAD_RIGHT. A disabled control SHALL be skipped. HOME SHALL close the settings
without saving.

#### Scenario: Whole form by d-pad

- **WHEN** the d-pad walks the static form from the top
- **THEN** the two options, "Use current values", the three address fields, the DNS servers,
  "Add DNS server", "Cancel" and "Save" are reached in this order

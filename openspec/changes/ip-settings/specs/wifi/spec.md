## ADDED Requirements

### Requirement: IPv4 configuration in effect

From `ipv4` of the WiFi status and of a `network_change` event the UI SHALL keep the IPv4
configuration in effect: its source (DHCP or static), address, subnet mask, gateway, DNS
servers, search domains and time servers. A status or an `ONLINE` event without `ipv4`, and
every state other than `ONLINE`, SHALL clear it. The UI SHALL request the WiFi status again
when the core reports the outcome of a change of the IP settings.

#### Scenario: Status with a DHCP lease

- **WHEN** the status carries `ipv4` with `source: "DHCP"`, `address: "192.168.2.57"` and
  `netmask: "255.255.255.0"`
- **THEN** the configuration in effect is `192.168.2.57` / `255.255.255.0` from DHCP

#### Scenario: No address

- **WHEN** the status carries no `ipv4`
- **THEN** the UI has no IPv4 configuration in effect

#### Scenario: New lease after a change

- **WHEN** a `network_change` event with `state: "ONLINE"` carries another address than the one
  kept
- **THEN** the pages that show the configuration in effect show the new address

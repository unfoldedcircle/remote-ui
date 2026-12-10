## MODIFIED Requirements

### Requirement: Bulk load of configured entities
On every successful authentication, and whenever the core signals that the entities have to be reloaded, the UI SHALL load all configured entities with `get_entities` pages of 100, starting at page 1 and requesting the next page only after the previous one arrived. The page count SHALL be the total `count` of the latest answer divided by the page size of the request (100), rounded up, and at least 1; the `limit` field of an answer holds the number of items in that page and SHALL NOT be used as the page size. The next page SHALL be requested only while the page just received is below the page count and contained at least one entity: the last page and an empty page both end the load, so no page past the end of the list is requested and the load ends after a bounded number of requests on every platform. An entity already known SHALL be updated in place (as for an entity change) instead of being recreated. After the last page every locally known entity that was not in any page SHALL be removed as if the core had deleted it, and the "all entities loaded" signal SHALL start loading the profile and its pages. Starting a new load or losing the connection SHALL invalidate a running load: pages and errors arriving for it are ignored and it removes nothing. A page that fails with a code other than a rejection (400, 401, 403, 422, 501), e.g. the request timeout of a core that is still starting, SHALL be requested again after 2 s, at most 3 times. A page that still fails, or is rejected, SHALL end the load without removing any entity, and the profile SHALL still be loaded.

#### Scenario: 250 configured entities
- **WHEN** the core reports a count of 250 for pages of 100
- **THEN** pages 1, 2 and 3 are requested one after another and the profile is loaded after page 3

#### Scenario: Entity deleted while disconnected
- **WHEN** an entity was deleted in the Web Configurator while the remote was offline and the remote reconnects
- **THEN** after the last page the entity disappears from the UI

#### Scenario: Connection lost during the load
- **WHEN** the connection drops after page 1 and the pages of the old load still arrive
- **THEN** they are ignored and a new load starts from page 1 after the next authentication

#### Scenario: Page request times out
- **WHEN** the request for page 3 times out because the core was just started, and the next request for it is answered
- **THEN** page 3 is requested again after 2 s, its entities are loaded and the load goes on with page 4

#### Scenario: Page request fails
- **WHEN** page 2 is answered with an error, or still fails after it was requested again 3 times
- **THEN** no further page is requested, no entity is removed and the profile is loaded anyway

#### Scenario: Short last page
- **WHEN** the core reports a count of 369 and page 4 carries 69 entities with `limit` 69
- **THEN** the page count stays 4, no page 5 is requested and the profile is loaded after page 4

#### Scenario: Empty page before the reported end
- **WHEN** entities are deleted while the load runs and page 3 of a reported count of 250 carries no entity
- **THEN** no further page is requested and the load completes as after the last page

#### Scenario: No configured entities
- **WHEN** the core answers page 1 with a count of 0 and no entity
- **THEN** no page 2 is requested and the profile is loaded

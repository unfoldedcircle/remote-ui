## ADDED Requirements

### Requirement: Controls follow the features
The controls of the media widget and of the media player detail screens that depend on a feature SHALL follow the features of the entity while they are shown: the shuffle, repeat, browse and sources buttons, the progress area and the seek slider. The search button and the play buttons of the media browser SHALL follow them as well. Opening the activity or the screen again SHALL NOT be needed.

#### Scenario: Shuffle and repeat no longer supported
- **WHEN** a media widget or media player screen shows the shuffle and repeat buttons, and the core reports features without `shuffle` and `repeat`
- **THEN** both buttons disappear and the other controls stay

#### Scenario: Shuffle and repeat supported again
- **WHEN** the core then reports features with `shuffle` and `repeat`
- **THEN** both buttons are shown again

#### Scenario: Last button of the media widget removed
- **WHEN** the features no longer contain any that shows a button in the controls row of the media widget
- **THEN** the row disappears and the artwork takes its height

#### Scenario: Seeking no longer supported
- **WHEN** the core reports features with `media_duration` and `media_position`, but without `seek`
- **THEN** the progress stays visible and the slider cannot be moved

### Requirement: Media search follows the features
When the entity loses the `search_media` feature while the media browser is in search mode, the browser SHALL leave search mode as with the ✕: the keyboard is hidden, the term is cleared and the root is reloaded, or the browser closes if the entity has no `browse_media` either. A search SHALL NOT be sent without the `search_media` feature, neither the one still waiting for the end of the typing nor the "Retry" of an earlier error.

#### Scenario: Search no longer supported
- **WHEN** the user has typed a term and the core reports features with `browse_media`, but without `search_media`
- **THEN** the browser shows the root, the keyboard is hidden and no further `search_media` is sent

#### Scenario: Neither search nor browsing supported
- **WHEN** the browser is in search mode and the core reports features without `search_media` and `browse_media`
- **THEN** the browser closes

### Requirement: Media browser of a player that can only be searched
For an entity with the `search_media` feature, but without `browse_media`, the media browser SHALL open in search mode, with the search field focused and the on-screen keyboard up, instead of requesting the root. Leaving search mode SHALL close the browser. BACK hides the keyboard first, as in any search.

#### Scenario: Browser opened
- **WHEN** the media browser of a player with `search_media` and without `browse_media` is opened
- **THEN** it shows the search field with the keyboard up, and no `browse_media` is sent

#### Scenario: Search left
- **WHEN** the user then taps the ✕ of the search, or presses BACK twice
- **THEN** the keyboard is hidden, the browser closes and no `browse_media` is sent

## MODIFIED Requirements

### Requirement: Media search
When the entity has the `search_media` feature a magnifier at the root SHALL switch to search mode: a search field with the on-screen keyboard, and filter chips for each class in `search_media_classes` (translated labels, e.g. "TV Show"). Typing SHALL run `search_media` with `query`, `paging` {limit 20, page 1} and `filter.media_classes` (when chips are selected) 800 ms after the last keystroke; DPAD_MIDDLE SHALL run it immediately and hide the keyboard (the embedded keyboard layouts have no Enter key, so the "Search" key label the field declares is never drawn). Blank queries SHALL be ignored. Toggling a chip SHALL re-run the search at once. A small spinner above the list SHALL indicate a running search instead of the full-screen indicator. The answer to an older search SHALL be dropped when a newer one was sent. DPAD_UP/DOWN SHALL do nothing while the keyboard is up. Tapping below the field SHALL hide the keyboard without acting on the list. The ✕ in the header, or BACK in search mode, SHALL leave search mode, clear the term and reload the root; without the `browse_media` feature the browser SHALL close instead.

#### Scenario: Debounced search
- **WHEN** the user types "beat" and pauses 800 ms
- **THEN** one `search_media` request with `query` "beat" is sent and the keyboard stays open

#### Scenario: Late answer to an older term
- **WHEN** the answer to "bea" arrives after the request for "beat" was sent
- **THEN** it is discarded and the list waits for the "beat" answer

#### Scenario: Class filter
- **WHEN** the user selects the "Album" chip
- **THEN** the search is re-run with `filter.media_classes` = ["album"]

### Requirement: Coverflow view
At the root of the browser (outside album/playlist containers) a toggle SHALL switch between the list and a coverflow of the artwork. The initial mode on each opening SHALL follow the setting "Coverflow in media browser" (default off). In coverflow, tapping the front item opens or plays it, tapping a peeking item brings it to the front, and the title and subtitle of the front item are shown below; reaching the last item loads the next page. Search results SHALL always be shown as a list.

#### Scenario: Default coverflow
- **WHEN** "Coverflow in media browser" is on and the browser is opened
- **THEN** the root is shown as coverflow

#### Scenario: Search with the coverflow on
- **WHEN** the root is shown as coverflow and the user searches
- **THEN** the results are shown as a list, and the coverflow is shown again when the search is left

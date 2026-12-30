## ADDED Requirements

### Requirement: Volume of the spoken answer
A spoken answer SHALL play at the speech volume of the core's configuration (device-configuration, "Speech and web page
volume"), a linear factor of the setting / 100 that the player gets when the answer starts; 0 is silent. A change SHALL
apply to the next answer. The sound effects of a voice session SHALL keep the sound effects volume.

#### Scenario: Volume of an answer
- **WHEN** the speech volume is 40 and a spoken answer arrives
- **THEN** the player starts with the volume 40

#### Scenario: Silent
- **WHEN** the speech volume is 0
- **THEN** the answer plays silently and the overlay closes when it ends

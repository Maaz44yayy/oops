# OtoDecks - Setup Instructions

## New Files to Add to Your Project
Place ALL these files in your `Source/` folder, replacing existing ones:

- CMakeLists.txt         → project root (replaces old one)
- DJAudioPlayer.h/.cpp   → replaces existing
- DeckGUI.h/.cpp         → replaces existing
- WaveformDisplay.h/.cpp → replaces existing
- MainComponent.h/.cpp   → replaces existing
- Main.cpp               → unchanged
- EQComponent.h/.cpp     → NEW - add to Source/
- PlaylistComponent.h/.cpp → NEW - add to Source/

## CMakeLists.txt Changes
- Added `juce::juce_dsp` to target_link_libraries (required for EQ)
- Added `PlaylistComponent.cpp` and `EQComponent.cpp` to target_sources

## Features Implemented

### R2 - Music Library
- Add multiple tracks via "Add Tracks" button
- Displays title and duration in a table
- Load to Deck 1 or Deck 2 via D1/D2 buttons
- Remove tracks via X button
- Search/filter bar
- Persists to: ~/Documents/OtoDecks_Library.xml

### R3 - Hot Cues (8 per deck)
- Click an unset cue button to assign it at the current playback position
- Click a set cue button to jump back to that position
- "Clear All Cues" button resets all cues for that deck
- Persists to: ~/Documents/OtoDecks_HotCues.xml (per track, per deck)

### R4 - 3-Band EQ
- Low shelf filter at 300 Hz
- Peak filter at 1000 Hz (mid)
- High shelf filter at 5000 Hz
- Range: -24 dB to +24 dB per band
- Persists to: ~/Documents/OtoDecks_EQ.xml

### R5 - BPM
- Onset flux-based BPM detection runs on file load
- Displayed in the deck header as "BPM: 128.0"
- Detection analyses first 60 seconds at 22050 Hz

## Persistence Files (stored in ~/Documents/)
- OtoDecks_Library.xml   - playlist
- OtoDecks_HotCues.xml   - hot cues per track
- OtoDecks_EQ.xml        - EQ settings per deck

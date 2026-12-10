# Venue Simulator (v0.1)

A VST3 plugin for Ableton. Pick a venue, see it, and hear your track as if it's
playing there: through a big PA, in that room, from where you're standing.

## What's inside

| Control | What it does |
|---|---|
| **Venue** | Concrete Warehouse, Industrial Hall, Basement Club, Festival Main Stage |
| **Where you're standing** | Front of PA (punchy) / Middle of crowd / Back or bar (washy, dull) |
| **Crowd** | Empty to rammed. More people means less reverb and softer highs |
| **PA Drive** | How hard the sound system is pushed (saturation and squash) |
| **Mix** | 100% = full venue. Lower it to blend in your dry track |
| **Output** | Volume trim |

The room sounds are rough, synthetic estimates of each kind of space. They are
not recordings of real venues.

## Get the plugin (no coding needed)

1. Make a free account at github.com and sign in.
2. Click **+** (top right) > **New repository**. Name it `venue-simulator` and
   click **Create repository**.
3. On the new page, click **uploading an existing file**.
4. Unzip this project on your PC. Open the `VenueSim` folder, select
   **everything inside it** (including the `.github` folder) and drag it into
   the GitHub page. Click **Commit changes**.
5. Click the **Actions** tab. A build called "Build plugin" starts on its own and
   takes about 10 to 15 minutes. Wait for the green tick.
6. Click the finished build. At the bottom, under **Artifacts**, download
   **Venue-Simulator-VST3-Windows** and unzip it.
7. Copy the **Venue Simulator.vst3** folder into
   `C:\Program Files\Common Files\VST3`.
8. In Ableton: **Options > Preferences > Plug-Ins**. Turn on **Use VST3 Plug-in
   System Folders** and click **Rescan**.
9. In the browser under **Plug-Ins**, drag **Venue Simulator** onto your Master,
   as the last device.

## Using it

- Listen only. Don't mix into it, and switch it off before you export.
- Headphones give the truest picture. Speakers add your own room on top.
- Things to check: does the kick stay punchy at the back of the warehouse? Does
  the rumble turn to mud? Do the hats still cut through at the festival?

## Changing or adding venues

- `Source/VenueData.h` holds the venue names, descriptions and colours.
- `Resources/IRs` holds the room sounds (3 per venue).
- `Resources/Images` holds the pictures (900 x 380).
- `Tools/make_irs.py` and `Tools/draw_venues.py` made them.

Upload any changed files to GitHub and it rebuilds automatically.

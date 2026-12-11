# Venue Simulator (v0.6)

[![Buy Me a Coffee](https://img.shields.io/badge/Buy%20me%20a%20coffee-dan189-FFDD00?logo=buymeacoffee&logoColor=black)](https://buymeacoffee.com/dan189)

If Venue Simulator helps your tracks, you can support it at **[buymeacoffee.com/dan189](https://buymeacoffee.com/dan189)**. Thank you!

A VST3 plugin for Ableton. Pick a venue, see it, and hear your track as if it's
playing there: through a big PA, in that room, from where you're standing. The
lights, the DJ and the crowd move in time with Ableton's tempo (with a few people
wandering through), and everything stops
when you stop Ableton.

## What's inside

| Control | What it does |
|---|---|
| **Venue** | Concrete Warehouse, Depot (Warehouse Project style), Industrial Hall, Basement Club, Festival Stage, Derelict Bunker (gritty) |
| **Check on** | Phone, Car, Laptop: hear how the track translates off the big rig. Car shows a night drive through the city or over a bridge |
| **Where you're standing** | Front / Middle / Back presets, or **drag YOU ARE HERE** anywhere in the crowd (left/right too) |
| **Crowd** | Empty to rammed. More people means less reverb, softer highs and more dancers |
| **Mixer: Music / Crowd** | Faders for your track and the crowd in the room, plus **Solo Crowd**. Crowd is the built-in roar and whistles, or **load your own recording** (it loops automatically) |
| **PA Drive** | How hard the sound system is pushed (saturation and squash) |
| **Mix** | 100% = full venue. Lower it to blend in your dry track |
| **Output** | Volume trim |
| **Listen: Venue / Studio** | A/B between the venue and your track as it is |
| **Level Match** | Keeps the venue as loud as your studio mix, so A/B is fair |
| **Light colour** | 9 options (V = venue colour, rainbow = changes every bar) |
| **Show** | Classic, Lasers, Scanners, Blinders, Dark |
| **Strobe** | Off, White, Colour, Colour burst (visual only) |
| **Darkness** | Turns the house lights, stage glow, screens and DJ down, all the way to pitch black (the light show stays) |
| **Animation** | Smooth (30 fps), Eco (15 fps) or Off. The sound is the same in every setting |
| **Size** | 75% to 150%, or drag the bottom-right corner |
| **Day / Evening / Night** | Sun, sunset and moon icons (top right) on the Car and Festival scenes |
| **Car** | Route (City / Bridge / Both), Speed (Flat out = ~100 mph at 150 BPM), Street lights and Building lights modes (Pulse, Chase, Strobe, Wave, Flicker, Colour) |
| **CPU** | Bottom right: audio % and display % |
| **Phones** | How many people are filming the DJ |
| **Flashes** | How often their camera flashes fire at the stage |
| **Pillar lights** | Warehouse and Depot: lights where the pillars meet the roof. All together, Run, Run & back, Flash, Alternate, Random |
| **Loudness meter** | Short-term LUFS, peak, PA squash (how much the PA flattens your kicks) |

Hover over any control in the plugin for a short explanation.

The room sounds are rough, synthetic estimates of each kind of space. They are
not recordings of real venues. Bass below 150 Hz is kept mono, like a real
room, so your kick stays centred.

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

## Mac version

Every build also makes **Venue-Simulator-Mac** (a universal Audio Unit + VST3 for
Apple Silicon and Intel Macs). Download it from the same Actions run, unzip it, and
follow README-INSTALL.txt inside. In short: copy the `.component` to
`~/Library/Audio/Plug-Ins/Components/` and the `.vst3` to `~/Library/Audio/Plug-Ins/VST3/`,
run the one `xattr` command it gives you in Terminal (the plugin isn't from the
App Store, so macOS blocks it until you do), then rescan in Ableton.

## Using it

- Listen only. Don't mix into it, and switch it off before you export.
- Headphones give the truest picture. Speakers add your own room on top.
- Things to check: does the kick stay punchy at the back of the warehouse? Does
  the rumble turn to mud? Do the hats still cut through at the festival?

## Changing or adding venues

- `Source/VenueData.h` holds the venue names, descriptions, speaker tone and colours.
- `Source/VenueScene.cpp` holds where the stage, screens and lights sit in each picture.
- `Resources/IRs` holds the room sounds (3 per venue).
- `Resources/Images` holds the pictures (1040 x 420).
- `Tools/make_irs.py`, `Tools/make_check_irs.py` and `Tools/draw_venues.py` made them.

Your own crowd recordings are never stored in this repository: the plugin
remembers where the file is on your computer. Save one as
`Documents\Venue Simulator\Default Crowd.wav` and it's used automatically
(click BUILT-IN to switch back).

Upload any changed files to GitHub and it rebuilds automatically.

## Credits

Built with [JUCE](https://juce.com) (JUCE 8, Starter licence).

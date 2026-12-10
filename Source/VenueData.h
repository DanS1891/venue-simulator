#pragma once

// The venues, "check on" modes and light colours the plugin knows about.
// To add a venue: add an entry here, its IR files and a picture, list them in
// CMakeLists.txt, and give it a layout in VenueScene.cpp.

struct VenueInfo
{
    const char* id;          // file prefix for IRs/images in Resources
    const char* name;        // big title in the plugin window
    const char* button;      // short label on its button
    const char* blurb;       // one-line description
    bool checkMode;          // true = phone/car/laptop: no crowd, no positions
    float midReverbSecs;     // rough mid-frequency reverb time of the IR
    // Tone of the sound system / speaker
    float hpHz, lpHz, lowShelfDb, midHz, midDb, highShelfDb;
    float width;             // 1 = full stereo, 0 = mono
    unsigned int accent;     // ARGB colour for this venue's highlights
    float grit = 0.0f;       // extra PA drive baked into the venue (rough sound systems)
    const char* irId = nullptr;   // use another venue's room sound (nullptr = own)
};

static constexpr int numVenues = 9;
static constexpr int numRealVenues = 6;

// Order the venue buttons appear in (indexes into venues[])
inline const int venueButtonOrder[numVenues] = { 0, 5, 1, 2, 3, 4, 6, 7, 8 };
static constexpr int numPositions = 3;

inline const VenueInfo venues[numVenues] = {
    { "warehouse", "CONCRETE WAREHOUSE",  "CONCRETE WAREHOUSE", "Huge ex-industrial concrete shed  |  ~2.3 s reverb  |  boomy sub",
      false, 2.3f,  25.0f, 20000.0f, 4.0f, 350.0f, -2.0f, 1.5f, 1.0f, 0xffff2a3a },
    { "hall",      "INDUSTRIAL HALL",     "INDUSTRIAL HALL",    "Tall concrete and steel hall  |  ~1.9 s reverb  |  hard, cold top end",
      false, 1.9f,  25.0f, 20000.0f, 3.5f, 350.0f, -2.0f, 2.0f, 1.0f, 0xff6f9bff },
    { "basement",  "BASEMENT CLUB",       "BASEMENT CLUB",      "Low ceiling, packed and sweaty  |  ~0.5 s reverb  |  in your face",
      false, 0.55f, 25.0f, 20000.0f, 3.0f, 350.0f, -2.0f, 1.0f, 1.0f, 0xffff5a1f },
    { "festival",  "FESTIVAL MAIN STAGE", "FESTIVAL STAGE",     "Open air  |  almost no reverb  |  slap echoes off the structures",
      false, 0.3f,  25.0f, 20000.0f, 2.0f, 350.0f, -1.5f, 1.5f, 1.0f, 0xffe0408a },
    { "bunker",    "DERELICT BUNKER",     "DERELICT BUNKER",    "Raw concrete, dripping pipes, a rig held together with tape  |  flutter echo  |  harsh mids",
      false, 1.4f,  35.0f, 14000.0f, 5.0f, 1800.0f, 3.5f, -3.0f, 0.9f, 0xffc8102e, 0.35f },
    { "depot",     "DEPOT (WHP)",         "DEPOT (WHP)",        "Warehouse Project style: concrete pillars all the way to the stage  |  ~2.3 s reverb",
      false, 2.3f,  25.0f, 20000.0f, 4.0f, 350.0f, -2.0f, 1.5f, 1.0f, 0xffbfeee2, 0.0f, "warehouse" },
    { "phone",     "PHONE SPEAKER",       "PHONE",              "Tiny speaker  |  no bass below ~500 Hz  |  mono. Can you still hear the kick?",
      true,  0.05f, 500.0f, 8000.0f, 0.0f, 2500.0f, 4.0f, 0.0f, 0.0f, 0xff7fd4ff },
    { "car",       "CAR STEREO",          "CAR",                "Boomy cabin  |  big sub, muddy low mids, dull highs",
      true,  0.12f, 30.0f, 15000.0f, 7.0f, 250.0f, -3.0f, -3.0f, 0.8f, 0xffffb020 },
    { "laptop",    "LAPTOP SPEAKERS",     "LAPTOP",             "Thin and boxy  |  bass gone below ~200 Hz  |  narrow stereo",
      true,  0.06f, 200.0f, 15000.0f, 0.0f, 1000.0f, 2.0f, 2.0f, 0.4f, 0xff9cff7a },
};

inline const char* const positionIds[numPositions]   = { "front", "middle", "back" };
inline const char* const positionNames[numPositions] = { "FRONT OF PA", "MIDDLE OF CROWD", "BACK / BAR" };

// Light show styles and strobe options
static constexpr int numLightShows = 5;
inline const char* const lightShowNames[numLightShows] = { "Classic", "Lasers", "Scanners", "Blinders", "Dark" };
inline const char* const lightShowTips[numLightShows] = {
    "Classic: beams sweep slowly, stage and screens pulse on the beat",
    "Lasers: lots of thin, fast lasers criss-crossing, flipping every beat",
    "Scanners: moving heads from the roof chasing across the crowd",
    "Blinders: big white hits on beats 1 and 3, dark in between",
    "Dark: almost pitch black, with the odd burst of colour. Pair it with a colour strobe" };

static constexpr int numPoleModes = 7;
inline const char* const poleModeNames[numPoleModes] = { "Off", "All together", "Run", "Run & back", "Flash", "Alternate", "Random" };

static constexpr int numStrobeModes = 4;
inline const char* const strobeModeNames[numStrobeModes] = { "Off", "White", "Colour", "Colour burst" };

// Light colours. 0 = the venue's own colour, last = cycles every bar.
static constexpr int numLightColours = 9;
inline const char* const lightColourNames[numLightColours] = {
    "Venue", "Red", "Green", "Blue", "Purple", "Pink", "Amber", "White", "Cycle" };
inline const unsigned int lightColourValues[numLightColours] = {
    0, 0xffff2a3a, 0xff2aff6a, 0xff3a7bff, 0xff9a4dff, 0xffff3fa4, 0xffffa520, 0xfff0f4ff, 0 };

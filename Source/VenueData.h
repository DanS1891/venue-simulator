#pragma once

// The venues and listening positions the plugin knows about.
// To add a venue: add an entry here, its 3 IR files and a picture, and list
// them in CMakeLists.txt.

struct VenueInfo
{
    const char* id;        // file prefix for IRs/images in Resources
    const char* name;      // shown in the plugin window
    const char* blurb;     // one-line description
    float midReverbSecs;   // rough mid-frequency reverb time of the IR
    float subBoostDb;      // how much low end the PA/room adds
    unsigned int accent;   // ARGB colour for this venue's highlights
};

static constexpr int numVenues = 4;
static constexpr int numPositions = 3;

inline const VenueInfo venues[numVenues] = {
    { "warehouse", "CONCRETE WAREHOUSE",  "Huge ex-industrial concrete shed  |  ~2.5 s reverb  |  boomy sub", 2.5f, 4.0f, 0xffff2a3a },
    { "hall",      "INDUSTRIAL HALL",     "Tall concrete and steel hall  |  ~2.1 s reverb  |  hard, cold top end", 2.1f, 3.5f, 0xff6f9bff },
    { "basement",  "BASEMENT CLUB",       "Low ceiling, packed and sweaty  |  ~0.5 s reverb  |  in your face", 0.55f, 3.0f, 0xffff5a1f },
    { "festival",  "FESTIVAL MAIN STAGE", "Open air  |  almost no reverb  |  slap echoes off the structures", 0.3f, 2.0f, 0xffe0408a },
};

inline const char* const positionIds[numPositions]   = { "front", "middle", "back" };
inline const char* const positionNames[numPositions] = { "FRONT OF PA", "MIDDLE OF CROWD", "BACK / BAR" };

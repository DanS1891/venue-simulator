cmake_minimum_required(VERSION 3.22)
project(VenueSimulator VERSION 0.4.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE: use a local copy if given (-DJUCE_PATH=...), otherwise download it.
if(DEFINED JUCE_PATH)
    add_subdirectory(${JUCE_PATH} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_binary_data(VenueSimData SOURCES
    Resources/IRs/warehouse_front.wav  Resources/IRs/warehouse_middle.wav  Resources/IRs/warehouse_back.wav
    Resources/IRs/hall_front.wav       Resources/IRs/hall_middle.wav       Resources/IRs/hall_back.wav
    Resources/IRs/basement_front.wav   Resources/IRs/basement_middle.wav   Resources/IRs/basement_back.wav
    Resources/IRs/festival_front.wav   Resources/IRs/festival_middle.wav   Resources/IRs/festival_back.wav
    Resources/IRs/bunker_front.wav     Resources/IRs/bunker_middle.wav     Resources/IRs/bunker_back.wav
    Resources/IRs/phone_middle.wav     Resources/IRs/car_middle.wav        Resources/IRs/laptop_middle.wav
    Resources/Images/warehouse.png     Resources/Images/hall.png
    Resources/Images/basement.png      Resources/Images/festival.png       Resources/Images/bunker.png
    Resources/Images/depot.png
    Resources/Images/phone.png         Resources/Images/car.png            Resources/Images/laptop.png)

set(VENUESIM_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/VenueScene.cpp)

set(VENUESIM_LIBS
    VenueSimData
    juce::juce_audio_utils
    juce::juce_dsp)

# Windows: VST3. Mac: VST3 + Audio Unit (Ableton on Mac can load either).
set(VENUESIM_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND VENUESIM_FORMATS AU)
endif()

juce_add_plugin(VenueSim
    COMPANY_NAME "Dan Shaw"
    BUNDLE_ID com.danshaw.venuesimulator
    PLUGIN_MANUFACTURER_CODE Dshw
    PLUGIN_CODE Vnsm
    FORMATS ${VENUESIM_FORMATS}
    PRODUCT_NAME "Venue Simulator"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(VenueSim PRIVATE ${VENUESIM_SOURCES})
target_compile_definitions(VenueSim PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(VenueSim PRIVATE ${VENUESIM_LIBS}
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)

# Optional offline test app (not built on GitHub): renders audio + GUI snapshots.
option(VENUESIM_TESTS "Build the offline test app" OFF)
if(VENUESIM_TESTS)
    juce_add_console_app(VenueSimTest PRODUCT_NAME "VenueSimTest")
    target_sources(VenueSimTest PRIVATE Tests/TestMain.cpp ${VENUESIM_SOURCES})
    target_compile_definitions(VenueSimTest PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_USE_MP3AUDIOFORMAT=1 VENUESIM_TEST=1)
    target_link_libraries(VenueSimTest PRIVATE ${VENUESIM_LIBS}
        PUBLIC juce::juce_recommended_config_flags)
endif()

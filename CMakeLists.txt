cmake_minimum_required(VERSION 3.22)

project(OTODECKS VERSION 0.0.1)

add_subdirectory("C:/Users/maaza/Downloads/juce-8.0.12-windows (1)/JUCE" JUCE)

juce_add_gui_app(OtoDecks
    PRODUCT_NAME "OtoDecks")

juce_generate_juce_header(OtoDecks)
target_include_directories(OtoDecks PRIVATE Source)

target_sources(OtoDecks
    PRIVATE
        Source/Main.cpp
        Source/MainComponent.cpp
        Source/DeckGUI.cpp
        Source/DJAudioPlayer.cpp
        Source/WaveformDisplay.cpp
        Source/PlaylistComponent.cpp
        Source/EQComponent.cpp)

target_compile_definitions(OtoDecks
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:OtoDecks,JUCE_PRODUCT_NAME>"
        JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:OtoDecks,JUCE_VERSION>")

target_link_libraries(OtoDecks
    PRIVATE
        juce::juce_gui_extra
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

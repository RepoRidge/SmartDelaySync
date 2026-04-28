cmake_minimum_required(VERSION 3.22)

project(SmartDelaySync VERSION 1.0.0)

# ---- JUCE path ---------------------------------------------------------------
# Modifica questo percorso con la tua installazione JUCE locale
# Oppure usa FetchContent se vuoi scaricarlo automaticamente
# Esempio con FetchContent (richiede connessione internet alla prima build):
#
# include(FetchContent)
# FetchContent_Declare(
#     JUCE
#     GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
#     GIT_TAG        7.0.9
# )
# FetchContent_MakeAvailable(JUCE)
#
# Altrimenti, specifica il path manuale:
add_subdirectory(JUCE)   # <-- cambia con il path reale es: /home/user/JUCE

# ---- Plugin ------------------------------------------------------------------
juce_add_plugin(SmartDelaySync
    # Metadati plugin
    PLUGIN_MANUFACTURER_CODE  "Smrt"
    PLUGIN_CODE               "SDSy"
    FORMATS                   VST3 Standalone
    PRODUCT_NAME              "Smart Delay Sync"
    COMPANY_NAME              "SmartPlugins"
    BUNDLE_ID                 "com.smartplugins.SmartDelaySync"
    PLUGIN_MANUFACTURER_CODE  "SmPl"

    # Capacità audio
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE

    # Caratteristiche VST3
    VST3_CATEGORIES           "Fx" "Tools" "Analyzer"

    COPY_PLUGIN_AFTER_BUILD   FALSE
)

# ---- Sources -----------------------------------------------------------------
target_sources(SmartDelaySync
    PRIVATE
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
)

# ---- Compile definitions -----------------------------------------------------
target_compile_definitions(SmartDelaySync
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

# ---- JUCE modules ------------------------------------------------------------
target_link_libraries(SmartDelaySync
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_gui_extra
        juce::juce_graphics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# ---- C++ standard ------------------------------------------------------------
set_target_properties(SmartDelaySync PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED YES
)

cmake_minimum_required(VERSION 3.22 FATAL_ERROR)

project(Addictive VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Emit compile_commands.json for clang-tidy (Ninja builds only; ignored by VS generator)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---------------------------------------------------------------------------
# JUCE — pinned as a git submodule in lib/JUCE
# ---------------------------------------------------------------------------
set(LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR}/lib)
add_subdirectory(${LIB_DIR}/JUCE)

# ---------------------------------------------------------------------------
# Plugin target
# ---------------------------------------------------------------------------
juce_add_plugin(Addictive
    COMPANY_NAME                "Projektor"
    BUNDLE_ID                   com.Projektor.Addictive
    PLUGIN_MANUFACTURER_CODE    Proj    # 0x50726f6a — matches existing Projucer build
    PLUGIN_CODE                 Yv7x    # 0x59763778 — matches existing Projucer build
    FORMATS                     VST3 Standalone
    PRODUCT_NAME                "Addictive"
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
)

juce_generate_juce_header(Addictive)

# ---------------------------------------------------------------------------
# Sources — glob everything under src/, no manual file listing needed
# Add a .cpp or .h anywhere in src/ and it's picked up on the next build.
# ---------------------------------------------------------------------------
file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE PROJECT_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h")

target_sources(Addictive PRIVATE ${PROJECT_SOURCES} ${PROJECT_HEADERS})

# src/ is the single include root: any file can do #include "Core/Foo.h" etc.
target_include_directories(Addictive PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

# Mirror the on-disk folder tree in CLion / Visual Studio project view
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}/src FILES ${PROJECT_SOURCES} ${PROJECT_HEADERS})

# ---------------------------------------------------------------------------
# Binary resources — fonts (.otf) and skin config (.json)
# Drop a file in res/ and rebuild; BinaryData.h gets a new symbol for it.
# ---------------------------------------------------------------------------
file(GLOB_RECURSE BINARY_RESOURCES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/res/*.otf"
     "${CMAKE_CURRENT_SOURCE_DIR}/res/*.json")

if(BINARY_RESOURCES)
    juce_add_binary_data(BinaryData SOURCES ${BINARY_RESOURCES})
    target_link_libraries(Addictive PRIVATE BinaryData)
endif()

# ---------------------------------------------------------------------------
# Compile definitions
# ---------------------------------------------------------------------------
target_compile_definitions(Addictive PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

# ---------------------------------------------------------------------------
# Module linkage
# ---------------------------------------------------------------------------
target_link_libraries(Addictive
    PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_plugin_client
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_core
        juce::juce_data_structures
        juce::juce_dsp
        juce::juce_events
        juce::juce_graphics
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

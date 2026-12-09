cmake_minimum_required(VERSION 3.22 FATAL_ERROR)

# Debug info embedded in each object file (/Z7) rather than one shared compiler PDB, which the
# precompiled header below overflows (C1090, error code 12). The policy default reaches JUCE's own
# cmake_minimum_required too, so its recommended flags stop adding /Zi.
if(POLICY CMP0141)
    set(CMAKE_POLICY_DEFAULT_CMP0141 NEW)
    cmake_policy(SET CMP0141 NEW)
endif()
set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>")

# Read by project() below, so it is set first; 11.0 is the first macOS that runs on Apple silicon.
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Oldest macOS the plugin runs on")

project(Addictive VERSION 0.1.0 LANGUAGES C CXX)

# The C++ runtime linked into every binary, so the installers need no Visual C++ redistributable and
# a Linux host's own libstdc++ never meets the plugin's.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_link_options(-static-libstdc++ -static-libgcc)
endif()

# A build folder configured before the policy above still caches /Zi in its default flags.
foreach(flags_var CMAKE_C_FLAGS_DEBUG CMAKE_CXX_FLAGS_DEBUG CMAKE_C_FLAGS_RELWITHDEBINFO CMAKE_CXX_FLAGS_RELWITHDEBINFO)
    string(REPLACE "/Zi" "" ${flags_var} "${${flags_var}}")
endforeach()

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
# src/Tests/ is excluded here: it's Addictive_Tests-exclusive (see below) and must
# never end up compiled into the shipping VST3/Standalone binary.
# ---------------------------------------------------------------------------
file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE PROJECT_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h")
list(FILTER PROJECT_SOURCES EXCLUDE REGEX "/src/Tests/")
list(FILTER PROJECT_HEADERS EXCLUDE REGEX "/src/Tests/")
list(FILTER PROJECT_HEADERS EXCLUDE REGEX "/src/Core/Reflection/Generated/")

target_sources(Addictive PRIVATE ${PROJECT_SOURCES} ${PROJECT_HEADERS})

# The one file allowed AVX2 instructions; HarmonicKernels::select() only calls it on a CPU that has them.
set(AVX2_KERNEL ${CMAKE_CURRENT_SOURCE_DIR}/src/Generate/Overtone/Kernels/HarmonicKernelsAvx2.cpp)
if (MSVC)
    set_source_files_properties(${AVX2_KERNEL} PROPERTIES COMPILE_OPTIONS "/arch:AVX2")
elseif (APPLE)
    # A universal build compiles every file for arm64 as well, which has no AVX2 flags; the file is empty there.
    set_source_files_properties(${AVX2_KERNEL} PROPERTIES COMPILE_OPTIONS "-Xarch_x86_64;-mavx2;-Xarch_x86_64;-mfma")
else()
    set_source_files_properties(${AVX2_KERNEL} PROPERTIES COMPILE_OPTIONS "-mavx2;-mfma")
endif()

# src/ is the single include root: any file can do #include "Core/Foo.h" etc.
target_include_directories(Addictive PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

# Mirror the on-disk folder tree in CLion / Visual Studio project view
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}/src FILES ${PROJECT_SOURCES} ${PROJECT_HEADERS})

# ---------------------------------------------------------------------------
# Precompiled header — every src/ file includes <JuceHeader.h>, so it is parsed once per target
# instead of once per file. JUCE's own module sources must start from an empty translation unit
# (each one #errors if a JUCE header came first), so they are excluded.
# ---------------------------------------------------------------------------
target_precompile_headers(Addictive PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:<JuceHeader.h>>")

file(GLOB JUCE_MODULE_SOURCES
     "${LIB_DIR}/JUCE/modules/*/juce_*.cpp"
     "${LIB_DIR}/JUCE/modules/*/juce_*.c"
     "${LIB_DIR}/JUCE/modules/*/juce_*.mm")
set_source_files_properties(${JUCE_MODULE_SOURCES} PROPERTIES SKIP_PRECOMPILE_HEADERS ON)

# MSVC refuses a precompiled header built with different /arch flags than the file using it.
set_source_files_properties(${AVX2_KERNEL} PROPERTIES SKIP_PRECOMPILE_HEADERS ON)

# ---------------------------------------------------------------------------
# Generated enum name tables -- rewritten whenever a header they are read from changes.
# ---------------------------------------------------------------------------
find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(ENUM_NAMES_HEADER ${CMAKE_CURRENT_SOURCE_DIR}/src/Core/Reflection/Generated/EnumNames.generated.h)

add_custom_command(
    OUTPUT  ${ENUM_NAMES_HEADER}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/generate_enum_names.py
            --out ${ENUM_NAMES_HEADER}
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/scripts/generate_enum_names.py
            ${CMAKE_CURRENT_SOURCE_DIR}/src/Graphics/Configs/ConfigKeys.h
            ${CMAKE_CURRENT_SOURCE_DIR}/src/Core/Managers/ColorManager.h
            ${CMAKE_CURRENT_SOURCE_DIR}/src/Core/Managers/FontManager.h
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Generating enum name tables"
    VERBATIM)

target_sources(Addictive PRIVATE ${ENUM_NAMES_HEADER})

# ---------------------------------------------------------------------------
# Binary resources — fonts (.otf, .ttf), skin config (.json), manual pages (.md) and images (.png)
# Drop a file in res/ and rebuild; BinaryData.h gets a new symbol for it.
# ---------------------------------------------------------------------------
file(GLOB_RECURSE BINARY_RESOURCES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/res/*.otf"
     "${CMAKE_CURRENT_SOURCE_DIR}/res/*.ttf"
     "${CMAKE_CURRENT_SOURCE_DIR}/res/*.json"
     "${CMAKE_CURRENT_SOURCE_DIR}/res/*.md"
     "${CMAKE_CURRENT_SOURCE_DIR}/res/*.png")

if(BINARY_RESOURCES)
    juce_add_binary_data(BinaryData SOURCES ${BINARY_RESOURCES})
    # PUBLIC, not PRIVATE: Addictive_Tests links Addictive directly and needs BinaryData's
    # INTERFACE include directory (where the generated BinaryData.h lives) forwarded to it —
    # same reasoning as the module linkage below. JUCE_TARGET_HAS_BINARY_DATA itself already
    # reaches Addictive_Tests either way, via juce_add_plugin's own compile-definition
    # re-export mechanism, but that mechanism doesn't cover include directories.
    target_link_libraries(Addictive PUBLIC BinaryData)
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
    ADDICTIVE_MANUAL_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/res/manual"
)

# ---------------------------------------------------------------------------
# Module linkage
# PUBLIC (not PRIVATE): Addictive_Tests below links this target directly and needs
# these modules' compile definitions to generate its own correct JuceHeader.h. Makes
# no difference to the actual VST3/Standalone link step (CMake always forwards a
# static library's link dependencies transitively regardless of visibility).
# ---------------------------------------------------------------------------
target_link_libraries(Addictive
    PUBLIC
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
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

# ---------------------------------------------------------------------------
# CLAP — JUCE has no CLAP wrapper of its own, so clap-juce-extensions (a git submodule in
# lib/clap-juce-extensions) adds the Addictive_CLAP target beside Addictive_VST3. The CLAP_ID is
# the plugin's permanent identity for hosts, like the plugin code above, so it never changes.
# ---------------------------------------------------------------------------
add_subdirectory(${LIB_DIR}/clap-juce-extensions EXCLUDE_FROM_ALL)

clap_juce_extensions_plugin(TARGET Addictive
    CLAP_ID "com.Projektor.Addictive"
    CLAP_FEATURES instrument synthesizer stereo)

# ---------------------------------------------------------------------------
# Addictive_Tests — headless console app for the agent-invokable testing system
# (docs/plans/2026-07-04_testing-system.md §8-§10). Links Addictive directly rather
# than a separate core library: juce_generate_juce_header() requires a target created
# by juce_add_plugin/juce_add_console_app/juce_add_gui_app, which a plain add_library
# can never satisfy, and Addictive already *is* the shared-code static library JUCE's
# own CMake machinery produces.
# ---------------------------------------------------------------------------
juce_add_console_app(Addictive_Tests)

juce_generate_juce_header(Addictive_Tests)

# Auto-globbed like every other src/ folder — drop a .cpp/.h anywhere under src/Tests/
# (e.g. src/Tests/UnitTests/) and it's picked up on the next configure.
file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/Tests/*.cpp")
file(GLOB_RECURSE TEST_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/Tests/*.h")

target_sources(Addictive_Tests PRIVATE ${TEST_SOURCES} ${TEST_HEADERS})
target_include_directories(Addictive_Tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}/src/Tests FILES ${TEST_SOURCES} ${TEST_HEADERS})
target_link_libraries(Addictive_Tests PRIVATE Addictive)

# A suite's runTest() keeps every case's processor-sized fixture in one Debug stack frame, which outgrows the 1 MB default.
if (MSVC)
    target_link_options(Addictive_Tests PRIVATE /STACK:16777216)
endif()

# Its own precompiled header rather than Addictive's: the two targets generate different JuceHeader.h files.
target_precompile_headers(Addictive_Tests PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:<JuceHeader.h>>")

# Fixed, build-dir-independent output path so the agent-integration wrapper scripts
# (§9) always know where to find the exe, regardless of which of the project's build
# directories (cmake-build-debug vs. cmake-build-debug-visual-studio) compiled it.
set_target_properties(Addictive_Tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/tests/bin"
)

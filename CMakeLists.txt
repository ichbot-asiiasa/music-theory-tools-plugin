cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary on macOS")

project(MusicTheoryTools VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# ---- JUCE: use a local checkout if JUCE_DIR is given, otherwise download it ----
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(MTT_FORMATS VST3 AU Standalone)
else()
    set(MTT_FORMATS VST3 Standalone)
endif()

juce_add_plugin(MusicTheoryTools
    PRODUCT_NAME                "Music Theory Tools"
    COMPANY_NAME                "Music Theory Tools"
    BUNDLE_ID                   "org.musictheorytools.plugin"
    PLUGIN_MANUFACTURER_CODE    Mtth
    PLUGIN_CODE                 Mtt1
    FORMATS                     ${MTT_FORMATS}
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           TRUE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    NEEDS_WEB_BROWSER           TRUE
    NEEDS_WEBVIEW2              TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Instrument Tools
    AU_MAIN_TYPE                kAudioUnitType_MusicDevice
    MICROPHONE_PERMISSION_ENABLED FALSE)

target_sources(MusicTheoryTools PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

# ---- Web UI: flatten web/<lang>/<file> to <lang>__<file> so binary resource names stay unique ----
file(GLOB_RECURSE MTT_WEB_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/web/*.html"
    "${CMAKE_CURRENT_SOURCE_DIR}/web/*.js")
set(MTT_FLAT_FILES "")
foreach(f ${MTT_WEB_FILES})
    file(RELATIVE_PATH rel "${CMAKE_CURRENT_SOURCE_DIR}/web" "${f}")
    string(REPLACE "/" "__" flat "${rel}")
    configure_file("${f}" "${CMAKE_CURRENT_BINARY_DIR}/webflat/${flat}" COPYONLY)
    list(APPEND MTT_FLAT_FILES "${CMAKE_CURRENT_BINARY_DIR}/webflat/${flat}")
endforeach()
juce_add_binary_data(MTTWebAssets SOURCES ${MTT_FLAT_FILES})

target_compile_definitions(MusicTheoryTools PUBLIC
    JUCE_WEB_BROWSER=1
    JUCE_USE_CURL=0
    JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(MusicTheoryTools
    PRIVATE
        MTTWebAssets
        juce::juce_audio_utils
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---- optional test: cmake -DMTT_TESTS=ON ----
option(MTT_TESTS "Build the processor test" OFF)
if(MTT_TESTS)
    add_executable(mtt_process_test tests/process_test.cpp)
    target_include_directories(mtt_process_test PRIVATE $<TARGET_PROPERTY:MusicTheoryTools,INCLUDE_DIRECTORIES>)
    target_compile_definitions(mtt_process_test PRIVATE $<TARGET_PROPERTY:MusicTheoryTools,COMPILE_DEFINITIONS>)
    target_link_libraries(mtt_process_test PRIVATE MusicTheoryTools MTTWebAssets)
    if(UNIX AND NOT APPLE)
        find_package(PkgConfig REQUIRED)
        pkg_check_modules(MTT_TEST_DEPS REQUIRED alsa freetype2 fontconfig gtk+-3.0 webkit2gtk-4.1)
        target_link_libraries(mtt_process_test PRIVATE ${MTT_TEST_DEPS_LIBRARIES} dl pthread rt)
    endif()
endif()

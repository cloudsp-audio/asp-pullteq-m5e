cmake_minimum_required(VERSION 3.22)

file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION.txt" ANALOG_VERSION LIMIT_COUNT 1)
string(STRIP "${ANALOG_VERSION}" ANALOG_VERSION)

project(pullteq_m5e_plugin VERSION ${ANALOG_VERSION} LANGUAGES C CXX)

# JUCE is used under its AGPLv3 terms, so this plugin is AGPLv3 too.
set(JUCE_DIR "$ENV{JUCE_DIR}" CACHE PATH "Path to a JUCE checkout")
if(NOT EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE was not found. Set the JUCE_DIR environment variable or -DJUCE_DIR=<path>.")
endif()

# OversampledDevice prepares every factor up to this cap, and the device refuses internal rates
# above 12.288 MHz, which 16x would exceed at 384 kHz.
set(ANALOG_MAX_OVERSAMPLING 4)

# The repository that holds core/components and plugins/common/ (this one, or the framework
# submodule of a published plugin, whose top-level CMakeLists.txt sets these two paths).
if(NOT DEFINED ANALOG_FRAMEWORK_DIR)
    get_filename_component(ANALOG_FRAMEWORK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../.." ABSOLUTE)
endif()
if(NOT DEFINED ANALOG_CLAP_JUCE_EXTENSIONS_DIR)
    set(ANALOG_CLAP_JUCE_EXTENSIONS_DIR "${ANALOG_FRAMEWORK_DIR}/third_party/clap-juce-extensions")
endif()
set(ANALOG_SHELL_DIR "${ANALOG_FRAMEWORK_DIR}/plugins/common/shell")

add_subdirectory("${JUCE_DIR}" juce)
if(NOT TARGET analog::core)
    add_subdirectory("${ANALOG_FRAMEWORK_DIR}/core" core)
endif()
add_subdirectory("${ANALOG_FRAMEWORK_DIR}/plugins/common/dsp" shared_dsp)
add_subdirectory("${ANALOG_CLAP_JUCE_EXTENSIONS_DIR}" clap-juce-extensions EXCLUDE_FROM_ALL)
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/ui" ui)

file(STRINGS "${ANALOG_SHELL_DIR}/settings/UserSettings.h" COMPANY_NAME_LINE
     REGEX "companyName = \"")
string(REGEX REPLACE ".*companyName = \"([^\"]+)\".*" "\\1" COMPANY_NAME "${COMPANY_NAME_LINE}")

# VST3 and CLAP build everywhere; AU only on macOS; AAX only if Avid's AAX SDK is supplied.
set(PLUGIN_FORMATS VST3)
if(APPLE)
    list(APPEND PLUGIN_FORMATS AU)
endif()
set(AAX_SDK_PATH "$ENV{AAX_SDK_PATH}" CACHE PATH "Path to the Avid AAX SDK (optional)")
if(AAX_SDK_PATH AND EXISTS "${AAX_SDK_PATH}")
    juce_set_aax_sdk_path("${AAX_SDK_PATH}")
    list(APPEND PLUGIN_FORMATS AAX)
else()
    message(STATUS "AAX_SDK_PATH not set: AAX is not built")
endif()

juce_add_plugin(pullteq_m5e_plugin
    PRODUCT_NAME "ASP Pullteq M-5E"
    VERSION ${PROJECT_VERSION}
    COMPANY_NAME "${COMPANY_NAME}"
    COMPANY_COPYRIGHT "© 2026 ClouDSP. Free software under the GNU AGPL v3."
    DESCRIPTION "A tube midrange equaliser modelled on the circuit of a classic passive design: two midrange boosts, a midrange dip and real tube warmth, with oversampling, A/B compare and dry/wet mix."
    BUNDLE_ID com.cloudsp.pullteq-m5e
    AAX_IDENTIFIER com.cloudsp.pullteq-m5e
    LV2URI "https://cloudsp.com/plugins/pullteq-m5e"
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/icon/icon.png"
    PLUGIN_MANUFACTURER_CODE Clds
    PLUGIN_CODE Pqm5
    FORMATS ${PLUGIN_FORMATS} Standalone
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Filter
    AAX_CATEGORY AAX_ePlugInCategory_EQ)

# Every preset file is embedded; the program order is fixed in parameters/FactoryPresets.cpp.
file(GLOB_RECURSE FACTORY_PRESET_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/presets/*.aspreset")
juce_add_binary_data(pullteq_m5e_preset_data
    HEADER_NAME "PullteqM5ePresetData.h"
    NAMESPACE PullteqM5ePresetData
    SOURCES ${FACTORY_PRESET_FILES})
set_target_properties(pullteq_m5e_preset_data PROPERTIES POSITION_INDEPENDENT_CODE ON)

# Preview window only: built on request, never by a normal build.
set_target_properties(pullteq_m5e_plugin_Standalone PROPERTIES EXCLUDE_FROM_ALL TRUE)

target_sources(pullteq_m5e_plugin PRIVATE
    PluginProcessor.cpp PluginProcessor.h
    ParameterLayout.cpp ParameterLayout.h
    parameters/FactoryPresets.cpp parameters/FactoryPresets.h
    ${ANALOG_SHELL_DIR}/parameters/ShortNamedParameter.h
    ${ANALOG_SHELL_DIR}/parameters/ParameterText.cpp ${ANALOG_SHELL_DIR}/parameters/ParameterText.h
    ${ANALOG_SHELL_DIR}/oversampling/OversamplingState.h
    ${ANALOG_SHELL_DIR}/presets/PresetManager.cpp ${ANALOG_SHELL_DIR}/presets/PresetManager.h
    ${ANALOG_SHELL_DIR}/settings/UserSettings.cpp ${ANALOG_SHELL_DIR}/settings/UserSettings.h
    ${ANALOG_SHELL_DIR}/settings/StartupDefaults.cpp ${ANALOG_SHELL_DIR}/settings/StartupDefaults.h
    ${ANALOG_SHELL_DIR}/abcompare/AbCompare.cpp ${ANALOG_SHELL_DIR}/abcompare/AbCompare.h)
target_include_directories(pullteq_m5e_plugin PRIVATE ${ANALOG_SHELL_DIR}
    ${ANALOG_SHELL_DIR}/presets ${ANALOG_SHELL_DIR}/abcompare ${ANALOG_SHELL_DIR}/settings)

target_compile_definitions(pullteq_m5e_plugin PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=$<PLATFORM_ID:Linux> JUCE_LOAD_CURL_SYMBOLS_LAZILY=1 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(pullteq_m5e_plugin PRIVATE
    analog::core
    analog::shared_dsp
    pullteq_m5e_ui
    pullteq_m5e_preset_data
    juce::juce_audio_utils
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

clap_juce_extensions_plugin(TARGET pullteq_m5e_plugin
    CLAP_ID "com.cloudsp.pullteq-m5e"
    CLAP_FEATURES audio-effect filter)

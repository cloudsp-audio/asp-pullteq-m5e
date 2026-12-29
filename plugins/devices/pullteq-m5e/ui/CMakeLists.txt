if(NOT TARGET juce::juce_audio_processors OR NOT TARGET juce::juce_gui_basics)
    message(FATAL_ERROR "pullteq_m5e_ui needs the JUCE targets; add JUCE before adding plugins/devices/pullteq-m5e/ui.")
endif()

# The repository that holds plugins/common/ (this one, or the framework submodule of a published plugin).
if(NOT DEFINED ANALOG_FRAMEWORK_DIR)
    get_filename_component(ANALOG_FRAMEWORK_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../.." ABSOLUTE)
endif()

set(M5E_ASSET_DIR "${CMAKE_CURRENT_LIST_DIR}/../artwork/flat-minimal/svg")

juce_add_binary_data(pullteq_m5e_ui_art
    HEADER_NAME PullteqM5eArtData.h
    NAMESPACE PullteqM5eArtData
    SOURCES
        ${M5E_ASSET_DIR}/backplate.svg
        ${M5E_ASSET_DIR}/knob_primary.svg
        ${M5E_ASSET_DIR}/knob_param.svg
        ${M5E_ASSET_DIR}/knob_power.svg
        ${M5E_ASSET_DIR}/led_on.svg
        ${M5E_ASSET_DIR}/led_off.svg
        ${M5E_ASSET_DIR}/switch.svg
        ${CMAKE_CURRENT_LIST_DIR}/generated/loading_placeholder.png
        ${CMAKE_CURRENT_LIST_DIR}/generated/loading_placeholder.bmp)

add_subdirectory("${ANALOG_FRAMEWORK_DIR}/plugins/common/ui" analog_ui_shared)

add_library(pullteq_m5e_ui STATIC
    ParamLink.cpp
    EarlyLoadingCover.cpp
    LoadingPlaceholder.cpp
    PullteqM5eArt.cpp
    PullteqM5eControls.cpp
    PullteqM5eFaceplate.cpp
    PullteqM5eEditor.cpp)
set_target_properties(pullteq_m5e_ui pullteq_m5e_ui_art PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(pullteq_m5e_ui PUBLIC
    "${CMAKE_CURRENT_LIST_DIR}"
    "${CMAKE_CURRENT_LIST_DIR}/.."
    "${ANALOG_FRAMEWORK_DIR}/plugins/common/shell")
target_compile_features(pullteq_m5e_ui PUBLIC cxx_std_20)
# The JUCE modules compile into this library too: web view off keeps Linux free of GTK/WebKit.
target_compile_definitions(pullteq_m5e_ui PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=$<PLATFORM_ID:Linux> JUCE_LOAD_CURL_SYMBOLS_LAZILY=1 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(pullteq_m5e_ui
    PUBLIC
        juce::juce_audio_processors
        juce::juce_gui_basics
        analog_ui_shared
    PRIVATE
        pullteq_m5e_ui_art
        juce::juce_recommended_config_flags)

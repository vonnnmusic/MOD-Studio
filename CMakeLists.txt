cmake_minimum_required(VERSION 3.22)
project(MODStudio VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_gui_app(MODStudio
    PRODUCT_NAME "MOD Studio"
    COMPANY_NAME "MOD Audio"
    BUNDLE_ID "com.modaudio.modstudio"
    PLUGINHOST_VST3 TRUE
    PLUGINHOST_AU TRUE
)

juce_generate_juce_header(MODStudio)

target_sources(MODStudio PRIVATE
    Source/Main.cpp
    Source/MainComponent.h
    Source/MainComponent.cpp
    Source/AudioEngine.h
    Source/AudioEngine.cpp
    Source/PluginCatalog.h
    Source/PluginCatalog.cpp
)

target_compile_definitions(MODStudio PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_PLUGINHOST_VST3=1
    JUCE_PLUGINHOST_AU=1
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:MODStudio,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:MODStudio,JUCE_VERSION>"
)

target_link_libraries(MODStudio PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_audio_formats
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

if(APPLE)
    target_link_libraries(MODStudio PRIVATE "-framework AudioUnit" "-framework CoreAudio")
endif()

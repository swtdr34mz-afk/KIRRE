# The panel as a picture, headless (Linux):  cmake -S tools/render -B build-render -DKR_JUCE_DIR=/path/to/JUCE
cmake_minimum_required(VERSION 3.22)
project(KRRender VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()
set(KR_JUCE_DIR "" CACHE PATH "a JUCE checkout (empty: from GitHub)")
if(KR_JUCE_DIR)
    add_subdirectory(${KR_JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.9 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()
set(R ${CMAKE_CURRENT_SOURCE_DIR}/../..)
set(SRCS ${R}/src/PluginProcessor.cpp ${R}/src/PluginEditor.cpp ${R}/src/PanelView.cpp ${R}/src/Palette.cpp ${R}/src/Art.cpp
    ${R}/dsp/kr.c ${R}/dsp/params.c ${R}/dsp/presets.c ${R}/dsp/fx.c ${R}/dsp/waves.c)
juce_add_binary_data(KRRenderData SOURCES
    ${R}/fonts/Poppins-Medium.ttf ${R}/fonts/Poppins-Bold.ttf ${R}/fonts/BarlowCondensed-SemiBold.ttf
    ${R}/fonts/AnonymousPro-Bold.ttf ${R}/res/swtdr34mz-tag.png)
set(DEFS JucePlugin_Name="KIRRE" JucePlugin_VersionString="0.1.0" JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=0
    JucePlugin_IsMidiEffect=0 JucePlugin_EditorRequiresKeyboardFocus=0
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_ALSA=0 JUCE_JACK=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0
    JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XSHM=0 JUCE_USE_XRENDER=0 JUCE_USE_XCURSOR=0 JUCE_MODAL_LOOPS_PERMITTED=0)
juce_add_console_app(kr_render PRODUCT_NAME "kr_render")
target_sources(kr_render PRIVATE render.cpp ${SRCS})
target_include_directories(kr_render PRIVATE ${R}/dsp ${R}/src)
target_compile_definitions(kr_render PRIVATE ${DEFS})
target_link_libraries(kr_render PRIVATE KRRenderData juce::juce_audio_utils juce::juce_recommended_config_flags)

juce_add_console_app(kr_ui_test PRODUCT_NAME "kr_ui_test")
target_sources(kr_ui_test PRIVATE ui_test.cpp ${SRCS})
target_include_directories(kr_ui_test PRIVATE ${R}/dsp ${R}/src)
target_compile_definitions(kr_ui_test PRIVATE ${DEFS})
target_link_libraries(kr_ui_test PRIVATE KRRenderData juce::juce_audio_utils juce::juce_recommended_config_flags)


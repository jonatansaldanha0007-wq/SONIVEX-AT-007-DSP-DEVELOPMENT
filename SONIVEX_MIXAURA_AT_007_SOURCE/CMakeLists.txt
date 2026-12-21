cmake_minimum_required(VERSION 3.22)
project(MixAuraAutoTune007 VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(MIXAURA_BUILD_PLUGIN "Build the JUCE VST3/Standalone plugin" ON)
option(MIXAURA_ENABLE_SLOW_TESTS "Register the exhaustive EngineTests suite with CTest" OFF)

if(MIXAURA_BUILD_PLUGIN)
    include(FetchContent)

    # JUCE 8: use -DJUCE_DIR=/path/to/JUCE for a local copy; otherwise FetchContent.
    if(DEFINED JUCE_DIR)
        add_subdirectory(${JUCE_DIR} JUCE)
    else()
        FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4)
        FetchContent_MakeAvailable(JUCE)
    endif()

    # libsodium supplies Ed25519 verification and SHA-256 for the signed universal license API.
    FetchContent_Declare(Sodium
        GIT_REPOSITORY https://github.com/robinlinden/libsodium-cmake.git
        GIT_TAG cfebfd3da486d5a86c644c8b47067e5411c7599c
        GIT_SUBMODULES libsodium
        GIT_SUBMODULES_RECURSE TRUE)
    set(SODIUM_DISABLE_TESTS ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(Sodium)
endif()

# Motor DSP (C++ puro, sem JUCE)
add_library(mixaura_engine STATIC engine/TuneEngine.cpp)
target_include_directories(mixaura_engine PUBLIC engine)
set_target_properties(mixaura_engine PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(mixaura_engine PRIVATE /O2)
else()
    target_compile_options(mixaura_engine PRIVATE -O3)
endif()

if(MIXAURA_BUILD_PLUGIN)
juce_add_plugin(MixAuraAutoTune007
    COMPANY_NAME "SONIVEX AUDIO LABS"
    PRODUCT_NAME "SONIVEX MixAura AT 007"
    PLUGIN_MANUFACTURER_CODE Mxau
    PLUGIN_CODE At07
    FORMATS VST3 Standalone
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Fx Pitch Shift
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(MixAuraAssets SOURCES plugin/Assets/dragon_eye.png)

target_sources(MixAuraAutoTune007 PRIVATE plugin/PluginProcessor.cpp plugin/PluginEditor.cpp plugin/LicenseClient.cpp)
target_include_directories(MixAuraAutoTune007 PRIVATE plugin)
target_compile_definitions(MixAuraAutoTune007 PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_USE_MP3AUDIOFORMAT=1 JUCE_VST3_CAN_REPLACE_VST2=0)
if(WIN32)
    target_compile_definitions(MixAuraAutoTune007 PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

target_link_libraries(MixAuraAutoTune007
    PRIVATE mixaura_engine MixAuraAssets sodium juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

if(WIN32)
    target_link_libraries(MixAuraAutoTune007 PRIVATE winhttp crypt32)
endif()

    add_executable(license_protocol_tests tests/LicenseProtocolTests.cpp)
    target_link_libraries(license_protocol_tests PRIVATE sodium)
endif()

# Testes offline do motor (sem host)
add_executable(engine_tests tests/EngineTests.cpp)
target_link_libraries(engine_tests PRIVATE mixaura_engine)

# Stress deterministico do DSP: 20.000 blocos / 320.000 amostras.
add_executable(stress_20000_blocks tests/stress_20000_blocks.cpp)
target_link_libraries(stress_20000_blocks PRIVATE mixaura_engine)

# Regressao focada: 35 presets x 4 taxas x 2 qualidades + 1.000 trocas LIVE/STUDIO.
add_executable(robotic_regression_tests tests/RoboticRegressionTests.cpp)
target_link_libraries(robotic_regression_tests PRIVATE mixaura_engine)

# Verifica a continuidade do PSOLA em mudancas de frequencia/razao de sintese.
add_executable(psola_boundary_tests tests/PsolaBoundaryTests.cpp)
target_link_libraries(psola_boundary_tests PRIVATE mixaura_engine)

include(CTest)
if(BUILD_TESTING)
    add_test(NAME robotic_regression COMMAND robotic_regression_tests)
    add_test(NAME psola_boundary COMMAND psola_boundary_tests)
    add_test(NAME dsp_stress_20000_blocks COMMAND stress_20000_blocks)
    if(MIXAURA_BUILD_PLUGIN)
        add_test(NAME license_protocol COMMAND license_protocol_tests)
    endif()
    if(MIXAURA_ENABLE_SLOW_TESTS)
        add_test(NAME exhaustive_engine_tests COMMAND engine_tests)
        set_tests_properties(exhaustive_engine_tests PROPERTIES LABELS "slow")
    endif()
endif()

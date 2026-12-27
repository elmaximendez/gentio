cmake_minimum_required(VERSION 3.22)

if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "macOS mínimo")
endif()

project(Gentio VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>") # sin instalar redistribuibles
endif()

option(GENTIO_TESTS "Compilar las pruebas" ON)
set(GENTIO_JUCE_DIR "" CACHE PATH "Carpeta local de JUCE (si está vacía se descarga JUCE 9.0.7)")

if(GENTIO_JUCE_DIR)
    add_subdirectory(${GENTIO_JUCE_DIR} JUCE EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.7
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

set(GENTIO_FORMATS VST3)
if(APPLE)
    list(APPEND GENTIO_FORMATS AU)
endif()

juce_add_binary_data(GentioRecursos SOURCES
    recursos/SpaceGrotesk-Bold.ttf
    recursos/SpaceGrotesk-Medium.ttf)

function(gentio_configurar destino)
    target_compile_definitions(${destino} PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)
    target_include_directories(${destino} PRIVATE source)
    if(MSVC)
        target_compile_options(${destino} PRIVATE /utf-8)
    endif()
    target_link_libraries(${destino}
        PRIVATE GentioRecursos juce::juce_audio_utils
        PUBLIC juce::juce_recommended_config_flags)
endfunction()

# Los códigos y el BUNDLE_ID identifican al plugin en los proyectos: no cambiarlos después de publicarlo.
juce_add_plugin(Gentio
    COMPANY_NAME "Phone Studio"
    PRODUCT_NAME "Gentio"
    BUNDLE_ID "com.phonestudio.gentio"
    PLUGIN_MANUFACTURER_CODE Phon
    PLUGIN_CODE Gent
    FORMATS ${GENTIO_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Fx "Pitch Shift" Spatial
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(Gentio PRIVATE source/Procesador.cpp source/Editor.cpp)
gentio_configurar(Gentio)

if(GENTIO_TESTS)
    add_executable(Pruebas tests/Pruebas.cpp)
    juce_add_console_app(GentioBanco PRODUCT_NAME "GentioBanco")
    target_sources(GentioBanco PRIVATE tests/Banco.cpp source/Procesador.cpp source/Editor.cpp)
    gentio_configurar(GentioBanco)
    target_compile_definitions(GentioBanco PRIVATE JucePlugin_Name="Gentio" JUCE_MODAL_LOOPS_PERMITTED=1)
endif()

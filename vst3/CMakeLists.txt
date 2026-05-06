cmake_minimum_required(VERSION 3.20)
project(ChimeVST3 VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT DEFINED ENV{VST3_SDK_ROOT} AND NOT VST3_SDK_ROOT)
  message(FATAL_ERROR "Set VST3_SDK_ROOT to the Steinberg VST3 SDK path.")
endif()

if(NOT VST3_SDK_ROOT)
  set(VST3_SDK_ROOT $ENV{VST3_SDK_ROOT})
endif()

file(TO_CMAKE_PATH "${VST3_SDK_ROOT}" VST3_SDK_ROOT)

list(APPEND CMAKE_MODULE_PATH "${VST3_SDK_ROOT}/cmake/modules")
include("${VST3_SDK_ROOT}/cmake/modules/SMTG_VST3_SDK.cmake")
include("${VST3_SDK_ROOT}/cmake/modules/SMTG_AddVST3Library.cmake")

set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VST3_HOSTING_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_ADD_VST3_UTILITIES OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VSTGUI_SUPPORT ON CACHE BOOL "" FORCE)
set(SMTG_RUN_VST_VALIDATOR OFF CACHE BOOL "" FORCE)
set(SMTG_CREATE_MODULE_INFO OFF CACHE BOOL "" FORCE)
set(SMTG_CREATE_PLUGIN_LINK OFF CACHE BOOL "" FORCE)

add_subdirectory(${VST3_SDK_ROOT} ${CMAKE_BINARY_DIR}/vst3sdk)

set(Chime_SOURCES
    src/ChimeProcessor.cpp
    src/ChimeController.cpp
    src/ChimePluginFactory.cpp
    ${VST3_SDK_ROOT}/public.sdk/source/main/dllmain.cpp
)

set(Chime_HEADERS
    src/ChimeProcessor.h
    src/ChimeController.h
    src/ChimeIDs.h
    src/dsp/ChimeSynth.h
)

smtg_add_vst3plugin(Chime
    PACKAGE_NAME "Chime"
    SOURCES_LIST ${Chime_SOURCES} ${Chime_HEADERS}
)

target_include_directories(Chime PRIVATE
    ${VST3_SDK_ROOT}
)

target_link_libraries(Chime PRIVATE
    sdk
    sdk_common
    base
    pluginterfaces
    vstgui_support
)

target_compile_definitions(Chime PRIVATE
    $<$<CONFIG:Debug>:CHIME_DEBUG_NAME>
    $<$<CONFIG:Debug>:CHIME_DEBUG_UIDS>
)

set_target_properties(Chime PROPERTIES
    OUTPUT_NAME "Chime"
    OUTPUT_NAME_DEBUG "DebugChime"
    OUTPUT_NAME_RELEASE "Chime"
    OUTPUT_NAME_RELWITHDEBINFO "Chime"
    OUTPUT_NAME_MINSIZEREL "Chime"
)

smtg_target_add_plugin_resources(Chime
    RESOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/chime.uidesc
        ${CMAKE_CURRENT_SOURCE_DIR}/logo_strip.png
)

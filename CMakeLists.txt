cmake_minimum_required(VERSION 3.21)

project(TMS_OStimKeepHeels VERSION 1.0.0 LANGUAGES CXX)

if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "TMS_OStimKeepHeels requires MSVC x64.")
endif()

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")
set(CMAKE_MAP_IMPORTED_CONFIG_DEBUG Release)
set(CMAKE_MAP_IMPORTED_CONFIG_RELWITHDEBINFO Release)
set(CMAKE_MAP_IMPORTED_CONFIG_MINSIZEREL Release)

find_package(CommonLibSSE CONFIG REQUIRED)
find_package(minhook CONFIG REQUIRED)

set(headers
    src/PCH.h
    src/Win32Lite.h
    src/Config.h
    src/Logger.h
    src/LiveHeelScanner.h
    src/OStimModule.h
    src/StripInterceptor.h
)

set(sources
    src/Config.cpp
    src/Logger.cpp
    src/LiveHeelScanner.cpp
    src/OStimModule.cpp
    src/plugin.cpp
)

set(plugin_metadata [=[
#include "PCH.h"

SKSEPluginInfo(
    .Version = REL::Version{ @PROJECT_VERSION_MAJOR@, @PROJECT_VERSION_MINOR@, @PROJECT_VERSION_PATCH@, 0 },
    .Name = "TMS_OStimKeepHeels"sv,
    .Author = "cashboxs"sv,
    .SupportEmail = ""sv,
    .StructCompatibility = SKSE::StructCompatibility::Independent,
    .RuntimeCompatibility = SKSE::VersionIndependence::AddressLibrary,
    .MinimumSKSEVersion = REL::Version{ 0, 0, 0, 0 }
)
]=])
string(CONFIGURE "${plugin_metadata}" plugin_metadata @ONLY)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/PluginMetadata.cpp" "${plugin_metadata}")

add_library(${PROJECT_NAME} SHARED ${headers} ${sources} "${CMAKE_CURRENT_BINARY_DIR}/PluginMetadata.cpp")
target_link_libraries(${PROJECT_NAME} PRIVATE CommonLibSSE::CommonLibSSE minhook::minhook kernel32)
target_compile_definitions(${PROJECT_NAME} PRIVATE __CMAKE_COMMONLIBSSE_PLUGIN=1)
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
target_precompile_headers(${PROJECT_NAME} PRIVATE src/PCH.h)
target_include_directories(${PROJECT_NAME} PRIVATE src)

target_compile_definitions(${PROJECT_NAME} PRIVATE
    _UNICODE
    UNICODE
    _ITERATOR_DEBUG_LEVEL=0
)

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4 /permissive- /Zc:preprocessor /utf-8)
endif()

if(DEFINED ENV{SKYRIM_MODS_FOLDER})
    set(DEPLOY_ROOT "$ENV{SKYRIM_MODS_FOLDER}/TMS_OStimKeepHeels")
    set(DEPLOY_PLUGIN_DIR "${DEPLOY_ROOT}/SKSE/Plugins")

    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${DEPLOY_PLUGIN_DIR}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:${PROJECT_NAME}>"
            "${DEPLOY_PLUGIN_DIR}/$<TARGET_FILE_NAME:${PROJECT_NAME}>"
        COMMAND ${CMAKE_COMMAND}
            "-DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/TMS_OStimKeepHeels.ini"
            "-DDESTINATION=${DEPLOY_PLUGIN_DIR}/TMS_OStimKeepHeels.ini"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/DeployDefaultIni.cmake"
        VERBATIM
    )
endif()

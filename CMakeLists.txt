cmake_minimum_required(VERSION 4.0)

set(CLOVER_RUNTIME_MODE "desktop" CACHE STRING "Target CloverCore runtime mode (desktop or headless)")
set_property(CACHE CLOVER_RUNTIME_MODE PROPERTY STRINGS desktop headless)

if (NOT DEFINED CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif ()

set(CLOVER_MANIFEST_IN "${CMAKE_CURRENT_SOURCE_DIR}/clover.json.in")
file(READ "${CLOVER_MANIFEST_IN}" CLOVER_MANIFEST)
string(JSON PLUGIN_NAME GET "${CLOVER_MANIFEST}" name)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CLOVER_MANIFEST_IN}")

project(${PLUGIN_NAME} LANGUAGES C CXX)

if (NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "${PROJECT_NAME} must be built with Clang (clang-cl) to match the CloverCore / libc++ (__Cr) ABI.")
endif ()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

include(FetchContent)
set(CLOVERNT_GENERATE_DTS OFF CACHE BOOL "" FORCE) # no .d.ts generator in a native-only plugin build
set(CLOVERNT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(CloverCore
        GIT_REPOSITORY https://github.com/CloverNT/CloverCore.git
        GIT_TAG main
        GIT_SHALLOW TRUE
        EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(CloverCore)

add_library(${PROJECT_NAME} SHARED
        src/NativeDevTools.cpp
        src/SessionBookkeeping.cpp
        src/RendererChannel.cpp
        src/FrontendHost.cpp
        src/CdpClient.cpp
        src/RemoteDebuggingServer.cpp
        src/NativeWc.cpp
        src/DevToolsDataSource.cpp
        $<$<PLATFORM_ID:Windows>:src/Platform.Windows.cpp>
        $<$<PLATFORM_ID:Linux>:src/Platform.Linux.cpp>
        $<$<PLATFORM_ID:Darwin>:src/Platform.Darwin.cpp>)
set_target_properties(${PROJECT_NAME} PROPERTIES
        PREFIX "" # no lib prefix: entry = <name>.dll / <name>.so / <name>.dylib
        C_VISIBILITY_PRESET hidden
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
        BUILD_WITH_INSTALL_RPATH ON)

target_include_directories(${PROJECT_NAME} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include")
if (WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE CloverCore CloverNT::Runtime nlohmann_json::nlohmann_json)
elseif (APPLE)
    target_include_directories(${PROJECT_NAME} PRIVATE
            $<TARGET_PROPERTY:CloverCore,INTERFACE_INCLUDE_DIRECTORIES>)
    target_link_libraries(${PROJECT_NAME} PRIVATE
            CloverNT::CompileOptions
            CloverNT::Runtime
            nlohmann_json::nlohmann_json)
    set_target_properties(${PROJECT_NAME} PROPERTIES
            BUILD_RPATH "@loader_path"
            INSTALL_RPATH "@loader_path")
    target_link_options(${PROJECT_NAME} PRIVATE
            "LINKER:-undefined,dynamic_lookup"
            $<$<NOT:$<CONFIG:Debug>>:LINKER:-dead_strip>)
else ()
    target_include_directories(${PROJECT_NAME} PRIVATE
            $<TARGET_PROPERTY:CloverCore,INTERFACE_INCLUDE_DIRECTORIES>)
    target_link_libraries(${PROJECT_NAME} PRIVATE
            CloverNT::CompileOptions
            CloverNT::Runtime
            nlohmann_json::nlohmann_json
            dl)
    target_link_options(${PROJECT_NAME} PRIVATE "LINKER:--exclude-libs,ALL")
endif ()
target_compile_definitions(${PROJECT_NAME} PRIVATE
        "$<$<PLATFORM_ID:Windows>:_CRT_SECURE_NO_WARNINGS>")

target_use_libcxx(${PROJECT_NAME})

set(PLUGIN_DIST "${CMAKE_BINARY_DIR}/dist/${PROJECT_NAME}")

if (WIN32)
    set(PLUGIN_PLATFORM "windows")
elseif (APPLE)
    set(PLUGIN_PLATFORM "macos")
else ()
    set(PLUGIN_PLATFORM "linux")
endif ()
set(PLUGIN_ENTRY "${PROJECT_NAME}${CMAKE_SHARED_LIBRARY_SUFFIX}")
configure_file("${CLOVER_MANIFEST_IN}" "${PLUGIN_DIST}/clover.json" @ONLY)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${PLUGIN_DIST}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:${PROJECT_NAME}>" "${PLUGIN_DIST}/"
        COMMENT "Packaging ${PROJECT_NAME} -> ${PLUGIN_DIST}"
        VERBATIM)

if (APPLE)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND codesign --force --sign - --timestamp=none "${PLUGIN_DIST}/${PLUGIN_ENTRY}"
            COMMENT "Ad-hoc signing ${PLUGIN_DIST}/${PLUGIN_ENTRY}"
            VERBATIM)
endif ()

if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/devtools_resources.pak")
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/devtools_resources.pak" "${PLUGIN_DIST}/devtools_resources.pak"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/devtools_resources.map" "${PLUGIN_DIST}/devtools_resources.map"
            COMMENT "Staging bundled DevTools pak"
            VERBATIM)
endif ()

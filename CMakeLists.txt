cmake_minimum_required(VERSION 3.20)

project(windows-media-session
    VERSION 0.8.0
    LANGUAGES CXX
    DESCRIPTION "C++20 library for Windows SystemMediaTransportControls"
)

if(NOT WIN32)
    message(FATAL_ERROR "windows-media-session requires Windows.")
endif()

include(CTest)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(WINDOWS_MEDIA_SESSION_ARCHITECTURE "" CACHE STRING "Target architecture")
set_property(CACHE WINDOWS_MEDIA_SESSION_ARCHITECTURE PROPERTY STRINGS x86 x64 arm64)

if(NOT WINDOWS_MEDIA_SESSION_ARCHITECTURE)
    if(CMAKE_VS_PLATFORM_NAME)
        set(_media_session_architecture "${CMAKE_VS_PLATFORM_NAME}")
    else()
        set(_media_session_architecture "${CMAKE_SYSTEM_PROCESSOR}")
    endif()
else()
    set(_media_session_architecture "${WINDOWS_MEDIA_SESSION_ARCHITECTURE}")
endif()

string(TOLOWER "${_media_session_architecture}" _media_session_architecture)
if(_media_session_architecture STREQUAL "win32" OR
   _media_session_architecture MATCHES "^(x86|i[3-6]86)$")
    set(WINDOWS_MEDIA_SESSION_ARCHITECTURE "x86")
elseif(_media_session_architecture MATCHES "^(x64|amd64|x86_64)$")
    set(WINDOWS_MEDIA_SESSION_ARCHITECTURE "x64")
elseif(_media_session_architecture MATCHES "^(arm64|aarch64)$")
    set(WINDOWS_MEDIA_SESSION_ARCHITECTURE "arm64")
elseif(WINDOWS_MEDIA_SESSION_ARCHITECTURE)
    message(FATAL_ERROR
        "Unsupported architecture '${WINDOWS_MEDIA_SESSION_ARCHITECTURE}'. Set WINDOWS_MEDIA_SESSION_ARCHITECTURE to x86, x64, or arm64.")
elseif(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(WINDOWS_MEDIA_SESSION_ARCHITECTURE "x64")
elseif(CMAKE_SIZEOF_VOID_P EQUAL 4)
    set(WINDOWS_MEDIA_SESSION_ARCHITECTURE "x86")
else()
    message(FATAL_ERROR
        "Unable to determine target architecture. Set WINDOWS_MEDIA_SESSION_ARCHITECTURE to x86, x64, or arm64.")
endif()

if(CMAKE_VS_PLATFORM_NAME)
    string(TOLOWER "${CMAKE_VS_PLATFORM_NAME}" _media_session_vs_platform)
    if(_media_session_vs_platform STREQUAL "win32")
        set(_media_session_vs_platform "x86")
    elseif(_media_session_vs_platform STREQUAL "amd64")
        set(_media_session_vs_platform "x64")
    endif()
    if(NOT _media_session_vs_platform STREQUAL WINDOWS_MEDIA_SESSION_ARCHITECTURE)
        message(FATAL_ERROR
            "WINDOWS_MEDIA_SESSION_ARCHITECTURE (${WINDOWS_MEDIA_SESSION_ARCHITECTURE}) does not match the Visual Studio platform (${CMAKE_VS_PLATFORM_NAME}).")
    endif()
endif()

add_library(windows-media-session STATIC
    src/media_session.cpp
    src/media_session_impl.cpp
    src/thumbnail_converter.cpp
)
add_library(windows_media_session::windows_media_session ALIAS windows-media-session)

target_compile_features(windows-media-session PUBLIC cxx_std_20)
target_include_directories(windows-media-session
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
)
target_link_libraries(windows-media-session PUBLIC WindowsApp)
set_target_properties(windows-media-session PROPERTIES
    CXX_EXTENSIONS OFF
    EXPORT_NAME windows_media_session
    OUTPUT_NAME windows-media-session
)

function(windows_media_session_enable_warnings target)
    target_compile_definitions(${target} PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX /permissive- /Zc:__cplusplus /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Werror -pedantic)
    endif()
endfunction()

windows_media_session_enable_warnings(windows-media-session)

option(BUILD_EXAMPLES "Build example programs" ON)
if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(BUILD_TESTING)
    add_subdirectory(tests/unit)
endif()

install(TARGETS windows-media-session
    EXPORT windows-media-session-targets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
    INCLUDES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
)
install(DIRECTORY include/
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    FILES_MATCHING PATTERN "*.h"
)
install(FILES README.md LICENSE CHANGELOG.md
    DESTINATION "${CMAKE_INSTALL_DATADIR}/doc/windows-media-session"
)

set(package_directory "${CMAKE_INSTALL_LIBDIR}/cmake/windows-media-session")
install(EXPORT windows-media-session-targets
    FILE windows-media-session-targets.cmake
    NAMESPACE windows_media_session::
    DESTINATION "${package_directory}"
)

configure_package_config_file(
    cmake/windows-media-session-config.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/windows-media-session-config.cmake"
    INSTALL_DESTINATION "${package_directory}"
)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/windows-media-session-config-version.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMajorVersion
)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/windows-media-session-config.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/windows-media-session-config-version.cmake"
    DESTINATION "${package_directory}"
)

set(CPACK_GENERATOR ZIP)
set(CPACK_PACKAGE_NAME "windows-media-session")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_FILE_NAME
    "windows-media-session-${PROJECT_VERSION}-${WINDOWS_MEDIA_SESSION_ARCHITECTURE}")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
set(CPACK_ARCHIVE_COMPONENT_INSTALL OFF)
include(CPack)

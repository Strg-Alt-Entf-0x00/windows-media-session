cmake_minimum_required(VERSION 3.20)

project(windows-media-session-package-consumer LANGUAGES CXX)

include(CTest)
find_package(windows-media-session CONFIG REQUIRED)

add_executable(windows_media_session_package_consumer main.cpp)
target_link_libraries(windows_media_session_package_consumer
    PRIVATE windows_media_session::windows_media_session
)
if(MSVC)
    target_compile_options(windows_media_session_package_consumer
        PRIVATE /W4 /WX /permissive- /Zc:__cplusplus /utf-8
    )
endif()

if(BUILD_TESTING)
    add_test(
        NAME InstalledWindowsMediaSessionPackage
        COMMAND windows_media_session_package_consumer
    )
endif()
